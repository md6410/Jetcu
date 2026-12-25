/*
 * The RT1064 port without an RT1064: its registers are normal memory here. A small
 * model of the PWM, ADC and timer units reads what the port has written, moves
 * simulated motors with it and puts the measurements where the ADC would.
 * What it proves: the register values mean what the library intends. What it does
 * not: that the reference manual and this model are right. That needs the board.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "motor_sim.h"
#include "motor/port/rt1064/jl_motor_rt1064.h"
#include "motor/port/rt1064/jl_rt1064_regs.h"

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

#define IPG 150000000u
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

/* One control period of the units that belong to motor h */
static int sum_only;                 /* outputs fitted for six-step only */

/* The inputs of pump and separator of board V7 with the resistors for ESC */
static void fit_for_esc(jl_rt1064_motor *h)
{
	h->adc1[0].role = JL_ADC_VU; h->adc1[1].role = JL_ADC_VV; h->adc2[0].role = JL_ADC_VW;
	h->adc1[2] = (jl_adc_slot){ 0, JL_ADC_ISUM }; h->adc2[2].role = h->adc1[3].role = JL_ADC_NONE;
}

static void hardware(const jl_rt1064_motor *h, motor_sim *s, jl_motor_board *b)
{
	volatile jl_rt_pwm *p = JL_RT_PWM(h->pwm);
	volatile jl_rt_etc *e = JL_RT_ETC;
	volatile jl_rt_tmr_ch *t = &JL_RT_TMR(3u)->CH[h->commutation_timer];
	jl_motor_output o;
	jl_motor_sample in;
	int k, half = (int16_t)p->SM[0].VAL1 + 1;
	uint16_t mask = p->MASK;
	static uint16_t active[5];
	bool planned = (t->CTRL >> 13) != 0 && (p->SM[0].CTRL2 & 0x38u) == PWM_CTRL2_FORCE_EXT;

	memset(&o, 0, sizeof o);
	CHECK((p->MCTRL & 0xF0Fu) == 0xF0Fu);
	if (mask & PWM_MASK_NOW)
		active[h->pwm] = mask & 0xFF0u;
	for (k = 0; k < 3; k++) {
		int up = (int16_t)p->SM[k].VAL2, down = (int16_t)p->SM[k].VAL3;
		bool off = (active[h->pwm] & (PWM_MASK_A(1u << k))) != 0;
		CHECK(off == ((active[h->pwm] & (PWM_MASK_B(1u << k))) != 0));
		o.duty[k] = up == 0x7FFF ? 0.0f : (float)(down - up) / (float)(2 * half);
		CHECK(down < half && (up == 0x7FFF || up == -down));
		o.leg[k] = off ? JL_LEG_OFF : JL_LEG_PWM;
		o.next[k] = mask & PWM_MASK_A(1u << k) ? JL_LEG_OFF : JL_LEG_PWM;
	}
	o.commutate_in = planned ? (float)((double)t->COMP1 * (double)(1u << (t->CTRL >> 9 & 7u)) / IPG) : -1.0f;
	if (planned)
		CHECK((t->CTRL & 0x7u) == 4 && (t->CTRL & 0x60u) == 0x60u);
	o.sample_high = (int16_t)p->SM[3].VAL4 < half / 2;
	ms_period(s, &o, b, &in);
	if (planned && s->commutate_in < 0)
		active[h->pwm] = mask & 0xFF0u;

	for (k = 0; k < h->segments; k++) {
		int adc;
		for (adc = 0; adc < 2; adc++) {
			const jl_adc_slot *slot = adc ? &h->adc2[k] : &h->adc1[k];
			uint32_t v = 0, chain = e->TRIG[h->trigger + 4 * adc].CHAIN[k / 2] >> (16 * (k & 1));
			CHECK((chain & 15u) == slot->channel);
			CHECK((chain >> 4 & 0xFFu) == 1u << k);
			switch (slot->role) {
			case JL_ADC_IU: case JL_ADC_IV: case JL_ADC_IW:
				v = count((double)in.i[slot->role - JL_ADC_IU], (double)h->amps_per_count, (double)h->zero_count); break;
			case JL_ADC_VBUS: v = count(s->vbus, (double)h->volts_per_count_bus, 0); break;
			case JL_ADC_VU: case JL_ADC_VV: case JL_ADC_VW:
				v = count((double)in.v[slot->role - JL_ADC_VU], (double)h->volts_per_count_phase, 0); break;
			case JL_ADC_AUX: v = 1234; break;
			case JL_ADC_ISUM: {              /* only shunts below a low side that is on carry current */
				double sum = 0;
				int j;
				for (j = 0; j < 3; j++)
					if (o.leg[j] == JL_LEG_PWM && o.duty[j] <= 0.0f)
						sum += (double)in.i[j];
				v = count(sum / 3.0, (double)h->amps_per_count, (double)h->zero_count);
				break;
			}
			default: break;
			}
			{
				volatile uint32_t *r = &e->TRIG[h->trigger + 4 * adc].RESULT[k / 2];
				*r = k & 1 ? (*r & 0xFFFFu) | v << 16 : (*r & 0xFFF0000u) | v;
			}
		}
	}
}

