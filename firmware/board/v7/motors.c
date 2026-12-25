#include "board.h"
#include "board_pins.h"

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
static float fault_s[ECU_MOTORS], rpm;
static int identify;                         /* 1 + motor */
static ecu_ident ident_state;
static uint32_t seen;                        /* control steps of the starter at the last look */
static bool alive;
static int gates;                            /* 1 + motor whose gates are tested */
static uint8_t trip_age[7];                  /* 10 ms steps since a trip input was active */
static jl_rectifier rectifier;               /* the bridge of the starter while the engine turns it */

/* ------------------------------------------------------------------ table */

/* Trip inputs, all active low: FAULT0 its own current, FAULT2 the 12 V of the drivers */
#define TRIPS 0x05u

static jl_rt1064_motor table(int m, const ecu_settings *s)
{
	static const jl_rt1064_motor starter = {
		3, 0, 0, 1, 0, 100, 1500, 120, TRIPS, 0, 0, 4,
		{ { 13, JL_ADC_IU }, { 5, JL_ADC_IV }, { 10, JL_ADC_VU }, { 12, JL_ADC_VW } },
		{ { 1, JL_ADC_IW }, { 8, JL_ADC_VBUS }, { 11, JL_ADC_VV }, { 9, JL_ADC_AUX } },
		AMPS(0.001f), 2048.0f, V_BUS_SCALE, V_BUS_SCALE, 0, 0, 0.0f, 0, 0, false
	}, pump = {
		2, 1, 0, 1, 0, 100, 1500, 120, TRIPS, 0, 1, 2,
		{ { 14, JL_ADC_IU }, { 6, JL_ADC_IV }, { 0, JL_ADC_NONE }, { 0, JL_ADC_NONE } },
		{ { 2, JL_ADC_IW }, { 9, JL_ADC_VBUS }, { 0, JL_ADC_NONE }, { 0, JL_ADC_NONE } },
		AMPS(0.002f), 2048.0f, V_28_SCALE, V_PHASE_SCALE, 0, 0, 0.0f, 0, 0, false
	}, separator = {
		1, 2, 0, 1, 0, 100, 1500, 120, TRIPS, 0, 2, 2,
		{ { 3, JL_ADC_IU }, { 7, JL_ADC_IV }, { 0, JL_ADC_NONE }, { 0, JL_ADC_NONE } },
		{ { 3, JL_ADC_IW }, { 9, JL_ADC_VBUS }, { 0, JL_ADC_NONE }, { 0, JL_ADC_NONE } },
		AMPS(0.002f), 2048.0f, V_28_SCALE, V_PHASE_SCALE, 0, 0, 0.0f, 0, 0, false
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

const char *motors_check(void *ctx, const ecu_settings *s)
{
	jl_rt1064_motor t[ECU_MOTORS];
	const char *e = converter_check(s, 0);
	int m;

	(void)ctx;
	for (m = 0; m < ECU_MOTORS; m++)
		t[m] = table(m, s);
	return e ? e : converter_check(s, t);
}

const char *motors_test(void *ctx, int test) { (void)ctx; (void)test; return 0; }

/* --------------------------------------------------------------- settings */

/* Trip pins, all active low. Too much current stops its own bridge, the rest is for all */
static void trip_pins(void)
{
	static const uint8_t t[7][3] = {     /* input of XBAR1, PWM unit, FAULT input */
		{ 8, 3, 0 }, { 6, 2, 0 }, { 7, 1, 0 }, { 9, 4, 0 }, { 18, 4, 1 },      /* ST, FP, SP, BK, REV */
		{ 15, 4, 2 }, { 14, 4, 3 }                                             /* 12V, OV */
	};
	int k;

	for (k = 0; k < 7; k++)
		jl_rt1064_trip_pin(t[k][0], t[k][1], t[k][2]);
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
		hw[m] = t[m];
		b = jl_rt1064_board(&hw[m]);
		jl_motor_init(&motor[m], &use.motor[m], &b);
		list[m] = &motor[m];
		new_settings[m] = false;
	}
	/* Motor 1 of the units has the shortest way: the order here is also the order of the triggers */
	trip_pins();
	converter_init(&use);
	error = jl_rt1064_check(hw, ECU_MOTORS, jl_rt_ipg_hz);
	if (!error)
		error = converter_check(&use, hw);
	started = !error && jl_rt1064_start(hw, list, ECU_MOTORS, jl_rt_ipg_hz, 1);
	if (started) {
		/* Below 4 A the diodes make so little heat that it does not matter */
		jl_rectifier_config c = { 0.0f, 0.0f, 0.0f, 0.0f, 6.0f, 4.0f, 2.5f };
		jl_rectifier_rt1064_times(&hw[STARTER], &c);
		jl_rectifier_init(&rectifier, &c);
		(void)jl_rectifier_rt1064_use(&rectifier, &hw[STARTER], &motor[STARTER], STARTER, jl_rt_ipg_hz);
	}
	seen = 0;
}

static void apply(void)
{
	jl_rt1064_motor t[ECU_MOTORS];
	bool running = started && converter_busy(), changed = !started, any = false;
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
			uint32_t s = jl_rt_lock();
			(void)jl_motor_configure(&motor[m], &use.motor[m]);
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
	return converter_lock();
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

void motors_step(const ecu_drive *d, const ecu_measure *o, bool power_on, float dt)
{
	uint32_t s, now = jl_rt1064_count(STARTER);
	int m, measure = power_on ? d->identify : 0;
	int test = power_on && !measure ? d->gates : 0;
	bool passing, starter = measure == STARTER + 1 || (power_on && (d->pass || d->motor_rpm[STARTER] > 0.0f));

	apply();
	alive = started && now != seen;
	seen = now;
	if (!started)
		return;
	converter_step(&use, starter, power_on && d->converter, o, dt);
	passing = converter_passing();
	s = jl_rt_lock();
	if (measure == STARTER + 1 && !passing) {        /* the converter needs some ms to get ready */
		run_identify(0);
		ident_state = converter_no_starter() ? ECU_IDENT_FAILED : ECU_IDENT_BUSY;
	} else {
		run_identify(measure);
	}
	for (m = 0; m < ECU_MOTORS; m++) {
		float want = power_on ? d->motor_rpm[m] : 0.0f;

		if (identify == m + 1)
			continue;
		if (m == STARTER && !passing)
			want = 0.0f;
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
	if (test != gates) {                             /* once: after a trip it stays off */
		jl_rt1064_gates(gates - 1, false);
		jl_rt1064_gates(test - 1, true);
		gates = test;
	}
	jl_rectifier_enable(&rectifier, power_on && !starter && !passing && use.rectifier > 0.5f && use.engine.has_generator);
	jl_rt_unlock(s);
	jl_lp(&rpm, motor[STARTER].rpm / use.rpm_pulses, jl_lp_k(dt, 0.001f * use.rpm_filter_ms));
}

/* In front of a text that never changes: the name of the motor */
const char *motors_text(int m)
{
	static const char *const name[ECU_MOTORS] = { "starter off: ", "pump off: ", "separator off: " };
	static char text[ECU_MOTORS][40];
	const char *part[2];
	unsigned k, n = 0;

	if (!started)
		return 0;
	if (motor[m].state == JL_MOTOR_FAULT)
		part[1] = jl_motor_fault_name(motor[m].fault);
	else if (gates == m + 1 && !jl_rt1064_gates_on(m))
		part[1] = jl_motor_fault_name(JL_MF_HARDWARE);
	else
		return 0;
	part[0] = name[m];
	for (k = 0; k < 2; k++)
		while (*part[k] && n < sizeof text[m] - 1u)
			text[m][n++] = *part[k]++;
	text[m][n] = 0;
	return text[m];
}

/* What the seven comparator lines say, held for a second so that a person can see it */
static uint8_t trips(void)
{
	unsigned c = converter_trips(), now, all = 0, k;

	now = (jl_rt1064_faults(STARTER) & 1u) | (jl_rt1064_faults(PUMP) & 1u) << 1 | (jl_rt1064_faults(SEPARATOR) & 1u) << 2 | c << 3;
	for (k = 0; k < 7; k++) {
		if (now >> k & 1u)
			trip_age[k] = 101;
		else if (trip_age[k])
			trip_age[k]--;
		all |= trip_age[k] ? 1u << k : 0u;
	}
	return (uint8_t)all;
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
	if (converter_no_starter())
		o->motor_fault[STARTER] = true;
	o->converter_i.value = converter_amps();
	o->converter_i.valid = alive;
	o->pump_v = started ? JL_SQRT3 * jl_sqrt(motor[PUMP].vd * motor[PUMP].vd + motor[PUMP].vq * motor[PUMP].vq) : 0.0f;
	o->generator_v.value = motor[STARTER].vbus;
	o->rpm.value = rpm;
	o->rpm.valid = o->generator_v.valid = alive;
	o->ident = ident_state;
	o->trips = started ? trips() : 0;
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
		bool busy = jl_motor_running(&motor[m]) || (m == STARTER && jl_rectifier_rt1064_active());
		quiet[m] = now == before[m] && busy ? quiet[m] + 1u : 0u;
		before[m] = now;
		if (quiet[m] >= 3u)
			jl_rt_panic(JL_RT_CRASH_PROGRAM | 1u << 8);
	}
	{
		static uint32_t last, still;
		uint32_t now = converter_count();
		still = now == last && converter_busy() ? still + 1u : 0u;
		last = now;
		if (still >= 3u)
			jl_rt_panic(JL_RT_CRASH_PROGRAM | 1u << 8);
	}
}
