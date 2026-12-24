#include "jl_buck_rt1064.h"
#include "../../../motor/port/rt1064/jl_rt1064_regs.h"

#define NEVER 0x7FFF
#define SAMPLE_NS 2500               /* two conversions */

static const jl_buck_rt1064 *hw;
static jl_buck *buck;
static jl_buck_output out;
static int16_t half, dead;           /* PWM counts */
static bool open, rest[2], reverse, shorted;
static volatile uint32_t steps;

void jl_buck_rt1064_board(const jl_buck_rt1064 *h, jl_buck_board *b)
{
	b->phases = 2;
	b->pwm_dt = 1.0f / (float)h->pwm_hz;
	b->dt = b->pwm_dt * (float)h->divider;
	b->delay = b->pwm_dt;            /* 0.5 (phase 2) to 1.5 periods (phase 1) */
	b->dead = 1.0e-9f * (float)(h->dead_ns > h->driver_dead_ns ? h->dead_ns : h->driver_dead_ns);
	b->min_on = 0.25e-6f;
}

static uint32_t common(uint32_t a, uint32_t b)
{
	while (b) {
		uint32_t r = a % b;
		a = b;
		b = r;
	}
	return a;
}

const char *jl_buck_rt1064_check(const jl_buck_rt1064 *h, const jl_rt1064_motor *motors, int count, uint32_t ipg_hz)
{
	uint32_t mhz = ipg_hz / 1000000u, period, sample = SAMPLE_NS * mhz / 1000u, at[2];
	int n, k;

	if (h->pwm < 1 || h->pwm > 4 || h->trigger > 3)
		return "PWM unit or ADC trigger of the converter";
	if (h->pwm_hz == 0 || h->divider < 2 || h->divider > 8 || ipg_hz / h->pwm_hz / 2u < 250u ||
	    ipg_hz / h->pwm_hz * h->divider / 2u > 30000u)
		return "frequency of the converter";
	if (h->adc1_i > 15 || h->adc1_v_in > 15 || h->adc2_i > 15 || h->adc2_v_out > 15)
		return "ADC channel of the converter";
	if (h->fault_current > 3 || h->fault_reverse > 3 || h->fault_gate > 3 || h->fault_voltage > 3 ||
	    (1u << h->fault_current | 1u << h->fault_reverse | 1u << h->fault_gate | 1u << h->fault_voltage) != 15u)
		return "trip inputs of the converter";
	period = ipg_hz / h->pwm_hz / 2u * 2u * h->divider;
	at[0] = h->sample_at_ns * mhz / 1000u;
	at[1] = at[0] + ipg_hz / h->pwm_hz / 2u;
	for (n = 0; n < count; n++) {
		uint32_t t = ipg_hz / motors[n].pwm_hz / 2u * 2u, g = common(t, period);
		uint32_t busy = 1200u * motors[n].segments * mhz / 1000u, start = t - (uint32_t)jl_rt1064_shift(motors, count, n, ipg_hz);

		if (motors[n].pwm == h->pwm || motors[n].trigger == h->trigger)
			return "a motor and the converter use the same unit";
		for (k = 0; k < 2; k++) {
			uint32_t d = (at[k] + 64u * g - start) % g;      /* start < 64 g by far */
			if (d < busy || g - d < sample)
				return "motors and converter measure at the same time: use 20 or 40 kHz for the motors";
		}
	}
	return 0;
}

/* ----------------------------------------------------------------- set-up */