static void spin(int motors, const bool *six, double seconds)
{
	static motor_sim s[4];
	static jl_motor m[4];
	static jl_rt1064_motor h[4];
	jl_motor_board b[4];
	jl_motor *mp[4];
	double t;
	int n;

	memset(aips, 0, sizeof aips);
	bus = 28;
	for (n = 0; n < motors; n++) {
		jl_motor_config c = config(six[n], 4, six[n] ? 18000 : 30000);
		h[n] = hw_entry((unsigned)n + 1, (unsigned)n, 40000);
		if (n == 1)
			h[n].amps_per_count = -h[n].amps_per_count;     /* amplifier the other way round */
		if (sum_only && six[n])
			fit_for_esc(&h[n]);
		b[n] = jl_rt1064_board(&h[n]);
		CHECK(b[n].only_sum_i == (sum_only && six[n]));
		NEAR(b[n].sense_i_max, 41.25, 0.05);
		CHECK(b[n].has_phase_v);
		jl_motor_init(&m[n], &c, &b[n]);
		CHECK(!m[n].config_error);
		ms_init(&s[n]);
		s[n].r = 0.035; s[n].ld = s[n].lq = 22e-6; s[n].flux = 0.00085; s[n].j = 6e-6; s[n].pp = 4;
		s[n].load0 = 0.004; s[n].load2 = 0.06 / (3665.0 * 3665.0); s[n].vbus = 28; s[n].sense_max = 41.25;
		s[n].theta = n; s[n].noise = 0.03;
		mp[n] = &m[n];
	}
	CHECK(jl_rt1064_check(h, motors, IPG) == 0);
	CHECK(jl_rt1064_start(h, mp, motors, IPG, 1));

	/* Every trigger reaches ADC_ETC over the crossbar, and motors are shifted */
	for (n = 0; n < motors; n++) {
		uint32_t out = 103u + (uint32_t)n, in = JL_RT_XBAR1_SEL[out / 2] >> (8 * (out & 1)) & 0x7Fu;
		volatile jl_rt_pwm *p = JL_RT_PWM(n + 1u);
		CHECK(in == 43u + 4u * (uint32_t)n);
		CHECK(JL_RT_ETC->TRIG[n].CTRL & 1u << 16);
		CHECK((JL_RT_ETC->TRIG[n].CTRL >> 8 & 7u) == 3);
		CHECK((JL_RT_ETC->TRIG[n + 4].CHAIN[1] >> 29 & 3u) == 1);
		CHECK((JL_RT_ETC->TRIG[n].CHAIN[1] >> 29 & 3u) == 0);
		CHECK(p->SM[0].VAL1 == 1874 && (int16_t)p->SM[0].INIT == -1875);
		CHECK(p->SM[1].DTCNT0 == 30 && p->SM[2].DTCNT1 == 30);
		CHECK((p->SM[0].DISMAP0 & 0xFFFu) == 0xDDDu);
		CHECK(p->SM[3].TCTRL == 0x1010u && p->SM[0].TCTRL == 0);
		CHECK((int16_t)p->SM[3].VAL4 == 1875 - 18);
		CHECK(p->OUTEN == 0x770u && (p->MASK & 0xFF0u) == 0x770u);
		CHECK((p->FCTRL & 0xFu) == 0 && p->FSTS == 0x00FFu);
		p->FSTS = 0x00F0u;           /* a one clears a flag, which memory does not know */
	}
	CHECK(JL_RT_ETC->CTRL == (1u << motors) - 1u);
	CHECK(*JL_RT_NVIC_ISER(118u) == 1u << 22);

	for (n = 0; n < motors; n++)
		jl_motor_speed(&m[n], (float)(8000 + 2000 * n));
	for (t = 0; t < seconds; t += 25e-6)
		for (n = 0; n < motors; n++) {
			hardware(&h[n], &s[n], &b[n]);
			JL_RT_ETC->DONE0_1_IRQ = 1u << (n + 4);
			jl_rt1064_irq();
		}
	for (n = 0; n < motors; n++) {
		CHECK(m[n].state == JL_MOTOR_RUN);
		NEAR(ms_rpm(&s[n]), 8000 + 2000 * n, six[n] ? 200 : 60);
		if (six[n])                      /* the current that the load needs: 1.5 kt with sine, about that in blocks */
			NEAR(m[n].iq, (s[n].load0 + s[n].load2 * s[n].w * s[n].w) / (s[n].flux * s[n].pp * 1.65), 1.0);
	}
	CHECK(jl_rt1064_aux(0) == 1234);

	/* Trip: off at once, and off until it is cleared with a good input */
	JL_RT_PWM(1u)->FSTS = 0x0101u;
	hardware(&h[0], &s[0], &b[0]);
	JL_RT_ETC->DONE0_1_IRQ = 1u << 4;
	jl_rt1064_irq();
	CHECK(m[0].fault == JL_MF_HARDWARE && (JL_RT_PWM(1u)->MASK & 0xFF0u) == 0x770u);
	CHECK(JL_RT_PWM(1u)->FSTS == 0x0101u);
	jl_motor_clear(&m[0]);
	jl_rt1064_irq();
	CHECK(JL_RT_PWM(1u)->FSTS == 0x0101u);       /* the input is still bad */
	CHECK(jl_rt1064_faults(0) == 1);
	JL_RT_PWM(1u)->FSTS = 0x0001u;
	jl_rt1064_irq();
	CHECK(JL_RT_PWM(1u)->FSTS == 0x00FDu);       /* flags of our inputs written, recovery kept */
	if (motors > 1)
		CHECK(m[1].state == JL_MOTOR_RUN);       /* the others do not care */

	/* All gates of one motor for a look with the oscilloscope: only while it is off, and once per command */
	jl_rt1064_gates(motors, true); jl_rt1064_gates(-1, true);
	CHECK(!jl_rt1064_gates_on(motors) && !jl_rt1064_gates_on(-1) && !jl_rt1064_gates_on(0));
	JL_RT_PWM(1u)->FSTS = 0;
	JL_RT_ETC->DONE0_1_IRQ = 1u << 4;
	CHECK(m[0].state == JL_MOTOR_OFF);
	jl_rt1064_gates(0, true);
	jl_rt1064_irq();
	for (n = 0; n < 3; n++)
		CHECK((int16_t)JL_RT_PWM(1u)->SM[n].VAL3 == (int16_t)-(int16_t)JL_RT_PWM(1u)->SM[n].VAL2 &&
			abs((int16_t)JL_RT_PWM(1u)->SM[n].VAL3 - ((int16_t)JL_RT_PWM(1u)->SM[n].VAL1 + 1) / 2) <= 1);
	CHECK((JL_RT_PWM(1u)->MASK & 0xFF0u) == 0 && jl_rt1064_gates_on(0));
	JL_RT_PWM(1u)->FSTS = 0x0001u;               /* a trip */
	jl_rt1064_irq();
	CHECK((JL_RT_PWM(1u)->MASK & 0xFF0u) == 0x770u && !jl_rt1064_gates_on(0));
	JL_RT_PWM(1u)->FSTS = 0;
	jl_rt1064_irq();
	CHECK((JL_RT_PWM(1u)->MASK & 0xFF0u) == 0x770u);
	jl_rt1064_gates(0, true);
	jl_motor_speed(&m[0], 5000);                 /* the motor comes first */
	jl_rt1064_irq();
	CHECK(!jl_rt1064_gates_on(0));
	jl_motor_stop(&m[0]);
	jl_rt1064_irq();

	/* the count stands still when the interrupts of one motor stay away */
	{
		uint32_t c0 = jl_rt1064_count(0), c1 = jl_rt1064_count(motors - 1);
		JL_RT_ETC->DONE0_1_IRQ = 1u << 4;
		jl_rt1064_irq();
		CHECK(jl_rt1064_count(0) == c0 + 1 && (motors == 1 || jl_rt1064_count(motors - 1) == c1));
		CHECK(jl_rt1064_count(motors) == 0 && jl_rt1064_count(-1) == 0);
	}
	jl_rt1064_all_off();                 /* after a crash */
	CHECK(*JL_RT_NVIC_ICER(118u) == 1u << 22);
	for (n = 0; n < motors; n++)
		CHECK(JL_RT_PWM(n + 1u)->OUTEN == 0);
}

