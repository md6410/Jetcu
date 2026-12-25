/*
 * The complete ECU program without hardware: settings, engine logic, motors' settings,
 * vibration, automatic tuning, protocols and the link to the web station.
 *
 * The board support fills ecu_measure, calls ecu_step() 100 times per second and does
 * what ecu_drive says. The same program runs in the tests and in the demo of the web
 * station, against a simulated engine.
 */
#ifndef ECU_APP_H
#define ECU_APP_H

#include "comm/jl_link.h"
#include "comm/jl_turbine.h"
#include "jetcu_core.h"
#include "motor/jl_motor.h"
#include "param/jl_param.h"
#include "sense/jl_sensors.h"
#include "sense/jl_vibe.h"

#define ECU_VERSION 1            /* of the station messages, see docs/STATION_LINK.md */
#define ECU_MOTORS 3             /* starter, pump, separator */
#define ECU_FUEL_CURVE 5
#define ECU_SURVEY 24
#define ECU_EVENTS 32

/* ---------------------------------------------------------------- settings */
/* Everything is a float, because the table of ecu_params.c points into it. */
typedef struct {
	jc_profile engine;
	float confirmed, has_separator, has_oil_switch, has_generator, vibration_action, thrust_max;

	jl_motor_config motor[ECU_MOTORS];
	float motor_pwm_khz[ECU_MOTORS], motor_dead_ns[ECU_MOTORS];
	float pump_curve[ECU_FUEL_CURVE];        /* pump command at 0, 25, 50, 75, 100 % fuel, 0..1 */
	float pump_rpm_max, pump_ml_min;

	float out_v, out_i_max;                  /* 28 V output of the converter */
	float rectifier;                         /* the starter's MOSFETs help their diodes while generating */

	float rpm_pulses, rpm_filter_ms, egt_offset, egt_gain, battery_gain, generator_gain;
	float rtd_r0, rtd_a, rtd_b, inlet_offset; /* resistance sensor in the inlet air */
	float ntc_r25, ntc_beta, ntc_pullup, fuel_p_zero_v, fuel_p_bar_per_v, air_offset_pa;

	float cmd_source, cmd_rc_low, cmd_rc_high, cmd_rc_start, cmd_adc_low, cmd_adc_high, cmd_curve, cmd_timeout_s, cmd_switch;

	float can_protocol, can_kbit, can_node, can_period_ms, serial_protocol, serial_baud, mav_system, mav_rate_hz;

	jl_vibe_config vibe;
	float vibe_on;

	float tune_points, tune_top, tune_settle_s, tune_step, tune_response_s, tune_low, tune_high;
} ecu_settings;

enum { ECU_SOURCE_STATION = 0, ECU_SOURCE_PROTOCOL, ECU_SOURCE_RC, ECU_SOURCE_ANALOG };
enum { ECU_CAN_OFF = 0, ECU_CAN_TJ100, ECU_CAN_JETCU, ECU_CAN_USER };
enum { ECU_SERIAL_OFF = 0, ECU_SERIAL_SWIWIN, ECU_SERIAL_MAVLINK, ECU_SERIAL_USER };

/* ---------------------------------------------------------------- hardware */

#define ECU_IN_SWITCH 1u         /* io_in: pin 1 of the aircraft connector is connected to ground */

/* trips: the hardware limits of a board that are exceeded, now or within the last second */
enum { ECU_TRIP_STARTER = 1, ECU_TRIP_PUMP = 2, ECU_TRIP_SEPARATOR = 4, ECU_TRIP_CONVERTER = 8, ECU_TRIP_REVERSE = 16,
	ECU_TRIP_GATE_SUPPLY = 32, ECU_TRIP_VOLTAGE = 64 };

/* Tests of single parts. From the converter on they are for a new board on the bench */
enum { ECU_TEST_NONE = 0, ECU_TEST_IGNITER, ECU_TEST_VALVE, ECU_TEST_PUMP, ECU_TEST_SEPARATOR,
	ECU_TEST_CONVERTER,                  /* generator side to battery side. The generator may be turned by something else */
	ECU_TEST_PASS,                       /* battery side to generator side, without the starter */
	ECU_TEST_GATES, ECU_TEST_LAST = ECU_TEST_GATES + ECU_MOTORS - 1 };       /* starter, pump, separator */

typedef enum { ECU_IDENT_NONE = 0, ECU_IDENT_BUSY, ECU_IDENT_DONE, ECU_IDENT_FAILED } ecu_ident;