static void setup(uint32_t ipg_hz)
{
	volatile jl_rt_pwm *p = JL_RT_PWM(hw->pwm);
	volatile jl_rt_etc *e = JL_RT_ETC;
	uint32_t mhz = ipg_hz / 1000000u;
	unsigned hard = 1u << hw->fault_current | 1u << hw->fault_gate | 1u << hw->fault_voltage;
	int32_t at = (int32_t)(hw->sample_at_ns * mhz / 1000u), lead = (int32_t)(hw->sample_lead_ns * mhz / 1000u);
	int32_t all;
	int k;

	*JL_RT_CCGR(4u) |= 3u << (16 + 2 * (hw->pwm - 1));
	half = (int16_t)(ipg_hz / hw->pwm_hz / 2u);
	dead = (int16_t)((hw->dead_ns * mhz + 999u) / 1000u);
	all = half * hw->divider;            /* half of a control period */
	open = rest[0] = rest[1] = reverse = shorted = false;

	p->MCTRL = PWM_MCTRL_CLDOK(15u);
	p->OUTEN = 0;
	p->MASK = PWM_MASK_NOW | PWM_MASK_A(15u) | PWM_MASK_B(15u);
	p->FFILT = 2u << 8 | 25u;
	/* The current limits go away by themselves at the next period, the others are cleared here */
	p->FCTRL = (uint16_t)((1u << hw->fault_current | 1u << hw->fault_reverse) << 8 | 0xF0u);
	p->FSTS = 0x00FFu;
	p->FCTRL2 = 0;
	p->DTSRCSEL = 0;
	for (k = 0; k < 4; k++) {
		volatile jl_rt_pwm_sm *s = &p->SM[k];
		/* The middle of the pulse is at 0. It has to come "middle" after the common start */
		int32_t middle = at + (k & 1) * half, first = -middle;

		while (first < -half)
			first += 2 * half;
		s->CTRL2 = PWM_CTRL2_INDEP;
		s->CTRL = PWM_CTRL_FULL;
		s->OCTRL = 0;
		s->DTCNT0 = s->DTCNT1 = 0;
		s->VAL0 = 0;
		s->VAL2 = s->VAL4 = s->VAL5 = NEVER;
		s->VAL3 = (uint16_t)(int16_t)-half;
		s->TCTRL = 0;
		if (k < 2) {
			s->INIT = (uint16_t)(int16_t)first;
			s->VAL1 = (uint16_t)(half - 1);
			s->DISMAP0 = (uint16_t)(0xF000u | 15u << 8 | 15u << 4 | hard);
		} else {
			int32_t trigger = middle - lead - all;       /* these two start at -all together with the motors */
			s->INIT = (uint16_t)(int16_t)-all;
			s->VAL1 = (uint16_t)(all - 1);
			s->VAL3 = NEVER;
			s->VAL4 = (uint16_t)(int16_t)trigger;
			s->TCTRL = PWM_TCTRL_VAL4;
			s->DISMAP0 = 0xF000u;
		}
	}
	p->MCTRL = PWM_MCTRL_LDOK(15u);
	p->OUTEN = (uint16_t)(PWM_OUTEN_A(3u) | PWM_OUTEN_B(3u));

	for (k = 0; k < 2; k++) {
		volatile jl_rt_etc_trig *t = &e->TRIG[hw->trigger + 4 * k];
		uint32_t a = k ? hw->adc2_i : hw->adc1_i, b = k ? hw->adc2_v_out : hw->adc1_v_in;

		t->COUNTER = 0;
		/* Back to back. The interrupt comes after the voltage of ADC2, the last of the four values */
		t->CHAIN[0] = 1u << 12 | 1u << 4 | a | (1u << 12 | 1u << 5 | b | (k ? 1u << 13 : 0u)) << 16;
		t->CTRL = (uint32_t)(7 - hw->trigger) << 12 | 1u << 8;
		e->CTRL |= 1u << (hw->trigger + 4 * k);
		jl_rt1064_xbar(XBAR_IN_PWM_TRIG(hw->pwm, 2u + (unsigned)k), XBAR_OUT_ADC_ETC_TRIG(hw->trigger + 4u * (unsigned)k));
	}
}

static void started(void)                        /* the first, shortened periods are over */
{
	volatile jl_rt_pwm *p = JL_RT_PWM(hw->pwm);

	p->SM[0].INIT = p->SM[1].INIT = (uint16_t)(int16_t)-half;
	p->MCTRL = PWM_MCTRL_RUN(15u) | PWM_MCTRL_LDOK(3u);
}

/* -------------------------------------------------------------- interrupt */

JL_FAST static void write_phase(volatile jl_rt_pwm_sm *s, int k)
{
	int16_t rise_a = NEVER, fall_a = (int16_t)-half, rise_b = NEVER, fall_b = (int16_t)-half;
	int16_t a = (int16_t)(out.high[k] * (float)half + 0.5f);
	int16_t low = (int16_t)(out.low[k] * 2.0f * (float)half + 0.5f);
	bool until = false;

	switch (out.leg[k]) {
	case JL_BUCK_LEG_PWM:
		if (a <= 0)
			break;
		rise_a = (int16_t)-a;
		fall_a = a;
		until = out.low[k] < 0.0f && a + dead < half;
		if (until) {
			rise_b = (int16_t)(a + dead);
			fall_b = (int16_t)(-a - dead);
		} else if (rest[k]) {
			/* The low side is still on from the period before. It has to open before the
			 * high side closes, and has no second pulse in this one */
			fall_b = a + dead < half ? (int16_t)(-a - dead) : (int16_t)-half;
		} else if (low > 0 && a + dead + low < half) {
			rise_b = (int16_t)(a + dead);
			fall_b = (int16_t)(a + dead + low);
		}
		break;
	case JL_BUCK_LEG_LOW:
		rise_b = 0;
		fall_b = low;
		break;
	case JL_BUCK_LEG_ON:
		rise_a = (int16_t)-half;
		fall_a = NEVER;
		if (low > 0) {
			rise_b = (int16_t)(-low / 2);
			fall_b = (int16_t)(low / 2);
			fall_a = (int16_t)(rise_b - dead);
			rise_a = (int16_t)(fall_b + dead);
		}
		break;
	default:
		break;
	}
	rest[k] = until;
	s->VAL2 = (uint16_t)rise_a;
	s->VAL3 = (uint16_t)fall_a;
	s->VAL4 = (uint16_t)rise_b;
	s->VAL5 = (uint16_t)fall_b;
}

