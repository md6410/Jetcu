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
	(void)bus;
	printf("rt1064 port: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