typedef struct {
	jc_signal rpm, egt;
	jc_signal battery_v, generator_v, supply_i;
	jc_signal converter_i;                   /* from the converter to the 28 V side */
	jc_signal r_inlet;                       /* resistance of the inlet sensor in ohm */
	jc_signal t_board, t_motor[ECU_MOTORS], t_converter;
	jc_signal air_pa, air_c, fuel_p_v, throttle_v, rc_us;    /* throttle_v: at the connector, 0 to 10 V */
	bool oil_pressure;
	float motor_rpm[ECU_MOTORS], motor_i[ECU_MOTORS];
	bool motor_fault[ECU_MOTORS];
	float pump_v;
	ecu_ident ident;                         /* answer to ecu_drive.identify */
	float ident_r, ident_ld, ident_lq, ident_flux, ident_j;
	uint16_t io_in;
	uint8_t trips;
} ecu_measure;

typedef struct {
	bool fuel_valve, igniter, converter;
	float motor_rpm[ECU_MOTORS];             /* 0: off */
	int identify;                            /* 0, or 1 + number of the motor to measure */
	bool pass;                               /* the converter connects the battery to the generator side */
	int gates;                               /* 0, or 1 + number of a motor: all its MOSFETs switch, half on, half off */
} ecu_drive;

/* A new program for the ECU itself, see lib/update. The board fills this. */
enum { ECU_UPDATE_NOTHING = 0, ECU_UPDATE_DONE, ECU_UPDATE_FELL_BACK, ECU_UPDATE_FAILED };       /* as jl_update_result */
typedef struct {
	uint8_t *buffer;                         /* a file is collected here */
	uint32_t room;
	const char *version, *previous;          /* previous: the program before, 0 if there is none */
	uint8_t result;                          /* how the last update ended */
	bool trial;                              /* this program has still to show that it works: no start of the engine */
	const char *(*check)(void *ctx, const uint8_t *file, uint32_t len);          /* what is wrong with it, or 0 */
	/* Writes the file, or the program before if file is 0, and restarts. Comes back only
	 * with an error. Takes seconds, called only while everything is off */
	const char *(*install)(void *ctx, const uint8_t *file, uint32_t len);
} ecu_update;

typedef struct { const char *key; float value; } ecu_standard;

typedef struct {
	void *ctx;
	/* If the station uses the CAN bus, whole messages of up to 66 frames come at once. */
	bool (*can)(void *ctx, uint32_t id, bool extended, const uint8_t *data, uint8_t len);
	uint32_t (*can_room)(void *ctx);         /* free places for them, of at least 128. 0: always enough */
	bool (*serial)(void *ctx, const uint8_t *data, uint32_t len);     /* false: no room now */
	bool (*station)(void *ctx, const uint8_t *data, uint32_t len);
	void (*settings)(void *ctx, const ecu_settings *s);               /* new settings are active */
	/* What the hardware of a motor can do with these settings. 0: a standard board */
	bool (*board)(void *ctx, int motor, const ecu_settings *s, jl_motor_board *b);
	/* A text if the hardware cannot work with these settings, or 0. May be 0 */
	const char *(*check)(void *ctx, const ecu_settings *s);
	/* A text if the hardware forbids a start of the engine. May be 0 */
	const char *(*start_lock)(void *ctx);
	/* A text if the hardware cannot do this test (ECU_TEST_...). May be 0 */
	const char *(*test_lock)(void *ctx, int test);
	jl_store_io store;                       /* 32 KB; read and write may be 0 */
	ecu_update *update;                      /* 0: the board cannot take a new program from the station */
	const char *name;                        /* of the board, for the station */
	const ecu_standard *standards;           /* settings that need another standard value on this board; the last has key 0. May be 0 */
} ecu_io;

/* ------------------------------------------------------------------ tuning */

typedef enum { ECU_TUNE_NONE = 0, ECU_TUNE_SURVEY, ECU_TUNE_GOVERNOR, ECU_TUNE_MOTOR, ECU_TUNE_THROTTLE } ecu_tune_kind;
typedef enum { ECU_TS_IDLE = 0, ECU_TS_BUSY, ECU_TS_DONE, ECU_TS_FAILED } ecu_tune_state;
typedef struct { float rpm, fuel, egt, shaft; } ecu_point;

typedef struct {
	ecu_tune_kind kind;
	ecu_tune_state state;
	const char *text;
	float progress;
	int which, step;
	float t, settled, sum[4];
	int n;
	bool top_reached;
	ecu_point point[ECU_SURVEY];
	jc_fuel_point fuel[JC_FUEL_POINTS];
	jl_vibe_band band[JL_VIBE_BANDS];
	int bands;
	/* governor: sums of a least squares fit of x' = a x + b u + c u_before + d */
	double s[4][5];
	float x_old, u_old, sample_t, wait;
	uint32_t noise;
	float value[5];                          /* results: kp, ki, time constant, gain | r, ld, lq, flux, j | low, high */
} ecu_tune;

typedef struct { uint32_t second; int16_t code; } ecu_event;          /* code: fault, or -10 - phase */