/* ------------------------------------------------------------- one shunt */

/* Pump and separator of board V6.1: the pump measures with ADC2 only, the separator with ADC1, and
 * one phase voltage with ADC2 */
static const uint8_t slow_list[3] = { 14, 9, 0 };
static jl_rt1064_motor shunt_entry(int n)
{
	static const jl_adc_slot pump[5] = { { 3, JL_ADC_IDC }, { 12, JL_ADC_VV }, { 7, JL_ADC_VW }, { 11, JL_ADC_STAR }, { 8, JL_ADC_VBUS } },
		separator[5] = { { 10, JL_ADC_IDC }, { 13, JL_ADC_VV }, { 3, JL_ADC_STAR }, { 8, JL_ADC_VBUS }, { 14, JL_ADC_AUX } };
	jl_rt1064_motor h;

	memset(&h, 0, sizeof h);
	h.pwm = (uint8_t)(2 - n); h.trigger = (uint8_t)n; h.pwm_hz = 25000; h.divider = 1; h.no_trip = true;
	h.dead_ns = 700; h.driver_dead_ns = 200; h.sense_settle_ns = 1600; h.sample_lead_ns = 400;
	h.commutation_timer = (uint8_t)n; h.segments = 5; h.first_trigger = n ? 3 : 7;
	memcpy(n ? h.adc1 : h.adc2, n ? separator : pump, sizeof pump);
	if (n) {
		h.adc2[0] = (jl_adc_slot){ 1, JL_ADC_VU };
		h.aux_list = slow_list; h.aux_count = 3;
	}
	h.amps_per_count = 33.0f / 4096.0f; h.zero_count = 2048;
	h.volts_per_count_bus = 3.3f / 4096.0f * 106.8f / 6.8f; h.volts_per_count_phase = 3.3f / 4096.0f * 12.0f; h.star_share = 1.0f / 12.0f;
	return h;
}

