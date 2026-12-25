/*
 * jl_motor: sensorless control of brushless motors, as FOC or as a six-step ESC.
 *
 * One jl_motor per motor, any number of them. Plain C99 without hardware access:
 * a port (see port/rt1064) samples the currents, calls jl_motor_step() once per
 * control period and copies the result to the PWM unit. All of the timing between
 * the PWM edges, the ADC and the protection is the job of the hardware, not of
 * this code.
 *
 * Units: volt, ampere (peak of the phase current), ohm, henry, weber, second.
 * Speeds in the interface are mechanical RPM. Positive current flows into the motor.
 */
#ifndef JL_MOTOR_H
#define JL_MOTOR_H

#include "../base/jl_math.h"

/* --------------------------------------------------------- configuration */

typedef enum {
	JL_MODE_FOC = 0,
	JL_MODE_SIXSTEP = 1,
	JL_MODE_AUTO = 2     /* FOC. Six-step instead after a failed start, a lost rotor or too much current,
	                        until the motor is stopped, and also while the motor data are missing */
} jl_motor_mode;

typedef enum {
	JL_PWM_AUTO = 0,     /* continuous at low, clamped at high modulation */
	JL_PWM_CONTINUOUS,   /* symmetrical space vector: least current ripple */
	JL_PWM_CLAMPED       /* one phase does not switch: a third fewer switching losses */
} jl_pwm_mode;

typedef struct {
	/* What the motor is. r to j are found by jl_motor_identify(). */
	float mode;             /* jl_motor_mode */
	float pole_pairs;
	float r;                /* phase resistance, one phase to the star point */
	float ld, lq;           /* phase inductance in both axes */
	float flux;             /* flux linkage of the magnets, peak */
	float j;                /* inertia, kg m2 */
	float reverse;          /* 1 turns the other way */

	/* Limits */
	float i_max;            /* motoring */
	float i_brake;          /* braking, 0 = the motor may only push */
	float i_trip;           /* any phase above this stops the motor */
	float i_ground_trip;    /* sum of the three currents, 0 = off */
	float i_cont, i_cont_s; /* continuous current and heating time, 0 = off */
	float ibus_max;         /* current drawn from the supply, 0 = off */
	float ifw_max;          /* most field-weakening current, 0 = off */
	float v_min, v_max;     /* supply voltage */
	float v_brake;          /* no braking above this supply voltage, 0 = off */
	float duty_max;         /* bootstrap supplies and current sampling need the rest */
	float rpm_max;

	/* Start */
	float align_s;
	float i_start;          /* current of the open loop part */
	float open_accel;       /* RPM per second */
	float open_rpm;         /* closed loop from here on */
	float open_max_s;       /* the start has failed after this time */
	float catch_spinning;   /* 1: look for a turning rotor first */
	float retries;

	/* Control */
	float accel, decel;     /* RPM per second */
	float current_bw;       /* Hz, 0 = automatic */
	float speed_bw;         /* Hz */
	float speed_kp, speed_ki;  /* A per RPM, A per RPM and second. 0 = from speed_bw and j */
	float observer_gain;    /* 1 = normal */
	float pwm_mode;         /* jl_pwm_mode */
	float mtpa;             /* 1: use the reluctance torque when ld and lq differ */

	/* Six-step only. Needs the phase voltages */
	float advance_deg;      /* commutate this much earlier, 0..25 */
	float start_duty;

	/* Identification */
	float ident_i, ident_rpm;
} jl_motor_config;

/* Fixed by the board, not by the motor. */
typedef struct {
	float dt;               /* time between two calls of jl_motor_step(), s */
	float pwm_dt;           /* PWM period, s */
	float dead_time;        /* both edges together: time per period without a gate on, s */
	float min_low;          /* a low side must conduct this long for a valid current */
	float sense_i_max;      /* end of the current measuring range */
	bool has_phase_v;
	bool only_sum_i;        /* one current for all three phases: only six-step, no identification */
	/* One shunt in the ground line of the whole bridge, sampled twice per period. Does everything that
	 * three shunts can do, except to find a ground fault */
	bool one_shunt;
	float window;           /* a state of the bridge must last this long for a valid sample: dead time,
	                           delay of the driver, settling and sampling, s */
	float sample_time;      /* from the trigger to the end of sampling, s */
	float scan_time;        /* the phase voltages come this much later, s */
} jl_motor_board;

