/* Pump and separator with one shunt each. The starter and the converter stay off: their pins are
 * outputs at low level, see make_pins.py */
#include "board.h"
#include "board_pins.h"

#define COUNT (3.3f / 4096.0f)               /* volts at the input per count */
#define V_28_SCALE (COUNT * 106.8f / 6.8f)
#define V_BUS_SCALE (COUNT * 103.0f / 3.0f)
/* 10 kohm from the phase, 1 kohm to ground and 10 kohm to the star point: phase = 12 x input - star point */
#define V_PHASE_SCALE (COUNT * 12.0f)
/* 10 mohm, gain 10. The amplifier turns the sign: current from the bridge to ground lowers the output */
#define AMPS (-COUNT / (10.0f * 0.010f))

enum { FIRST = PUMP, DRIVES = 2 };           /* motor m is number m - FIRST in the tables here */

static jl_rt1064_motor hw[DRIVES];
static jl_motor motor[DRIVES];
static ecu_settings use;
static bool new_settings[DRIVES], started, alive;
static const char *error = "the motor drives are not started";
static float fault_s[DRIVES], late_s;
static int identify;                         /* 1 + motor */
static ecu_ident ident_state;
static uint32_t seen, late_seen;
static int gates;                            /* 1 + motor whose gates are tested */

/* ------------------------------------------------------------------ table */

static jl_rt1064_motor table(int n, const ecu_settings *s)
{
	static const uint8_t slow[SLOW_COUNT] = { 14, 9, 4, 0, 15, 5 };              /* as the enum in board.h */
	static const jl_rt1064_motor pump = {
		/* The amplifier of the pump is only at ADC2 */
		2, 0, 0, 1, 0, 200, 1600, 400, 0, 0, 0, 5,
		{ { 0, JL_ADC_NONE } },
		{ { 3, JL_ADC_IDC }, { 12, JL_ADC_VV }, { 7, JL_ADC_VW }, { 11, JL_ADC_STAR }, { 8, JL_ADC_VBUS } },
		AMPS, 2048.0f, V_28_SCALE, V_PHASE_SCALE, 0, 7, 1.0f / 12.0f, 0, 0, true
	}, separator = {
		1, 1, 0, 1, 0, 200, 1600, 400, 0, 0, 1, 5,
		{ { 10, JL_ADC_IDC }, { 13, JL_ADC_VV }, { 3, JL_ADC_STAR }, { 8, JL_ADC_VBUS }, { 14, JL_ADC_AUX } },
		{ { 1, JL_ADC_VU } },
		AMPS, 2048.0f, V_28_SCALE, V_PHASE_SCALE, 0, 3, 1.0f / 12.0f, slow, SLOW_COUNT, true
	};
	jl_rt1064_motor h = n + FIRST == PUMP ? pump : separator;

	h.pwm_hz = (uint32_t)(s->motor_pwm_khz[n + FIRST] * 1000.0f + 0.5f);
	h.dead_ns = (uint16_t)(s->motor_dead_ns[n + FIRST] + 0.5f);
	return h;
}

bool motors_board(void *ctx, int m, const ecu_settings *s, jl_motor_board *b)
{
	jl_rt1064_motor h;

	(void)ctx;
	if (m == STARTER)
		return true;                             /* not driven: any settings are good */
	h = table(m - FIRST, s);
	if (jl_rt1064_check(&h, 1, jl_rt_ipg_hz))
		return false;
	*b = jl_rt1064_board(&h);
	return true;
}

const char *motors_check(void *ctx, const ecu_settings *s)
{
	(void)ctx;
	if (s->motor_pwm_khz[PUMP] != s->motor_pwm_khz[SEPARATOR])
		return "board V6.1: pump and separator need the same PWM frequency";
	if (s->serial_protocol != (float)ECU_SERIAL_OFF)
		return "board V6.1 has no serial port for other devices";
	return 0;
}

const char *motors_test(void *ctx, int test)
{
	(void)ctx;
	if (test == ECU_TEST_CONVERTER || test == ECU_TEST_PASS)
		return "the converter of board V6.1 stays off";
	return test == ECU_TEST_GATES + STARTER ? "the program does not drive the starter of board V6.1 yet" : 0;
}