/* When each converter is busy: absolute time in PWM counts */
static struct { double from, to; bool critical; } busy[2][16];
static int busy_n[2], clashes;
static void occupy(int adc, double from, double to, bool critical)
{
	int k;
	for (k = 0; k < 16; k++)
		if (busy[adc][k].to > from && busy[adc][k].from < to && (critical || busy[adc][k].critical))
			clashes++;
	k = busy_n[adc]++ & 15;
	busy[adc][k].from = from; busy[adc][k].to = to; busy[adc][k].critical = critical;
}

/* One period of a motor with one shunt. origin: absolute time of the middle of this period */
static int skip_load;                /* the program was too late: the unit goes on with the old values */
static void hardware_one(const jl_rt1064_motor *h, motor_sim *s, jl_motor_board *b, double origin)
{
	static uint16_t active[5];
	static struct { jl_motor_output o; int at[2]; } held[5];
	volatile jl_rt_pwm *p = JL_RT_PWM(h->pwm);
	volatile jl_rt_etc *e = JL_RT_ETC;
	volatile jl_rt_tmr_ch *t = &JL_RT_TMR(3u)->CH[h->commutation_timer];
	jl_motor_output o;
	jl_motor_sample in;
	int k, half = (int16_t)p->SM[0].VAL1 + 1, own = h->adc2[0].role == JL_ADC_IDC ? 1 : 0, at[2];
	uint16_t mask = p->MASK;
	bool planned = (t->CTRL >> 13) != 0 && (p->SM[0].CTRL2 & 0x38u) == PWM_CTRL2_FORCE_EXT;
	double conversion = 38.0 * 4.0, tap[3], star;
	const jl_adc_slot *slot = own ? h->adc2 : h->adc1;
	uint32_t trig = h->trigger + 4u * (uint32_t)own, other = h->trigger + 4u * (uint32_t)!own;

	memset(&o, 0, sizeof o);
	CHECK((p->MCTRL & 0xF0Fu) == 0xF0Fu);
	if (mask & PWM_MASK_NOW)
		active[h->pwm] = mask & 0xFF0u;
	at[0] = (int16_t)p->SM[2].VAL4;
	at[1] = (int16_t)p->SM[3].VAL4;
	for (k = 0; k < 3; k++) {
		int up = (int16_t)p->SM[k].VAL2, down = (int16_t)p->SM[k].VAL3;
		CHECK(down < half && down >= -half && (up == 0x7FFF || (up > -half && up < down)));
		o.duty[k] = up == 0x7FFF ? 0.0f : (float)(down - up) / (float)(2 * half);
		o.shift[k] = up == 0x7FFF ? 0.0f : 0.5f * (float)(down + up) / (float)(2 * half);
	}
	if (skip_load) {
		memcpy(o.duty, held[h->pwm].o.duty, sizeof o.duty);
		memcpy(o.shift, held[h->pwm].o.shift, sizeof o.shift);
		memcpy(at, held[h->pwm].at, sizeof at);
	}
	for (k = 0; k < 3; k++) {
		bool off = (active[h->pwm] & PWM_MASK_A(1u << k)) != 0;
		CHECK(off == ((active[h->pwm] & PWM_MASK_B(1u << k)) != 0));
		o.leg[k] = off ? JL_LEG_OFF : JL_LEG_PWM;
		o.next[k] = mask & PWM_MASK_A(1u << k) ? JL_LEG_OFF : JL_LEG_PWM;
	}
	held[h->pwm].o = o;
	memcpy(held[h->pwm].at, at, sizeof at);
	for (k = 0; k < 2; k++)
		o.sample[k] = (float)at[k] / (float)(2 * half);
	o.commutate_in = planned ? (float)((double)t->COMP1 * (double)(1u << (t->CTRL >> 9 & 7u)) / 132e6) : -1.0f;
	CHECK((p->SM[2].TCTRL & 0x1010u) == 0x1010u && (p->SM[3].TCTRL & 0x1010u) == 0x1010u);
	CHECK(e->CTRL >> trig & 1u && e->CTRL >> h->first_trigger & 1u);

	occupy(own, origin + at[0], origin + at[0] + conversion, true);
	occupy(own, origin + at[1], origin + at[1] + conversion * h->segments, true);
	if ((own ? h->adc1 : h->adc2)[0].role != JL_ADC_NONE && (e->CTRL >> other & 1u))
		occupy(!own, origin + at[1], origin + at[1] + conversion, true);

	o.sample_high = true;            /* the voltages come with the second sample */
	ms_period(s, &o, b, &in);
	if (planned && s->commutate_in < 0)
		active[h->pwm] = mask & 0xFF0u;

	/* 10 kohm from the phase, 1 kohm to ground, 10 kohm to the star point of all three */
	star = (double)(in.v[0] + in.v[1] + in.v[2]) / 33.0;
	for (k = 0; k < 3; k++)
		tap[k] = ((double)in.v[k] + star) / 12.0;
	for (k = 0; k < h->segments; k++) {
		uint32_t v = 0, link = e->TRIG[trig].CHAIN[k / 2] >> (16 * (k & 1));
		volatile uint32_t *r = &e->TRIG[trig].RESULT[k / 2];
		CHECK((link >> 4 & 0xFFu) == 1u << k && (link >> 12 & 1u) == 1u && (link >> 13 & 3u) == (k == h->segments - 1 ? 1u : 0u));
		CHECK(slot[k].role == JL_ADC_AUX || (link & 15u) == slot[k].channel);
		switch (slot[k].role) {
		case JL_ADC_IDC: v = count((double)in.dc[1], (double)h->amps_per_count, (double)h->zero_count); break;
		case JL_ADC_VBUS: v = count(s->vbus, (double)h->volts_per_count_bus, 0); break;
		case JL_ADC_VV: v = count(tap[1], 3.3 / 4096, 0); break;
		case JL_ADC_VW: v = count(tap[2], 3.3 / 4096, 0); break;
		case JL_ADC_STAR: v = count(star, 3.3 / 4096, 0); break;
		case JL_ADC_AUX: v = 100u * (link & 15u); break;
		default: CHECK(0); break;
		}
		*r = k & 1 ? (*r & 0xFFFFu) | v << 16 : (*r & 0xFFFF0000u) | v;
	}
	e->TRIG[h->first_trigger].RESULT[0] = count((double)in.dc[0], (double)h->amps_per_count, (double)h->zero_count);
	if (e->CTRL >> other & 1u)
		e->TRIG[other].RESULT[0] = count(tap[0], 3.3 / 4096, 0);
	p->SM[3].CNT = (uint16_t)(int16_t)(at[1] + conversion * h->segments);
}