typedef struct {
	ecu_settings edit, active;
	const char *pending_error;               /* why edit is not active */
	int pending_motor;                       /* 1 to 3 if it is about a motor */
	bool unsaved;

	ecu_io io;
	jc_engine engine;
	jc_inputs in;
	jc_outputs out;
	jl_vibe vibe;
	ecu_tune tune;
	float sig[JL_S_COUNT];
	uint32_t now_ms;

	/* commands */
	jc_command pulse;
	uint32_t pulse_until;
	float throttle, station_throttle, wire_throttle;
	uint32_t station_ms, wire_ms;
	bool station_seen, wire_seen;
	int last_switch;
	bool rc_low;
	uint32_t rc_up_ms, rc_top_ms;
	float knob;                              /* last good position of the throttle knob */
	bool knob_bad;
	bool sw_raw, sw_closed, sw_known;
	uint32_t sw_ms;
	/* tests of single parts */
	int test;
	float test_value;
	uint32_t test_until;

	/* protocols */
	jl_proto can, serial;
	jl_canas canas;
	jl_mavlink mavlink;
	uint32_t mav_due;
	jl_user_protocol user;
	bool user_ok;
	uint8_t blob[4096];                      /* a description on its way in */
	uint32_t blob_len;

	/* station */
	jl_link link;
	uint8_t seq;
	uint32_t telemetry_ms, telemetry_due, param_at, param_end, signal_at, signal_end, event_at, map_at, blob_out;
	uint32_t blob_out_len;
	bool send_hello, send_tune, send_state, told_running;
	/* new program: 0 nothing, 1 is coming, 2 complete and good, 3 being installed */
	int up_state;
	uint32_t up_got, up_size, up_due;
	const char *up_error;
	bool send_update, up_back;
	bool by_can;                             /* the station's last message came over CAN */
	int scope_left, scope_n;
	int16_t scope[3 * 80];
	uint32_t tune_due;
	uint32_t monitor_until, monitor_len;     /* what goes over CAN and serial, for the screen */
	uint8_t monitor[480];

	/* counters */
	float run_s, total_h, starts, fuel_ml;
	ecu_event event[ECU_EVENTS];
	uint32_t events;
	uint64_t faults_told;
	jc_mode mode_told;
	int phase_told;
} ecu_app;

/* ----------------------------------------------------------------- program */

void ecu_init(ecu_app *a, const ecu_io *io);
void ecu_step(ecu_app *a, const ecu_measure *m, uint32_t now_ms, ecu_drive *d);
void ecu_acceleration(ecu_app *a, const float (*g)[3], int n, float rpm);     /* from the sensor task */

/* The bytes of the station link can also travel in CAN messages, if the serial line fails.
 * The identifiers are the least important ones on the bus. */
#define ECU_CAN_FROM_STATION 0x1FFFFFF1u
#define ECU_CAN_TO_STATION 0x1FFFFFF0u
void ecu_can_rx(ecu_app *a, uint32_t id, bool extended, const uint8_t *data, uint8_t len);
void ecu_serial_rx(ecu_app *a, const uint8_t *data, uint32_t len);
void ecu_station_rx(ecu_app *a, const uint8_t *data, uint32_t len);

uint32_t ecu_serial_baud(const ecu_app *a);          /* of the serial port, 0: not used */
uint32_t ecu_can_kbit(const ecu_app *a);             /* speed of the CAN bus, 0: CAN is off */

/* The table of all settings; it points into a->edit. */
int ecu_param_count(void);
const jl_param *ecu_params(ecu_app *a);
jl_param_result ecu_set(ecu_app *a, const char *key, float value);
void ecu_load_preset(ecu_app *a, int preset);        /* 0 small engine, 1 TJ100 */
bool ecu_save(ecu_app *a);

/* parts of the program, not for others */
void ecu_apply(ecu_app *a);
bool ecu_running(const ecu_app *a);
const char *ecu_busy(const ecu_app *a);              /* why the program must not be replaced now, or 0: nothing moves */
const char *ecu_test_error(const ecu_app *a, int test);  /* why this test of a part must not run now, or 0 */
void ecu_command(ecu_app *a, jc_command c);
void ecu_tune_start(ecu_app *a, ecu_tune_kind kind, int which);
void ecu_tune_step(ecu_app *a, const ecu_measure *m, float dt);
const char *ecu_tune_accept(ecu_app *a);
void ecu_tune_end(ecu_app *a);
void ecu_tune_halt(ecu_app *a);                      /* STOP: also ends the measuring of a motor */
void ecu_link_step(ecu_app *a);
void ecu_station_bytes(ecu_app *a, const uint8_t *data, uint32_t len);
void ecu_text(ecu_app *a, uint8_t level, const char *text);
void ecu_protocols(ecu_app *a);
enum { ECU_BUS_SERIAL = 1, ECU_BUS_SENT = 2, ECU_BUS_EXTENDED = 4 };
void ecu_monitor(ecu_app *a, int bus, uint32_t id, const uint8_t *data, uint32_t len);

#endif
