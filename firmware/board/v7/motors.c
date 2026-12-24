#include "board.h"
#include "board_pins.h"
#include "motor/port/rt1064/jl_motor_rt1064.h"

#define COUNT (3.3f / 4096.0f)               /* volts at the input per count */
#define V_BUS_SCALE (COUNT * 102.0f / 2.2f)  /* also the three phases of the starter */
#define V_28_SCALE (COUNT * 107.68f / 7.68f)
#define V_PHASE_SCALE (COUNT * 35.2f / 2.2f) /* phases of pump and separator, fitted for ESC */
/* Amplifiers with gain 20, + at the bridge and - at ground: current into the motor counts down */
#define AMPS(shunt) (-COUNT / (20.0f * (shunt)))

static jl_rt1064_motor hw[ECU_MOTORS];
static jl_motor motor[ECU_MOTORS];
static ecu_settings use;
static bool new_settings[ECU_MOTORS], started;
static const char *error = "the motor drives are not started";
static float fault_s[ECU_MOTORS], rpm, wait_s;
static int identify;                         /* 1 + motor */
static ecu_ident ident_state;
static uint32_t seen;                        /* control steps of the starter at the last look */
static bool alive;

/* ------------------------------------------------------------------ table */

/* Trip inputs, all active low: FAULT0 its own current, FAULT2 the 12 V of the drivers */
#define TRIPS 0x05u

static jl_rt1064_motor table(int m, const ecu_settings *s)
{
	static const jl_rt1064_motor starter = {
		3, 0, 0, 1, 0, 100, 1500, 120, TRIPS, 0, 0, 4,
		{ { 13, JL_ADC_IU }, { 5, JL_ADC_IV }, { 10, JL_ADC_VU }, { 12, JL_ADC_VW } },
		{ { 1, JL_ADC_IW }, { 8, JL_ADC_VBUS }, { 11, JL_ADC_VV }, { 9, JL_ADC_AUX } },
		AMPS(0.001f), 2048.0f, V_BUS_SCALE, V_BUS_SCALE, 0
	}, pump = {
		2, 1, 0, 1, 0, 100, 1500, 120, TRIPS, 0, 1, 2,
		{ { 14, JL_ADC_IU }, { 6, JL_ADC_IV }, { 0, JL_ADC_NONE }, { 0, JL_ADC_NONE } },
		{ { 2, JL_ADC_IW }, { 9, JL_ADC_VBUS }, { 0, JL_ADC_NONE }, { 0, JL_ADC_NONE } },
		AMPS(0.002f), 2048.0f, V_28_SCALE, V_PHASE_SCALE, 0
	}, separator = {
		1, 2, 0, 1, 0, 100, 1500, 120, TRIPS, 0, 2, 2,
		{ { 3, JL_ADC_IU }, { 7, JL_ADC_IV }, { 0, JL_ADC_NONE }, { 0, JL_ADC_NONE } },
		{ { 3, JL_ADC_IW }, { 9, JL_ADC_VBUS }, { 0, JL_ADC_NONE }, { 0, JL_ADC_NONE } },
		AMPS(0.002f), 2048.0f, V_28_SCALE, V_PHASE_SCALE, 0
	};
	jl_rt1064_motor h = m == STARTER ? starter : (m == PUMP ? pump : separator);

	h.pwm_hz = (uint32_t)(s->motor_pwm_khz[m] * 1000.0f + 0.5f);
	h.dead_ns = (uint16_t)(s->motor_dead_ns[m] + 0.5f);
	if (m != STARTER && s->motor[m].mode == (float)JL_MODE_SIXSTEP) {
		/* The resistors for ESC bring the voltages to the same inputs, and the sum of the currents */
		h.adc1[0].role = JL_ADC_VU;
		h.adc1[1].role = JL_ADC_VV;
		h.adc2[0].role = JL_ADC_VW;
		h.adc1[2].channel = m == PUMP ? 0 : 15;
		h.adc1[2].role = JL_ADC_ISUM;
		h.segments = 3;
	}
	return h;
}

bool motors_board(void *ctx, int m, const ecu_settings *s, jl_motor_board *b)
{
	jl_rt1064_motor h = table(m, s);

	(void)ctx;
	if (jl_rt1064_check(&h, 1, jl_rt_ipg_hz))
		return false;
	*b = jl_rt1064_board(&h);
	return true;
}

/* --------------------------------------------------------------- settings */

static jl_motor_config config(int m)
{
	jl_motor_config c = use.motor[m];

	if (m == STARTER && !CONVERTER_WORKS) {
		c.i_max = jl_min(c.i_max, STARTER_AMPS_WITHOUT_CONVERTER);
		c.i_start = jl_min(c.i_start, c.i_max);
		c.ident_i = jl_min(c.ident_i, c.i_max);
		c.i_brake = 0.0f;
	}
	return c;
}

void motors_settings(const ecu_settings *s)
{
	int m;

	use = *s;
	for (m = 0; m < ECU_MOTORS; m++)
		new_settings[m] = true;
}

static bool same(const jl_rt1064_motor *a, const jl_rt1064_motor *b)
{
	return a->pwm_hz == b->pwm_hz && a->dead_ns == b->dead_ns && a->segments == b->segments;
}

static void start_all(const jl_rt1064_motor *t)
{
	jl_motor *list[ECU_MOTORS];
	int m;

	jl_rt1064_all_off();
	started = false;
	for (m = 0; m < ECU_MOTORS; m++) {
		jl_motor_board b;
		jl_motor_config c = config(m);
		hw[m] = t[m];
		b = jl_rt1064_board(&hw[m]);
		jl_motor_init(&motor[m], &c, &b);
		list[m] = &motor[m];
		new_settings[m] = false;
	}
	/* Motor 1 of the units has the shortest way: the order here is also the order of the triggers */
	error = jl_rt1064_check(hw, ECU_MOTORS, jl_rt_ipg_hz);
	started = !error && jl_rt1064_start(hw, list, ECU_MOTORS, jl_rt_ipg_hz, 1);
	seen = 0;
}

