/*
 * The converter next to three motors on the RT1064 port, without an RT1064: registers are normal
 * memory. A model of the PWM unit turns what is written there into gate signals for the power stage
 * of buck_sim.h, edge by edge. See test_port.c for what this proves and what not.
 */
#include <stdio.h>
#include "buck_sim.h"
#include "motor/port/rt1064/jl_rt1064_regs.h"
#include "power/port/rt1064/jl_buck_rt1064.c"        /* to look at its set-up before the counters run */

static int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)
#define NEAR(a, b, tol) do { double a_ = (a), b_ = (b); checks++; if (!(fabs(a_ - b_) <= (tol))) { failures++; \
	printf("%s:%d: %s = %g, expected %g\n", __FILE__, __LINE__, #a, a_, b_); } } while (0)

static _Alignas(16) uint8_t aips[0x400000], scs[0x1000];
uint8_t *jl_rt_fake(uint32_t a)
{
	if (a >= 0xE000E000u)
		return scs + (a - 0xE000E000u);
	if (a < 0x40000000u || a >= 0x40400000u) {
		printf("access to unknown address %08x\n", (unsigned)a);
		failures++;
		return scs;
	}
	return aips + (a - 0x40000000u);
}

static float bus;

static jl_rt1064_motor hw_entry(unsigned pwm, unsigned trig, uint32_t hz)
{
	jl_rt1064_motor h;
	memset(&h, 0, sizeof h);
	h.pwm = (uint8_t)pwm; h.trigger = (uint8_t)trig; h.pwm_hz = hz; h.divider = 1;
	h.dead_ns = 200; h.driver_dead_ns = 100; h.sense_settle_ns = 1500; h.sample_lead_ns = 120;
	h.faults = 0x0D; h.commutation_timer = (uint8_t)trig; h.segments = 4;
	h.adc1[0] = (jl_adc_slot){ (uint8_t)(8 + trig), JL_ADC_IU }; h.adc2[0] = (jl_adc_slot){ 1, JL_ADC_IW };
	h.adc1[1] = (jl_adc_slot){ 5, JL_ADC_IV }; h.adc2[1] = (jl_adc_slot){ 9, JL_ADC_VBUS };
	h.adc1[2] = (jl_adc_slot){ 10, JL_ADC_VU }; h.adc2[2] = (jl_adc_slot){ 11, JL_ADC_VV };
	h.adc1[3] = (jl_adc_slot){ 12, JL_ADC_VW }; h.adc2[3] = (jl_adc_slot){ 15, JL_ADC_AUX };
	h.amps_per_count = 82.5f / 4096.0f; h.zero_count = 2048;
	h.volts_per_count_bus = 50.0f / 4096.0f; h.volts_per_count_phase = 50.0f / 4096.0f;
	return h;
}

static jl_motor_config config(bool sixstep, float pp, float rpm_max)
{
	jl_motor_config c;
	memset(&c, 0, sizeof c);
	c.mode = sixstep ? 1 : 0;
	c.pole_pairs = pp; c.r = 0.035f; c.ld = c.lq = 22e-6f; c.flux = 0.00085f; c.j = 6e-6f;
	c.i_max = 25; c.i_brake = 5; c.i_trip = 32; c.v_min = 9; c.v_max = 40; c.duty_max = 0.94f; c.rpm_max = rpm_max;
	c.align_s = 0.2f; c.i_start = 10; c.open_accel = 8000; c.open_rpm = 2500; c.open_max_s = 0.5f; c.retries = 2;
	c.accel = c.decel = 60000; c.speed_bw = 15; c.observer_gain = 1; c.advance_deg = 5; c.start_duty = 0.1f;
	return c;
}

static uint32_t count(double value, double scale, double zero)
{
	double n = floor(value / scale + zero + 0.5);
	return (uint32_t)(n < 0 ? 0 : (n > 4095 ? 4095 : n));
}

static bool side_a[2], side_b[2];
static uint16_t val[2][4];
static int short_calls;
static void on_short(bool on) { short_calls += on ? 1 : 100; }

/* The two outputs of a submodule: each is set by one compare value and taken back by another */
static void conv_gates(buck_sim *s, int k, bool *a, bool *b)
{
	volatile jl_rt_pwm *p = JL_RT_PWM(4u);
	double from = (s->n[k] - BS_STEPS / 2) * 1650.0 / BS_STEPS, to = from + 1650.0 / BS_STEPS;
	int j;

	if (s->n[k] == 0 && (p->MCTRL >> k & 1u)) {  /* loaded at the end of the period */
		val[k][0] = p->SM[k].VAL2; val[k][1] = p->SM[k].VAL3; val[k][2] = p->SM[k].VAL4; val[k][3] = p->SM[k].VAL5;
		p->MCTRL &= (uint16_t)~(1u << k);
	}
	for (j = 0; j < 4; j++) {
		double at = (int16_t)val[k][j];
		if (at >= from && at < to)
			*(j < 2 ? &side_a[k] : &side_b[k]) = !(j & 1);
	}
	CHECK((p->MASK & PWM_MASK_A(1u << k)) != 0 || p->OUTEN == 0x330u);
	*a = side_a[k] && !(p->MASK & PWM_MASK_A(1u << k));
	*b = side_b[k] && !(p->MASK & PWM_MASK_B(1u << k));
}

static void conv_control(buck_sim *s)
{
	volatile jl_rt_pwm *p = JL_RT_PWM(4u);
	volatile jl_rt_etc *e = JL_RT_ETC;
	unsigned map_b = p->SM[0].DISMAP0 >> 4 & 15u;
	uint16_t flags = 0, before;

	e->TRIG[3].RESULT[0] = count((double)s->s.i[0], (double)hw->amps_per_count, 2048) |
		count((double)s->s.v_in, (double)hw->volts_per_count_in, 0) << 16;
	e->TRIG[7].RESULT[0] = count((double)s->s.i[1], (double)hw->amps_per_count, 2048) |
		count((double)s->s.v_out, (double)hw->volts_per_count_out, 0) << 16;
	flags = (uint16_t)((s->saw_i ? 1 : 0) | (s->saw_rev || (s->reverse_ok && (s->i[0] < -5.0 || s->i[1] < -5.0)) ? 2 : 0) | (s->latched_gate ? 4 : 0) | (s->latched_v ? 8 : 0));
	if (s->latched_v && s->ov_t > 0.0)
		flags |= 0x800;
	if (s->latched_gate && s->v_out < 13.0)
		flags |= 0x400;
	s->saw_i = s->saw_rev = false;
	p->FSTS = before = flags;
	e->DONE0_1_IRQ = 1u << 7;
	jl_rt1064_irq();
	if (p->FSTS != before) {                     /* a written one clears a flag */
		CHECK((p->FSTS & 0xFFF0u) == 0x00F0u);
		CHECK(!(p->FSTS & flags >> 8 & 15u));
		if (p->FSTS & 8u)
			s->latched_v = false;
		if (p->FSTS & 4u)
			s->latched_gate = false;
	} else {
		CHECK(!(flags & 3u));
	}
	s->reverse_ok = !(map_b & 2u);
	CHECK((p->SM[0].DISMAP0 & 0xF0Fu) == 0xF0Du && p->SM[0].DISMAP0 == p->SM[1].DISMAP0);
	s->shorted_gen = buck->short_input;
}

static jl_buck_rt1064 conv_table(void)
{
	jl_buck_rt1064 h;
	memset(&h, 0, sizeof h);
	h.pwm = 4; h.trigger = 3; h.pwm_hz = 80000; h.divider = 2; h.sample_at_ns = 9500; h.sample_lead_ns = 120;
	h.dead_ns = 250; h.driver_dead_ns = 200;
	h.adc1_i = 4; h.adc1_v_in = 8; h.adc2_i = 4; h.adc2_v_out = 9;
	h.fault_current = 0; h.fault_reverse = 1; h.fault_gate = 2; h.fault_voltage = 3;
	h.amps_per_count = 165.0f / 4096.0f; h.zero_count = 2048;
	h.volts_per_count_in = 153.0f / 4096.0f; h.volts_per_count_out = 46.27f / 4096.0f;
	h.short_input = on_short;
	return h;
}

static void converter(void)
{
	static buck_sim s;
	static jl_buck c;
	static jl_motor m[3];
	jl_motor *mp[3] = { &m[0], &m[1], &m[2] };
	jl_buck_rt1064 h = conv_table();
	jl_rt1064_motor t[3];
	jl_buck_config cc = bs_config();
	jl_buck_board cb = bs_board();
	volatile jl_rt_pwm *p = JL_RT_PWM(4u);
	int k, n;

	memset(aips, 0, sizeof aips);
	t[0] = hw_entry(3, 0, 20000); t[1] = hw_entry(2, 1, 40000); t[2] = hw_entry(1, 2, 40000);
	t[1].segments = t[2].segments = 2;
	t[1].shared_vbus = t[2].shared_vbus = &bus;

	/* When do they measure? */
	CHECK(jl_buck_rt1064_check(&h, t, 3, 132000000u) == 0);
	t[1].pwm_hz = 20000; CHECK(jl_buck_rt1064_check(&h, t, 3, 132000000u) == 0);
	t[0].pwm_hz = 40000; CHECK(jl_buck_rt1064_check(&h, t, 3, 132000000u) == 0);
	t[1].pwm_hz = 30000; CHECK(jl_buck_rt1064_check(&h, t, 3, 132000000u) != 0); t[1].pwm_hz = 40000;
	h.sample_at_ns = 12500; CHECK(jl_buck_rt1064_check(&h, t, 3, 132000000u) != 0); h = conv_table();
	h.sample_at_ns = 1000; CHECK(jl_buck_rt1064_check(&h, t, 3, 132000000u) != 0); h = conv_table();
	h.pwm = 2; CHECK(jl_buck_rt1064_check(&h, t, 3, 132000000u) != 0); h = conv_table();
	h.trigger = 1; CHECK(jl_buck_rt1064_check(&h, t, 3, 132000000u) != 0); h = conv_table();
	h.fault_gate = 1; CHECK(jl_buck_rt1064_check(&h, t, 3, 132000000u) != 0); h = conv_table();
	t[0].pwm_hz = 20000;

	jl_buck_rt1064_board(&h, &cb);
	NEAR(cb.dt, 25e-6, 1e-9);
	NEAR(cb.dead, 250e-9, 1e-12);
	jl_buck_init(&c, &cc, &cb);
	CHECK(!c.config_error);
	jl_buck_rt1064_use(&h, &c);

	/* The first periods: counters start together. Phase 1 has the middle of its pulse, the count 0,
	 * 9.5 us later, phase 2 another 6.25 us later. The triggers come 120 ns before them. */
	setup(132000000u);
	for (k = 0; k < 2; k++) {
		int init = (int16_t)p->SM[k].INIT, at = init <= 0 ? -init : 1650 - init, trig = (int16_t)p->SM[2 + k].VAL4 - (int16_t)p->SM[2 + k].INIT;
		CHECK(init >= -825 && init < 825 && p->SM[k].VAL1 == 824);
		CHECK((at - (1254 + 825 * k) + 3300) % 1650 == 0);
		CHECK(trig == 1254 + 825 * k - 15);
		CHECK((int16_t)p->SM[2 + k].INIT == -1650 && p->SM[2 + k].VAL1 == 1649 && p->SM[2 + k].TCTRL == 0x10u);
		CHECK(p->SM[k].CTRL2 == PWM_CTRL2_INDEP && p->SM[k].VAL2 == NEVER && p->SM[k].VAL4 == NEVER);
	}
	for (k = 0; k < 3; k++) {
		jl_motor_config mc = config(false, 4, 30000);
		jl_motor_board mb = jl_rt1064_board(&t[k]);
		jl_motor_init(&m[k], &mc, &mb);
	}
	CHECK(jl_rt1064_start(t, mp, 3, 132000000u, 1));
	CHECK(JL_RT_ETC->CTRL == 0x8Fu);
	CHECK((JL_RT_XBAR1_SEL[106 / 2] & 0x7Fu) == 54 && (JL_RT_XBAR1_SEL[110 / 2] & 0x7Fu) == 55);
	CHECK(JL_RT_ETC->TRIG[3].CHAIN[0] == 0x10281014u && JL_RT_ETC->TRIG[7].CHAIN[0] == 0x30291014u);
	CHECK(JL_RT_ETC->TRIG[3].CTRL == 0x4100u && JL_RT_ETC->TRIG[7].CTRL == 0x4100u);
	CHECK((p->MCTRL & 0xF00u) == 0xF00u && p->OUTEN == 0x330u && (p->MASK & 0xFF0u) == 0xFF0u);
	CHECK((int16_t)p->SM[0].INIT == -825 && (int16_t)p->SM[1].INIT == -825);
	CHECK(p->FCTRL == 0x03F0u);

	/* It works through its registers as it does without them */
	bs_init(&s);
	s.dead = 0;
	s.gates = conv_gates;
	s.control = conv_control;
	s.v_gen = 75; s.v_in = 73.4;
	jl_buck_command(&c, JL_BUCK_DOWN);
	s.load = 15;
	for (n = 0; n < 4000; n++) bs_period(&s, &c);
	CHECK(c.state == JL_BUCK_WORKING);
	NEAR(c.i_out, 40, 1.5);
	s.battery = false;
	bs_clear(&s);
	for (n = 0; n < 2000; n++) bs_period(&s, &c);
	NEAR(s.v_out, 28, 0.2);
	CHECK(s.v_out_max < 30.6 && s.both == 0.0 && s.i_max < 33 && s.i_min > -1);
	s.load = 0.4;
	bs_clear(&s);
	for (n = 0; n < 4000; n++) bs_period(&s, &c);
	NEAR(s.v_out, 28, 0.2);
	CHECK(s.both == 0.0 && s.i_min > -4 && c.trips_reverse == 0);
	s.load = 12;                         /* a trip, and it comes back */
	s.latched_v = true;
	for (n = 0; n < 2000; n++) bs_period(&s, &c);
	CHECK(c.trips_voltage == 1 && c.state == JL_BUCK_WORKING);
	NEAR(s.v_out, 28, 0.2);
	jl_buck_command(&c, JL_BUCK_OFF);
	for (n = 0; n < 4; n++) bs_period(&s, &c);
	CHECK((p->MASK & 0xFF0u) == 0xFF0u && s.i[0] == 0.0);

	bs_init(&s);                         /* start: battery to starter */
	s.dead = 0;
	s.gates = conv_gates;
	s.control = conv_control;
	jl_buck_init(&c, &cc, &cb);
	jl_buck_command(&c, JL_BUCK_PASS);
	for (n = 0; n < 4000; n++) bs_period(&s, &c);
	s.starter = 40;
	for (n = 0; n < 4000; n++) bs_period(&s, &c);
	CHECK(jl_buck_passing(&c) && s.boot[0] > 9.5 && s.boot[1] > 9.5 && s.both == 0.0 && c.trips_reverse == 0);
	NEAR(c.i_out, -40, 2.5);
	NEAR(c.v_out - c.v_in, 0.3, 0.25);
	CHECK((p->SM[0].DISMAP0 & 0xF0u) == 0xD0u);

	/* Runaway: the generator is shorted, once */
	s.starter = 0;
	jl_buck_command(&c, JL_BUCK_OFF);
	for (n = 0; n < 400; n++) bs_period(&s, &c);
	CHECK(short_calls == 0);
	s.v_gen = s.v_in = 107;
	for (n = 0; n < 40; n++) bs_period(&s, &c);
	CHECK(short_calls == 1 && c.fault == JL_BF_INPUT_HIGH);
	{
		volatile jl_rt_pwm *g = JL_RT_PWM(3u);
		CHECK(jl_rt1064_short_amps(0) < 0);
		g->FSTS = 0x0001;                /* the short looks like too much current to the comparators */
		jl_rt1064_short(0, true);
		CHECK((g->MASK & 0xFF0u) == 0x700u && g->DTSRCSEL == 0x888u && g->SWCOUT == 0 && (g->SM[0].CTRL2 & PWM_CTRL2_FORCE));
		CHECK((g->SM[0].DISMAP0 & 0xFFFu) == 0 && (g->SM[2].DISMAP0 & 0xFFFu) == 0);
		JL_RT_ETC->TRIG[0].RESULT[0] = 3000u;
		JL_RT_ETC->DONE0_1_IRQ = 1u << 4;
		jl_rt1064_irq();
		CHECK((g->MASK & 0xFF0u) == 0x700u);      /* the control does not touch it */
		NEAR(jl_rt1064_short_amps(0), 41.25, 0.1);       /* the other two are at 0 counts */
		jl_rt1064_short(0, false);
		CHECK((g->MASK & 0xFF0u) == 0x770u && g->DTSRCSEL == 0 && (g->SM[1].DISMAP0 & 0xFFFu) == 0xDDDu && g->FSTS == 0x00F1u);
	}
	jl_buck_clear(&c);
	bs_period(&s, &c);
	CHECK(short_calls >= 101);
	jl_buck_rt1064_use(0, 0);

	/* Trip pins */
	jl_rt1064_trip_pin(8, 3, 0);
	jl_rt1064_trip_pin(18, 4, 1);
	jl_rt1064_trip_pin(14, 4, 3);
	CHECK((JL_RT_XBAR1_SEL[28] & 0x7Fu) == 8 && (JL_RT_XBAR1_SEL[32] & 0x7Fu) == 18 && (JL_RT_XBAR1_SEL[19] & 0x7Fu) == 14);
}

int main(void)
{
	converter();
	printf("rt1064 converter: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