static void one_shunt(bool six0, bool six1, bool late, double seconds)
{
	static motor_sim s[2];
	static jl_motor m[2];
	static jl_rt1064_motor h[2];
	static const jl_motor nothing;
	jl_motor_board b[2];
	jl_motor *mp[2] = { &m[0], &m[1] };
	bool six[2];
	const uint32_t ipg = 132000000u;
	int n, k, steps = (int)(seconds * 25000), missed = 0;

	six[0] = six0; six[1] = six1;
	memset(aips, 0, sizeof aips);
	memset(busy, 0, sizeof busy);
	clashes = 0;
	for (n = 0; n < 2; n++) {
		jl_motor_config c = config(six[n], 4, six[n] ? 12000 : 18000);
		c.i_max = 12; c.i_trip = 15; c.i_start = 6; c.duty_max = 0.9f; c.catch_spinning = 0;
		m[n] = nothing;
		h[n] = shunt_entry(n);
		b[n] = jl_rt1064_board(&h[n]);
		CHECK(b[n].one_shunt && b[n].has_phase_v && !b[n].only_sum_i);
		NEAR(b[n].window, 2.5e-6, 1e-9);
		NEAR(b[n].scan_time, n ? 2.4e-6 : 3.6e-6, 1e-9);
		NEAR(b[n].sense_i_max, 16.5, 0.05);
		jl_motor_init(&m[n], &c, &b[n]);
		if (m[n].config_error)
			printf("%s\n", m[n].config_error);
		CHECK(!m[n].config_error);
		ms_init(&s[n]);
		s[n].r = 0.035; s[n].ld = s[n].lq = 22e-6; s[n].flux = 0.00085; s[n].j = 6e-6; s[n].pp = 4;
		s[n].load0 = 0.002; s[n].load2 = 0.03 / (3665.0 * 3665.0); s[n].vbus = 24; s[n].sense_max = 16.5;
		s[n].theta = n; s[n].noise = 0.02;
	}
	CHECK(jl_rt1064_check(h, 2, ipg) == 0);
	CHECK(jl_rt1064_start(h, mp, 2, ipg, 1));
	/* half a period apart, samples of the pump at ADC2 with trigger 7 and 4, of the separator at ADC1 with 3, 1 and 5 */
	CHECK((int16_t)JL_RT_PWM(2u)->SM[0].DTCNT0 == 93 && JL_RT_PWM(2u)->SM[0].DISMAP0 == 0xF000u);
	CHECK(jl_rt1064_shift(h, 2, 1, ipg) == 2640);
	for (k = 0; k < 5; k++) {
		static const uint8_t to[5] = { 7, 4, 3, 1, 5 }, from[5] = { 46, 47, 42, 43, 43 };
		uint32_t out = 103u + to[k];
		CHECK((JL_RT_XBAR1_SEL[out / 2] >> (8 * (out & 1)) & 0x7Fu) == from[k]);
		CHECK((JL_RT_ETC->TRIG[to[k]].CTRL & 1u << 16) == 0);
	}
	CHECK(JL_RT_ETC->CTRL == 0xBAu);

	for (n = 0; n < 2; n++)
		jl_motor_speed(&m[n], (float)(7000 + 3000 * n));
	for (k = 0; k < steps; k++)
		for (n = 0; n < 2; n++) {
			skip_load = late && n == 0 && k % 37 == 5;
			hardware_one(&h[n], &s[n], &b[n], 5280.0 * k - (n ? 2640.0 : 0.0) + 5280.0 * n);
			if (late && n == 0 && k % 37 == 4) {     /* so long that the next period has begun */
				JL_RT_PWM(2u)->SM[3].CNT = (uint16_t)(int16_t)-2600;
				missed++;
			}
			JL_RT_ETC->DONE0_1_IRQ = n ? 1u << 1 : 1u << 4;
			jl_rt1064_irq();
			if (m[n].state == JL_MOTOR_RUN)
				CHECK(((JL_RT_ETC->CTRL >> 5 & 1u) != 0) == m[1].sixstep);
		}
	skip_load = 0;
	for (n = 0; n < 2; n++) {
		CHECK(m[n].state == JL_MOTOR_RUN && m[n].trips == 0);
		NEAR(ms_rpm(&s[n]), 7000 + 3000 * n, six[n] ? 250 : 80);
		CHECK((int)jl_rt1064_late(n) == (n ? 0 : missed));
	}
	CHECK(clashes == 0);
	CHECK(jl_rt1064_aux_of(1, 0) == 1400 && jl_rt1064_aux_of(1, 1) == 900 && jl_rt1064_aux_of(1, 2) == 0 && jl_rt1064_aux_of(1, 3) == 0);

	/* The voltages are there again as soon as the bridge is off, and the speed goes on from them */
	jl_motor_stop(&m[1]);
	for (k = 0; k < 2500; k++) {
		hardware_one(&h[1], &s[1], &b[1], 5280.0 * (steps + 10 + k));
		JL_RT_ETC->DONE0_1_IRQ = 1u << 1;
		jl_rt1064_irq();
	}
	CHECK(m[1].state == JL_MOTOR_OFF && (JL_RT_ETC->CTRL >> 5 & 1u) == 1u);
	CHECK(ms_rpm(&s[1]) > 1500);
	NEAR(m[1].rpm, ms_rpm(&s[1]), 0.03 * ms_rpm(&s[1]));
	jl_rt1064_all_off();
}