/* --------------------------------------------------------------- settings */

void motors_settings(const ecu_settings *s)
{
	use = *s;
	new_settings[0] = new_settings[1] = true;
}

static bool same(const jl_rt1064_motor *a, const jl_rt1064_motor *b) { return a->pwm_hz == b->pwm_hz && a->dead_ns == b->dead_ns; }

static void start_all(const jl_rt1064_motor *t)
{
	jl_motor *list[DRIVES];
	int n;

	jl_rt1064_all_off();
	started = false;
	for (n = 0; n < DRIVES; n++) {
		jl_motor_board b;
		hw[n] = t[n];
		b = jl_rt1064_board(&hw[n]);
		jl_motor_init(&motor[n], &use.motor[n + FIRST], &b);
		list[n] = &motor[n];
		new_settings[n] = false;
	}
	error = motors_check(0, &use);
	if (!error)
		error = jl_rt1064_check(hw, DRIVES, jl_rt_ipg_hz);
	started = !error && jl_rt1064_start(hw, list, DRIVES, jl_rt_ipg_hz, 1);
	seen = late_seen = 0;
}

static void apply(void)
{
	jl_rt1064_motor t[DRIVES];
	bool running = false, changed = !started;
	int n;

	if (!new_settings[0] && !new_settings[1])
		return;
	for (n = 0; n < DRIVES; n++) {
		running = running || (started && jl_motor_running(&motor[n]));
		t[n] = table(n, &use);
		changed = changed || !same(&t[n], &hw[n]);
	}
	if (changed) {
		if (!running)
			start_all(t);
		return;
	}
	for (n = 0; n < DRIVES; n++)
		if (new_settings[n] && !jl_motor_running(&motor[n])) {
			uint32_t s = jl_rt_lock();
			(void)jl_motor_configure(&motor[n], &use.motor[n + FIRST]);
			jl_rt_unlock(s);
			new_settings[n] = false;
		}
}

const char *motors_error(void)
{
	return !started ? error : "start refused: the program does not drive the starter of board V6.1 yet";
}

/* -------------------------------------------------------------- operation */

static void run_identify(int wanted)
{
	const jl_motor *m;

	if (wanted != identify) {
		if (identify > FIRST) {
			jl_motor_stop(&motor[identify - 1 - FIRST]);
			new_settings[identify - 1 - FIRST] = true;       /* what was measured counts when it is accepted */
		}
		identify = wanted;
		ident_state = ECU_IDENT_NONE;
		if (wanted)
			ident_state = wanted > FIRST && jl_motor_identify(&motor[wanted - 1 - FIRST]) ? ECU_IDENT_BUSY : ECU_IDENT_FAILED;
	}
	if (ident_state != ECU_IDENT_BUSY)
		return;
	m = &motor[identify - 1 - FIRST];
	if (m->ident == JL_ID_DONE)
		ident_state = ECU_IDENT_DONE;
	else if (m->ident == JL_ID_FAILED)
		ident_state = ECU_IDENT_FAILED;
}

void motors_step(const ecu_drive *d, const ecu_measure *o, bool power_on, float dt)
{
	uint32_t s, now = jl_rt1064_count(0), late = jl_rt1064_late(0) + jl_rt1064_late(1);
	int n, test = power_on && !d->identify ? d->gates : 0;

	(void)o;
	apply();
	alive = started && now != seen;
	seen = now;
	late_s = started && late - late_seen > 2u ? 1.0f : late_s - dt;
	late_seen = late;
	if (!started)
		return;
	s = jl_rt_lock();
	run_identify(power_on ? d->identify : 0);
	for (n = 0; n < DRIVES; n++) {
		float want = power_on ? d->motor_rpm[n + FIRST] : 0.0f;

		if (identify == n + 1 + FIRST)
			continue;
		if (want > 0.0f)
			jl_motor_speed(&motor[n], want);
		else
			jl_motor_stop(&motor[n]);
		/* A fault stays visible for a second after the command has gone */
		if (motor[n].state == JL_MOTOR_FAULT && !(want > 0.0f)) {
			fault_s[n] += dt;
			if (fault_s[n] > 1.0f)
				jl_motor_clear(&motor[n]);
		} else {
			fault_s[n] = 0.0f;
		}
	}
	if (test != gates) {
		jl_rt1064_gates(gates - 1 - FIRST, false);
		jl_rt1064_gates(test - 1 - FIRST, true);
		gates = test;
	}
	jl_rt_unlock(s);
}