JL_FAST static void step(void)
{
	volatile jl_rt_pwm *p = JL_RT_PWM(hw->pwm);
	volatile jl_rt_etc *e = JL_RT_ETC;
	uint32_t r1 = e->TRIG[hw->trigger].RESULT[0], r2 = e->TRIG[hw->trigger + 4].RESULT[0];
	uint16_t status = p->FSTS;
	unsigned now = status >> 8 & 15u, was = status & 15u, clear;
	jl_buck_sample s;
	bool on;

	s.i[0] = ((float)(r1 & 0xFFFu) - hw->zero_count) * hw->amps_per_count;
	s.i[1] = ((float)(r2 & 0xFFFu) - hw->zero_count) * hw->amps_per_count;
	s.i[2] = s.i[3] = 0.0f;
	s.v_in = (float)(r1 >> 16 & 0xFFFu) * hw->volts_per_count_in;
	s.v_out = (float)(r2 >> 16 & 0xFFFu) * hw->volts_per_count_out;
	s.trip_current = (was >> hw->fault_current & 1u) != 0;
	s.trip_reverse = (was >> hw->fault_reverse & 1u) != 0 && !reverse;
	s.trip_gate = (was >> hw->fault_gate & 1u) != 0;
	s.trip_voltage = (was >> hw->fault_voltage & 1u) != 0;
	jl_buck_step(buck, &s, &out);
	on = out.leg[0] != JL_BUCK_LEG_OFF || out.leg[1] != JL_BUCK_LEG_OFF;

	if (!on)
		p->MASK = PWM_MASK_NOW | PWM_MASK_A(15u) | PWM_MASK_B(15u);
	if (out.allow_reverse != reverse) {
		unsigned a = 15u & ~(1u << hw->fault_reverse), b = out.allow_reverse ? a : 15u;
		reverse = out.allow_reverse;
		p->SM[0].DISMAP0 = p->SM[1].DISMAP0 = (uint16_t)(0xF000u | 15u << 8 | b << 4 | a);
	}
	p->MCTRL = PWM_MCTRL_RUN(15u) | PWM_MCTRL_CLDOK(3u);
	write_phase(&p->SM[0], 0);
	write_phase(&p->SM[1], 1);
	p->MCTRL = PWM_MCTRL_RUN(15u) | PWM_MCTRL_LDOK(3u);
	/* From off, the outputs open one step later, when the new values are in use */
	if (on && open)
		p->MASK = (uint16_t)(PWM_MASK_NOW | PWM_MASK_A(12u) | PWM_MASK_B(12u));
	open = on;

	/* The lasting trips stay until everything is off by the program too and the input is good */
	clear = was & (1u << hw->fault_current | 1u << hw->fault_reverse);
	if (!on)
		clear |= was & ~now;
	if (clear)
		p->FSTS = (uint16_t)(0x00F0u | clear);

	if (buck->short_input != shorted) {
		shorted = buck->short_input;
		if (hw->short_input)
			hw->short_input(shorted);
	}
	steps++;
}

/* -------------------------------------------------------------- interface */

void jl_buck_rt1064_use(const jl_buck_rt1064 *h, jl_buck *b)
{
	static jl_rt1064_partner partner;

	hw = h;
	buck = b;
	steps = 0;
	if (!h) {
		jl_rt1064_with(0);
		return;
	}
	partner.pwm = h->pwm;
	partner.done = 1u << (h->trigger + 4);
	partner.setup = setup;
	partner.started = started;
	partner.step = step;
	jl_rt1064_with(&partner);
}

uint32_t jl_buck_rt1064_count(void) { return steps; }

uint8_t jl_buck_rt1064_faults(void) { return hw ? (uint8_t)(JL_RT_PWM(hw->pwm)->FSTS >> 8 & 15u) : 0; }