static void one_shunt_check(void)
{
	jl_rt1064_motor h[2];
#define WRONG(...) do { h[0] = shunt_entry(0); h[1] = shunt_entry(1); __VA_ARGS__; CHECK(jl_rt1064_check(h, 2, 132000000u) != 0); } while (0)
	h[0] = shunt_entry(0); h[1] = shunt_entry(1);
	CHECK(jl_rt1064_check(h, 2, 132000000u) == 0);
	WRONG(h[0].no_trip = false);
	WRONG(h[0].faults = 1);
	WRONG(h[0].first_trigger = 3);
	WRONG(h[0].first_trigger = 5);           /* taken by the separator */
	WRONG(h[1].first_trigger = 7);
	WRONG(h[1].adc2[0].role = JL_ADC_NONE);  /* one phase and the star point */
	WRONG(h[1].adc1[2].role = JL_ADC_AUX);
	WRONG(h[0].adc2[3].role = JL_ADC_IU);
	WRONG(h[0].adc1[0] = (jl_adc_slot){ 8, JL_ADC_VBUS });
	WRONG(h[0].adc2[0].role = JL_ADC_VU);
	WRONG(h[0].segments = 6);
	WRONG(h[0].divider = 2);
	WRONG(h[1].aux_count = 0);
	WRONG(h[1].aux_count = 9);
	WRONG(h[1].adc1[4].role = JL_ADC_VBUS);
#undef WRONG
}

