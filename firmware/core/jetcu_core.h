/*
 * Jetcu engine logic: modes, start, cooling, limits, faults and fuel control.
 *
 * Plain C99 without hardware, RTOS or library calls, so that the same files run
 * on the ECU and in the tests on a PC. Call jc_step() at a fixed rate (100 Hz or
 * faster) with fresh inputs and copy the outputs to the hardware.
 */
#ifndef JETCU_CORE_H
#define JETCU_CORE_H

#include <stdbool.h>
#include <stdint.h>

/* A gap between two steps longer than this stops the engine. */
#define JC_MAX_STEP_MS 100u
#define JC_FUEL_POINTS 6
#define JC_AVOID_BANDS 4

/* ---------------------------------------------------------------- faults */

/* Codes sent on CAN, the same as in SheredLib/TypeDefs.h. 31 to 33, 45 and 46 are new. */
typedef enum {
	JC_FAULT_NONE = -1,
	JC_FAULT_PROFILE = 15,
	JC_FAULT_OVERSPEED = 21,
	JC_FAULT_OVERTEMP = 22,
	JC_FAULT_SEPARATOR = 23,
	JC_FAULT_FUEL_PUMP = 24,
	JC_FAULT_STARTER_GENERATOR = 25,
	JC_FAULT_START_TIMEOUT = 26,
	JC_FAULT_UNDERSPEED = 27,
	JC_FAULT_OIL_PRESSURE = 28,
	JC_FAULT_SPEED_SIGNAL = 29,
	JC_FAULT_EGT_SIGNAL = 31,
	JC_FAULT_LOOP_STALL = 32,       /* jc_step() was not called in time */
	JC_FAULT_VIBRATION = 33,
	JC_FAULT_LINK_LOST = 43,        /* warning only, engine goes to idle */
	JC_FAULT_COMMAND_REJECTED = 44, /* warning only, see start_block */
	JC_FAULT_VIBRATION_WARNING = 45,
	JC_FAULT_AVOID_BAND = 46        /* warning: could not get through a speed range, went back below it */
} jc_fault;

/* --------------------------------------------------------------- profile */

/* Lowest and highest fuel allowed at a speed. The lower line prevents a
 * flameout, the upper line prevents a surge and a runaway on a bad speed signal. */
typedef struct {
	float rpm, min_fuel, max_fuel;
} jc_fuel_point;

typedef struct { float low, high; } jc_band;     /* RPM; 0, 0: not used */

typedef enum { JC_VIBE_IGNORE = 0, JC_VIBE_WARN, JC_VIBE_IDLE, JC_VIBE_STOP } jc_vibration_action;

/* Everything that differs between engines. Speeds in RPM, temperatures in
 * degrees C, times in seconds, fuel as a fraction 0..1 of full pump output. */
typedef struct {
	const char *name;
	bool confirmed;            /* numbers checked against the engine manual.
	                              Without this, only cranking is possible */

	bool has_separator, has_oil_switch, has_generator;

	float separator_rpm, separator_timeout_s, oil_timeout_s, oil_loss_s;

	float crank_rpm, crank_timeout_s;          /* speed at which fuel is lit */
	float preheat_s;                           /* igniter or glow plug on before the fuel, may be 0 */
	float light_fuel, light_egt, light_rise, light_timeout_s;
	float start_accel, starter_cutoff_rpm, start_timeout_s;
	float idle_rpm, max_rpm, overspeed_rpm, overspeed_s;
	float underspeed_rpm, underspeed_s;
	float accel, decel;                        /* RPM per second */
	float max_slew;                            /* a faster change is a bad signal */
	float signal_loss_s;

	float egt_limit_start, egt_limit_run;      /* fuel is reduced to stay below */
	float egt_trip, egt_trip_s;                /* engine is stopped above */
	float flameout_egt, flameout_s;

	float kp_speed, ki_speed, kp_egt, ki_egt;  /* on errors scaled to 0..1 */
	float setpoint_lead;                       /* RPM the setpoint may lead */
	jc_fuel_point fuel[JC_FUEL_POINTS];

	/* Speeds where the engine vibrates: passed quickly, never held. */
	jc_band avoid[JC_AVOID_BANDS];
	float avoid_dwell_s;                       /* longer than this inside: go back below. 0: no limit */
	jc_vibration_action vibration_action;      /* what a trip level of the vibration does */

	/* How much the fuel table and the start follow the air: 0 not at all, 1 like the
	 * theory (fuel ~ pressure * sqrt(temperature)). The table is for 1013 hPa, 15 C. */
	float air_gain;

	float gen_min_v, gen_idle_max_v, gen_trip_v, gen_trip_s, gen_timeout_s;
	float start_battery_min_v;

	float cool_rpm, cool_done_egt, cool_max_s, purge_s;
	float dry_crank_rpm, dry_crank_s;

	float link_timeout_s;
} jc_profile;

/* 0 if the profile is consistent, else a text that says what is wrong. */
const char *jc_profile_error(const jc_profile *p);

