/*
 * jl_buck: step-down converter with up to four phases between a generator and a battery bus.
 *
 * Plain C99 without hardware access: a port (see port/rt1064) samples the phase currents in the
 * middle of the high side on-time, calls jl_buck_step() once per control period and copies the
 * result to the PWM unit. Two directions:
 *
 *   DOWN   steps the generator voltage down. Current per phase and output voltage are controlled.
 *          Current only flows towards the output: each low side opens before its current would
 *          reverse. So the converter can never pump energy from the output back to the input,
 *          whatever happens to the battery.
 *   PASS   the high sides stay on and the output feeds the input, for example a starter. Short
 *          pulses of the low sides keep the bootstrap supplies of the high sides charged.
 *
 * Units: volt, ampere, henry, farad, second. Positive current flows to the output.
 */
#ifndef JL_BUCK_H
#define JL_BUCK_H

#include "../base/jl_math.h"

#define JL_BUCK_PHASES 4

typedef struct {
	float v_out;            /* wanted output voltage */
	float i_max;            /* all phases together */
	float i_pass_max;       /* PASS: all phases together, to the input */
	float v_in_min;         /* the current goes down to zero before the input falls to this */
	float v_in_max;         /* above: off, and short_input asks for a shorted generator */
	float v_out_max;        /* above: no more current. It goes on when the voltage is good again */
	float v_out_min;        /* below for 2 ms: short circuit, off for good */
	float soft_s;           /* time from nothing to i_max at the start */
} jl_buck_config;

/* Fixed by the board, not by the settings. */
typedef struct {
	int phases;
	float dt;               /* time between two calls of jl_buck_step() */
	float pwm_dt;           /* PWM period */
	float delay;            /* from the current sample until a new duty cycle works */
	float dead;             /* pause between the two MOSFETs, each edge */
	float min_on;           /* shorter pulses do not come out of the driver */
	float l;                /* inductor of one phase */
	float c_out;            /* capacitors at the output, without the battery */
	float i_peak;           /* hardware limit of the current in one phase */
	float refresh, refresh_every;    /* length of a low side pulse for the bootstrap supply, and how often */
	float charge_s;         /* time that these supplies need at first */
} jl_buck_board;

typedef enum { JL_BUCK_OFF = 0, JL_BUCK_DOWN, JL_BUCK_PASS } jl_buck_mode;

typedef struct {
	float i[JL_BUCK_PHASES];     /* in the middle of the high side on-time */
	float v_in, v_out;
	/* What the hardware has switched off by itself since the last call */
	bool trip_current, trip_reverse;     /* a high side, a low side, for the rest of the PWM period */
	bool trip_voltage, trip_gate;        /* everything: a voltage too high, gate supply too low */
} jl_buck_sample;

typedef enum {
	JL_BUCK_LEG_OFF = 0,    /* both MOSFETs off */
	JL_BUCK_LEG_PWM,        /* high side for the part "high" around the middle, then low side for "low" */
	JL_BUCK_LEG_LOW,        /* only the low side, for the part "low" */
	JL_BUCK_LEG_ON          /* high side on, with a gap of "low" in which the low side is on */
} jl_buck_leg;

typedef struct {
	jl_buck_leg leg[JL_BUCK_PHASES];
	float high[JL_BUCK_PHASES], low[JL_BUCK_PHASES];     /* parts of the PWM period. low < 0: until the next high */
	bool allow_reverse;     /* the hardware limit for reverse current must be ignored */
} jl_buck_output;

typedef enum {
	JL_BUCK_STOPPED = 0, JL_BUCK_CHARGING, JL_BUCK_DRAINING, JL_BUCK_WORKING, JL_BUCK_PASSING, JL_BUCK_PAUSE, JL_BUCK_FAULT
} jl_buck_state;

typedef enum {
	JL_BF_NONE = 0,
	JL_BF_CONFIG,           /* see config_error */
	JL_BF_SIGNAL,           /* not a number in the inputs */
	JL_BF_CURRENT_OFF,      /* current although all MOSFETs are off: one of them is shorted */
	JL_BF_OVERCURRENT,
	JL_BF_REVERSE,
	JL_BF_OUTPUT_SHORT,
	JL_BF_OUTPUT_HIGH,      /* stays too high with the converter off, or again and again */
	JL_BF_INPUT_HIGH
} jl_buck_fault;

typedef struct {
	jl_buck_config cfg;
	jl_buck_board board;
	const char *config_error;

	/* Results: read these */
	jl_buck_state state;
	jl_buck_fault fault;
	float i_out;            /* sum of the mean phase currents, filtered */
	float v_in, v_out;      /* filtered */
	float i_limit;          /* what is allowed now */
	bool short_input;       /* the generator has to be shorted. Stays until jl_buck_clear() */
	uint32_t trips_current, trips_reverse, trips_voltage, trips_gate, pauses;

	/* Command */
	jl_buck_mode want;
	float derate;

	/* Values derived from cfg */
	float kp_v, ki_v, kp_i, ki_i, d_max, d_min, per_l;

	float zero[JL_BUCK_PHASES], duty[JL_BUCK_PHASES], x[JL_BUCK_PHASES], idle[JL_BUCK_PHASES];
	bool slow[JL_BUCK_PHASES];
	float v_ref, sum_i, soft, t, t_bad, t_high, t_low, t_refresh, trip_level, pause_level;
	int refresh_phase, bad;
} jl_buck;

const char *jl_buck_config_error(const jl_buck_config *c, const jl_buck_board *b);
void jl_buck_init(jl_buck *b, const jl_buck_config *c, const jl_buck_board *board);
/* New settings. Also while it works, if the sender calls this between two steps. */
bool jl_buck_configure(jl_buck *b, const jl_buck_config *c);

void jl_buck_command(jl_buck *b, jl_buck_mode m);
void jl_buck_derate(jl_buck *b, float part);         /* 0..1 of i_max, for example from a temperature */
void jl_buck_clear(jl_buck *b);                      /* clears a fault and short_input */
static inline bool jl_buck_passing(const jl_buck *b) { return b->state == JL_BUCK_PASSING; }

/* Call once per control period. */
void jl_buck_step(jl_buck *b, const jl_buck_sample *s, jl_buck_output *o);

const char *jl_buck_fault_name(jl_buck_fault f);

#endif