int main(void)
{
	static const bool foc[4] = { false, false, false, false }, mixed[4] = { true, false, true, false };
	jl_rt1064_motor h[2];

	spin(1, foc, 1.2);
	spin(4, foc, 1.2);
	spin(4, mixed, 1.6);
	sum_only = 1;
	spin(4, mixed, 1.6);
	sum_only = 0;

	h[0] = hw_entry(1, 0, 40000); h[1] = hw_entry(2, 1, 20000);
	CHECK(jl_rt1064_check(h, 2, IPG) == 0);
	h[1].pwm = 1;
	CHECK(jl_rt1064_check(h, 2, IPG) != 0);
	h[1] = hw_entry(2, 0, 20000);
	CHECK(jl_rt1064_check(h, 2, IPG) != 0);
	h[1] = hw_entry(2, 1, 20000); h[1].faults = 0;
	CHECK(jl_rt1064_check(h, 2, IPG) != 0);
	h[1] = hw_entry(2, 1, 1000);
	CHECK(jl_rt1064_check(h, 2, IPG) != 0);
	h[1] = hw_entry(2, 1, 20000); h[1].adc1[1].role = JL_ADC_NONE;
	CHECK(jl_rt1064_check(h, 2, IPG) != 0);
	CHECK(jl_rt1064_check(h, 5, IPG) != 0);
	h[1] = hw_entry(2, 1, 20000); h[1].adc2[3].role = JL_ADC_ISUM;       /* sum and phases */
	CHECK(jl_rt1064_check(h, 2, IPG) != 0);
	h[1] = hw_entry(2, 1, 20000); fit_for_esc(&h[1]);
	CHECK(jl_rt1064_check(h, 2, IPG) == 0);
	h[1].adc1[1].role = JL_ADC_NONE;
	CHECK(jl_rt1064_check(h, 2, IPG) != 0);
	one_shunt_check();
	one_shunt(false, false, false, 1.4);
	one_shunt(false, true, false, 1.4);
	one_shunt(true, false, false, 1.4);
	one_shunt(true, true, false, 1.4);
	one_shunt(false, false, true, 1.4);
	(void)bus;
	printf("rt1064 port: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