/* ------------------------------------------------------------- interface */

typedef struct {
	float i[3];             /* sampled in the middle of the low side on-time */
	float dc[2];            /* one shunt: the samples at sample[0] and sample[1] of the output */
	bool late;              /* one shunt: the last output came too late, so these samples mean nothing */
	float vbus;
	float v[3];             /* only used if the board has phase voltages */
	bool hw_trip;           /* the hardware has switched the bridge off */
} jl_motor_sample;

typedef enum { JL_LEG_OFF = 0, JL_LEG_PWM, JL_LEG_LOW } jl_leg;

typedef struct {
	float duty[3];
	jl_leg leg[3];
	bool sample_high;       /* sample while the high sides conduct */
	/* One shunt, in parts of the period: the middle of each pulse, and when to sample. 0 is the
	 * middle of the period, -0.5 its beginning */
	float shift[3], sample[2];
	/* Six-step: switch to next[] after this time, by a hardware timer. < 0: nothing planned */
	float commutate_in;
	jl_leg next[3];
} jl_motor_output;

typedef enum {
	JL_MOTOR_OFF = 0, JL_MOTOR_OFFSET, JL_MOTOR_CATCH, JL_MOTOR_ALIGN, JL_MOTOR_OPEN,
	JL_MOTOR_RUN, JL_MOTOR_IDENT, JL_MOTOR_WAIT, JL_MOTOR_FAULT
} jl_motor_state;

typedef enum {
	JL_MF_NONE = 0,
	JL_MF_CONFIG,           /* see config_error */
	JL_MF_HARDWARE,         /* fast trip of the board */
	JL_MF_OVERCURRENT,
	JL_MF_GROUND,           /* currents do not add up to zero */
	JL_MF_UNDERVOLTAGE,
	JL_MF_OVERVOLTAGE,
	JL_MF_OFFSET,           /* current sensor wrong at standstill */
	JL_MF_PHASE,            /* a phase is open */
	JL_MF_START,            /* never reached closed loop */
	JL_MF_STALL,
	JL_MF_IDENT,
	JL_MF_SIGNAL            /* not a number in the inputs */
} jl_motor_fault;

typedef enum { JL_CTRL_NONE = 0, JL_CTRL_SPEED, JL_CTRL_CURRENT, JL_CTRL_DUTY } jl_motor_ctrl;

typedef enum { JL_ID_IDLE = 0, JL_ID_RUNNING, JL_ID_DONE, JL_ID_FAILED } jl_ident_state;

typedef struct {
	jl_motor_config cfg;
	jl_motor_board board;
	const char *config_error;

	/* Results: read these */
	jl_motor_state state;
	jl_motor_fault fault;
	/* Filtered. With phase voltages also while the bridge is off: a turning motor is a
	 * generator, and its frequency is the speed. 0 below about 0.5 V */
	float rpm;
	float id, iq, vd, vq;           /* filtered */
	float i_peak, ibus, power, vbus;
	float efficiency;               /* shaft power / input power, from the motor data */
	float modulation;               /* 1 = the end of the linear range */
	jl_ident_state ident;
	uint32_t starts, trips;
	bool sixstep;                   /* this is what drives the motor now */
	uint32_t fallbacks;             /* changes from FOC to six-step after a failure */

	/* Command */
	jl_motor_ctrl ctrl;
	float target;

	/* Values derived from cfg */
	float kp_d, kp_q, ki_dt_d, ki_dt_q, lambda_i, dt_l, kp_speed, ki_speed, pp_rpm, i_limit_scale;
	float k_filter, pll_kp, pll_ki;

	/* Current control */
	float offset[3];
	float theta, omega;             /* electrical, estimated */
	float open_theta, open_omega, open_lag;
	float xd_i, xq_i;               /* integrators, V */
	float id_ref, iq_ref, id_fw;
	float va1, vb1, va2, vb2;       /* voltage history, V */
	float xa, xb;                   /* observer: integrated flux */
	float flux_mag;                 /* observer: size of the rotor flux */
	float sum_lp, heat, ground_time;
	bool clamped, tracking;
	/* One shunt: the pattern of the running period, and the current at its beginning */
	float window, os_rise[3], os_width[3], os_t[2], os_ia, os_ib;
	int os_hi, os_lo;
	bool os_split, os_still;        /* os_still: edges at fixed times, for the identification */
	float coast_a, coast_w;         /* turning without current: angle, speed */
	float speed_ref, speed_i, slow_time, slow_rpm;

	/* Sequencer */
	float t, t_ok, t_bad;
	int tries;
	float acc[6];
	uint32_t n;

	/* Six-step */
	int sector;
	float zc_t, zc_last, zc_interval, commutate_t, duty;
	int zc_count, zc_missed, zc_level;
	bool zc_seen;

	/* Identification */
	int id_step;
	float id_v, id_a[8];
} jl_motor;