/* In front of a text that never changes: the name of the motor */
const char *motors_text(int m)
{
	static const char *const name[DRIVES] = { "pump off: ", "separator off: " };
	static char text[DRIVES][40];
	const char *part[2];
	unsigned k, n = 0;
	int i = m - FIRST;

	if (!started || i < 0 || motor[i].state != JL_MOTOR_FAULT)
		return 0;
	part[0] = name[i];
	part[1] = jl_motor_fault_name(motor[i].fault);
	for (k = 0; k < 2; k++)
		while (*part[k] && n < sizeof text[i] - 1u)
			text[i][n++] = *part[k]++;
	text[i][n] = 0;
	return text[i];
}

/* ------------------------------------------------------------ measurement */

bool motors_alive(void) { return alive; }
bool motors_late(void) { return late_s > 0.0f; }
float motors_slow(int which) { return (float)jl_rt1064_aux_of(SEPARATOR - FIRST, which); }

float motors_v28(bool *valid)
{
	*valid = alive;
	return motor[0].vbus;
}

/* Two phases of the starter say whether something turns it. How fast, is not measured yet */
static bool stands_still(void)
{
	static float low, high, before_low, before_high, u;
	static int n;

	u = (motors_slow(SLOW_STARTER_U) - motors_slow(SLOW_STARTER_W)) * V_PHASE_SCALE;
	low = jl_min(low, u);
	high = jl_max(high, u);
	if (++n >= 50) {                             /* half a second */
		n = 0;
		before_low = low;
		before_high = high;
		low = high = u;
	}
	return jl_max(high, before_high) - jl_min(low, before_low) < 1.0f;
}

void motors_measure(ecu_measure *o)
{
	bool still = stands_still();
	int n;

	o->motor_rpm[STARTER] = o->motor_i[STARTER] = 0.0f;
	o->motor_fault[STARTER] = false;             /* motors_error() refuses the start of the engine */
	for (n = 0; n < DRIVES; n++) {
		const jl_motor *x = &motor[n];
		bool on = started && jl_motor_running(x);
		o->motor_rpm[n + FIRST] = on ? x->rpm : 0.0f;
		o->motor_i[n + FIRST] = on ? jl_abs(x->iq) : 0.0f;
		o->motor_fault[n + FIRST] = !started || x->state == JL_MOTOR_FAULT;
	}
	o->pump_v = started ? JL_SQRT3 * jl_sqrt(motor[0].vd * motor[0].vd + motor[0].vq * motor[0].vq) : 0.0f;
	o->generator_v.value = motors_slow(SLOW_GENERATOR) * V_BUS_SCALE;
	o->generator_v.valid = alive;
	o->rpm.value = 0.0f;
	o->rpm.valid = alive && still;
	o->converter_i.value = 0.0f;
	o->converter_i.valid = false;
	o->trips = 0;
	o->ident = ident_state;
	if (identify > FIRST && ident_state == ECU_IDENT_DONE) {
		const jl_motor_config *c = &motor[identify - 1 - FIRST].cfg;
		o->ident_r = c->r; o->ident_ld = c->ld; o->ident_lq = c->lq; o->ident_flux = c->flux; o->ident_j = c->j;
	}
}

/* A running motor whose control has stopped would keep its last voltages */
void motors_tick(void)
{
	static uint32_t before[DRIVES], quiet[DRIVES];
	int n;

	if (!started)
		return;
	for (n = 0; n < DRIVES; n++) {
		uint32_t now = jl_rt1064_count(n);
		quiet[n] = now == before[n] && jl_motor_running(&motor[n]) ? quiet[n] + 1u : 0u;
		before[n] = now;
		if (quiet[n] >= 3u)
			jl_rt_panic(JL_RT_CRASH_PROGRAM | 1u << 8);
	}
}