static void apply(void)
{
	jl_rt1064_motor t[ECU_MOTORS];
	bool running = false, changed = !started, any = false;
	int m;

	for (m = 0; m < ECU_MOTORS; m++) {
		any = any || new_settings[m];
		running = running || (started && jl_motor_running(&motor[m]));
	}
	if (!any)
		return;
	for (m = 0; m < ECU_MOTORS; m++) {
		t[m] = table(m, &use);
		changed = changed || !same(&t[m], &hw[m]);
	}
	if (changed) {
		if (!running)
			start_all(t);
		return;
	}
	for (m = 0; m < ECU_MOTORS; m++)
		if (new_settings[m] && !jl_motor_running(&motor[m])) {
			jl_motor_config c = config(m);
			uint32_t s = jl_rt_lock();
			(void)jl_motor_configure(&motor[m], &c);
			jl_rt_unlock(s);
			new_settings[m] = false;
		}
}

const char *motors_error(void)
{
	if (!started)
		return error;
	if (use.engine.max_rpm * use.rpm_pulses * use.motor[STARTER].pole_pairs / 60.0f > 0.4f * 1000.0f * use.motor_pwm_khz[STARTER])
		return "start refused: the starter turns too fast to measure the engine speed";
	return 0;
}

/* -------------------------------------------------------------- operation */

static void run_identify(int wanted)
{
	jl_motor *m;

	if (wanted != identify) {
		if (identify) {
			jl_motor_stop(&motor[identify - 1]);
			new_settings[identify - 1] = true;       /* what was measured counts when it is accepted */
		}
		identify = wanted;
		ident_state = ECU_IDENT_NONE;
		if (wanted)
			ident_state = jl_motor_identify(&motor[wanted - 1]) ? ECU_IDENT_BUSY : ECU_IDENT_FAILED;
	}
	if (!identify || ident_state != ECU_IDENT_BUSY)
		return;
	m = &motor[identify - 1];
	if (m->ident == JL_ID_DONE)
		ident_state = ECU_IDENT_DONE;
	else if (m->ident == JL_ID_FAILED)
		ident_state = ECU_IDENT_FAILED;
}

void motors_step(const ecu_drive *d, bool power_on, float dt)
{
	uint32_t s, now = jl_rt1064_count(STARTER);
	int m;

	apply();
	alive = started && now != seen;
	seen = now;
	if (!started)
		return;
	wait_s += dt;
	s = jl_rt_lock();
	run_identify(power_on ? d->identify : 0);
	for (m = 0; m < ECU_MOTORS; m++) {
		float want = power_on ? d->motor_rpm[m] : 0.0f;

		if (identify == m + 1)
			continue;
		if (want > 0.0f)
			jl_motor_speed(&motor[m], want);
		else
			jl_motor_stop(&motor[m]);
		/* A fault stays visible for a second after the command has gone */
		if (motor[m].state == JL_MOTOR_FAULT && !(want > 0.0f)) {
			fault_s[m] += dt;
			if (fault_s[m] > 1.0f)
				jl_motor_clear(&motor[m]);
		} else {
			fault_s[m] = 0.0f;
		}
	}
	jl_rt_unlock(s);
	jl_lp(&rpm, motor[STARTER].rpm / use.rpm_pulses, jl_lp_k(dt, 0.001f * use.rpm_filter_ms));
}

float motors_v28(bool *valid)
{
	*valid = alive;
	return (float)jl_rt1064_aux(STARTER) * V_28_SCALE;
}

void motors_measure(ecu_measure *o)
{
	int m;

	for (m = 0; m < ECU_MOTORS; m++) {
		const jl_motor *x = &motor[m];
		bool on = started && jl_motor_running(x);
		o->motor_rpm[m] = m == STARTER || on ? x->rpm : 0.0f;
		o->motor_i[m] = on ? jl_abs(x->iq) : 0.0f;
		o->motor_fault[m] = !started || x->state == JL_MOTOR_FAULT;
	}
	o->pump_v = started ? JL_SQRT3 * jl_sqrt(motor[PUMP].vd * motor[PUMP].vd + motor[PUMP].vq * motor[PUMP].vq) : 0.0f;
	o->generator_v.value = motor[STARTER].vbus;
	o->rpm.value = rpm;
	o->rpm.valid = o->generator_v.valid = alive;
	o->ident = ident_state;
	if (identify && ident_state == ECU_IDENT_DONE) {
		const jl_motor_config *c = &motor[identify - 1].cfg;
		o->ident_r = c->r; o->ident_ld = c->ld; o->ident_lq = c->lq; o->ident_flux = c->flux; o->ident_j = c->j;
	}
}

/* A running motor whose control has stopped would keep its last voltages */
void motors_tick(void)
{
	static uint32_t before[ECU_MOTORS], quiet[ECU_MOTORS];
	int m;

	if (!started)
		return;
	for (m = 0; m < ECU_MOTORS; m++) {
		uint32_t now = jl_rt1064_count(m);
		quiet[m] = now == before[m] && jl_motor_running(&motor[m]) ? quiet[m] + 1u : 0u;
		before[m] = now;
		if (quiet[m] >= 3u)
			jl_rt_panic(JL_RT_CRASH_PROGRAM | 1u << 8);
	}
}