/* Highest speed that six-step can follow at this control rate. */
float jl_sixstep_rpm_max(const jl_motor_config *c, const jl_motor_board *b);

/* Text that says what is wrong, or 0. */
const char *jl_motor_config_error(const jl_motor_config *c, const jl_motor_board *b);

void jl_motor_init(jl_motor *m, const jl_motor_config *c, const jl_motor_board *b);
/* New configuration. Refused while the motor runs. */
bool jl_motor_configure(jl_motor *m, const jl_motor_config *c);

/* Call once per control period. */
void jl_motor_step(jl_motor *m, const jl_motor_sample *s, jl_motor_output *o);

void jl_motor_speed(jl_motor *m, float rpm);        /* 0 stops */
void jl_motor_current(jl_motor *m, float amps);
void jl_motor_duty(jl_motor *m, float duty);        /* 0..1 of the supply */
void jl_motor_stop(jl_motor *m);                    /* bridge off, clears nothing */
void jl_motor_clear(jl_motor *m);                   /* clears a fault */
/* Measures r, ld, lq, flux and j into cfg. The motor turns during this. */
bool jl_motor_identify(jl_motor *m);

static inline bool jl_motor_running(const jl_motor *m)
{
	return m->state != JL_MOTOR_OFF && m->state != JL_MOTOR_FAULT;
}

const char *jl_motor_fault_name(jl_motor_fault f);

/* RC servo pulse to 0..1 with arming: the pulse must be low for a second first. */
typedef struct { float min_us, max_us, timeout_s; bool armed; float low_s, age_s, value; } jl_servo_in;
float jl_servo_update(jl_servo_in *in, float pulse_us, bool fresh, float dt);

/* For the parts of this module */
void jl_motor_trip(jl_motor *m, jl_motor_fault f);
void jl_sixstep_step(jl_motor *m, const jl_motor_sample *s, jl_motor_output *o);
void jl_sixstep_start(jl_motor *m);
void jl_ident_step(jl_motor *m, float ia, float ib, float *va, float *vb);
void jl_ident_run(jl_motor *m, float dt);
void jl_motor_derive(jl_motor *m);
#define JL_ONESHUNT_IDLE (-0.3f)    /* the first sample while it means nothing: out of the way of the second */
float jl_oneshunt_duty_max(const jl_motor *m);
float jl_oneshunt_offset(const jl_motor *m, const float d[3], float hi, float lo, float offset);
void jl_oneshunt_pattern(jl_motor *m, jl_motor_output *o);
void jl_oneshunt_read(jl_motor *m, const jl_motor_sample *s, float w, float i[3]);
float jl_oneshunt_sixstep_read(const jl_motor *m, const jl_motor_sample *s);
void jl_oneshunt_sixstep(jl_motor *m, int hi, int lo, int next, jl_motor_output *o);
void jl_motor_slow(jl_motor *m, float dt);

#endif