/* -------------------------------------------------------- inputs, outputs */

typedef enum {
	JC_CMD_NONE = 0,
	JC_CMD_STOP,    /* always obeyed. When off, clears the faults */
	JC_CMD_START,   /* obeyed once per change to START, never because it is held */
	JC_CMD_COOL,
	JC_CMD_DRY_CRANK
} jc_command;

typedef struct {
	float value;
	bool valid;
} jc_signal;

/* A standing engine must be reported as a valid speed of 0. Report valid = false
 * only when the speed is unknown. */
typedef struct {
	jc_command command;
	float throttle;                 /* 0 idle .. 1 maximum */
	bool link_ok;                   /* the source of the throttle is alive */
	jc_signal rpm, egt, bus_v, battery_v;
	float separator_rpm;
	bool oil_pressure;
	bool starter_fault, pump_fault, separator_fault;  /* from the motor drives */
	int vibration;                  /* 0 good, 1 warning, 2 trip level */
	jc_signal air_pa, air_c;        /* ambient pressure in Pa and inlet temperature */
	/* For automatic tuning, only used while running: */
	float hold_rpm;                 /* > 0: this speed instead of the throttle, also inside a band */
	float fuel_offset;              /* added to the fuel, at most +-0.05 */
} jc_inputs;

typedef struct {
	bool fuel_valve, igniter, converter;
	float fuel;                     /* 0..1 */
	float starter_rpm, separator_rpm;  /* 0 means the drive is switched off */
} jc_outputs;

/* ----------------------------------------------------------------- state */

typedef enum { JC_OFF = 0, JC_START, JC_RUN, JC_COOL, JC_DRY_CRANK } jc_mode;

typedef enum {
	JC_STEP_OIL = 0,   /* separator up to speed, oil pressure present */
	JC_STEP_CRANK,     /* starter up to lighting speed */
	JC_STEP_LIGHT,     /* igniter and fuel on, wait for the temperature */
	JC_STEP_ACCEL,     /* to idle, first with the starter, then without */
	JC_STEP_GENERATOR  /* idle reached, check the generator voltage */
} jc_start_step;

/* Why a START command was refused. */
typedef enum {
	JC_READY = 0,
	JC_BLOCK_PROFILE,
	JC_BLOCK_UNCONFIRMED,
	JC_BLOCK_MODE,
	JC_BLOCK_FAULT,        /* send STOP to clear it */
	JC_BLOCK_SPEED_SIGNAL,
	JC_BLOCK_EGT_SIGNAL,
	JC_BLOCK_HOT,
	JC_BLOCK_SPEED,
	JC_BLOCK_BATTERY,
	JC_BLOCK_DRIVE
} jc_start_block;

enum {
	JC_T_RPM, JC_T_EGT, JC_T_OVERSPEED, JC_T_OVERTEMP, JC_T_UNDERSPEED, JC_T_FLAMEOUT,
	JC_T_OIL, JC_T_SEPARATOR, JC_T_GENERATOR, JC_T_LINK, JC_T_BAND, JC_T_COUNT
};

/* Read mode, step, trip and start_block. Leave the rest alone. */
typedef struct {
	const jc_profile *profile;
	const char *profile_error;
	jc_mode mode;
	jc_start_step step;
	jc_fault trip;                 /* what stopped the engine first */
	jc_start_block start_block;    /* result of the last START command */
	uint64_t faults;               /* bit n set: code n was seen */

	bool running_clock;            /* false until the first step */
	uint32_t now_ms, dt_ms, mode_ms, step_ms;
	uint32_t timer[JC_T_COUNT];
	jc_command last_command;

	float rpm, egt;                /* last good values */
	bool rpm_ok, egt_ok, rpm_seen;
	uint32_t rpm_ms;

	float fuel, setpoint, speed_i, egt_i;
	float light_base_egt;
	bool starter_done, separator_up, crank_ok, unburned_fuel;

	float target;                  /* speed that is wanted now, after the avoid bands */
	float air_fuel, air_speed;     /* factors for the fuel table: fuel and square root of theta */
	bool above[JC_AVOID_BANDS];    /* side of each band that was chosen last */
	bool retreat;
	float retreat_throttle;
} jc_engine;

void jc_init(jc_engine *e, const jc_profile *profile);
/* Call after a change of the profile, only while the engine is off. */
void jc_profile_changed(jc_engine *e);
void jc_step(jc_engine *e, const jc_inputs *in, uint32_t now_ms, jc_outputs *out);
jc_start_block jc_can_start(const jc_engine *e, const jc_inputs *in);
bool jc_fault_seen(const jc_engine *e, jc_fault code);

/* CANaerospace payload for a fault. Returns the length. */
uint8_t jc_fault_frame(jc_fault code, uint8_t node, uint8_t message_code, uint8_t data[8]);

/* Example profiles, see profiles/. None is confirmed for a real engine. */
extern const jc_profile jc_profile_tj100, jc_profile_small;

#endif
