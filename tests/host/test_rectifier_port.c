/*
 * The rectifier on the RT1064 port, without an RT1064: registers are normal memory. What is written
 * there is turned into gate signals for the generator bridge of gen_sim.h.
 */
#include <stdio.h>
#include <string.h>
#include "gen_sim.h"
#include "motor/port/rt1064/jl_rt1064_regs.h"
#include "power/port/rt1064/jl_rectifier_rt1064.h"

static int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)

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

#define T 50e-6
#define ISR 6e-6                     /* the control has written its values */
#define AMPS (-3.3f / 4096.0f / (20.0f * 0.001f))
#define VOLTS (3.3f / 4096.0f * 102.0f / 2.2f)

static gen_sim s;
static float shunt[3], volt[3];
static bool side[6], trip, cross;    /* cross: phases V and W exchanged */
static uint16_t val[3][4];
static double conduct;               /* time with a MOSFET on */
static int half;

static uint32_t counts(double v, double scale, double zero)
{
	return (uint32_t)fmin(fmax(floor(v / scale + zero + 0.5), 0), 4095);
}

/* One period: values loaded at its start, the interrupt a little later */
static void period(void)
{
	volatile jl_rt_pwm *p = JL_RT_PWM(3u);
	volatile jl_rt_etc *e = JL_RT_ETC;
	int k, n, x[3] = { 0, cross ? 2 : 1, cross ? 1 : 2 };
	const int steps = 250;
	uint16_t before;

	if ((p->MCTRL & 7u) == 7u) {
		for (k = 0; k < 3; k++) {
			val[k][0] = p->SM[k].VAL2; val[k][1] = p->SM[k].VAL3; val[k][2] = p->SM[k].VAL4; val[k][3] = p->SM[k].VAL5;
		}
		p->MCTRL &= (uint16_t)~15u;
	}
	for (n = 0; n < steps; n++) {
		double from = -half + 2.0 * half * n / steps, to = from + 2.0 * half / steps;
		bool gate[6];
		unsigned level = p->FCTRL >> 12, active = trip ? 1u & ~level : 0u;

		if (n == (int)(ISR / T * steps)) {
			e->TRIG[0].RESULT[0] = counts(shunt[x[0]], AMPS, 2048) | counts(shunt[x[1]], AMPS, 2048) << 16;
			e->TRIG[4].RESULT[0] = counts(shunt[x[2]], AMPS, 2048) | counts(s.v_bus, VOLTS, 0) << 16;
			e->TRIG[0].RESULT[1] = counts(volt[x[0]], VOLTS, 0) | counts(volt[x[2]], VOLTS, 0) << 16;
			e->TRIG[4].RESULT[1] = counts(volt[x[1]], VOLTS, 0);
			p->FSTS = before = (uint16_t)(active << 8 | (trip ? 1u : 0u));
			e->DONE0_1_IRQ = 1u << 4;
			jl_rt1064_irq();
			if (p->FSTS != before)
				CHECK(!active);
		}
		for (k = 0; k < 3; k++) {
			bool apart = (p->SM[k].CTRL2 & PWM_CTRL2_INDEP) != 0;
			int j;
			for (j = 0; j < 4; j++) {
				double at = (int16_t)val[k][j];
				if (at >= from && at < to)
					side[j < 2 ? x[k] + 3 : x[k]] = !(j & 1);
			}
			if (!apart)              /* complementary: B is the opposite of A */
				CHECK((p->MASK & (PWM_MASK_A(1u << k) | PWM_MASK_B(1u << k))) == (PWM_MASK_A(1u << k) | PWM_MASK_B(1u << k)) || p->DTSRCSEL);
			gate[x[k] + 3] = side[x[k] + 3] && apart && !(p->MASK & PWM_MASK_A(1u << k)) && !trip;
			gate[x[k]] = side[x[k]] && apart && !(p->MASK & PWM_MASK_B(1u << k)) && !trip;
			if (p->DTSRCSEL) {       /* short */
				gate[x[k]] = true;
				gate[x[k] + 3] = false;
			}
			CHECK(!(gate[x[k]] && gate[x[k] + 3]));
			conduct += (gate[x[k]] + gate[x[k] + 3]) * T / steps;
		}
		gs_tick(&s, T / steps, gate);
		if (n == steps - 1)
			for (k = 0; k < 3; k++) {
				shunt[k] = s.v[k] < 0.5 * s.v_bus ? (float)s.i[k] : 0.0f;
				volt[k] = (float)fmax(s.v[k], 0);
			}
	}
}

static void run(int n) { while (n--) period(); }
static double heat(void) { return (s.e_diode + s.e_fet) / s.t; }

static void bridge(bool swapped, float reverse)
{
	static jl_motor m;
	static jl_rectifier r;
	static jl_rt1064_motor hw;
	jl_motor *list[1] = { &m };
	jl_motor_config c;
	jl_motor_board b;
	jl_rectifier_config rc = { 0, 0, 0, 0, 6, 4, 2.5f };
	volatile jl_rt_pwm *p = JL_RT_PWM(3u);
	double diodes;

	memset(aips, 0, sizeof aips);
	memset(side, 0, sizeof side);
	memset(&hw, 0, sizeof hw);
	hw.pwm = 3; hw.pwm_hz = 20000; hw.divider = 1; hw.dead_ns = 100; hw.sense_settle_ns = 1500; hw.sample_lead_ns = 120;
	hw.faults = 1; hw.commutation_timer = 0; hw.segments = 4;
	hw.adc1[0] = (jl_adc_slot){ 13, JL_ADC_IU }; hw.adc2[0] = (jl_adc_slot){ 1, JL_ADC_IW };
	hw.adc1[1] = (jl_adc_slot){ 5, JL_ADC_IV }; hw.adc2[1] = (jl_adc_slot){ 8, JL_ADC_VBUS };
	hw.adc1[2] = (jl_adc_slot){ 10, JL_ADC_VU }; hw.adc2[2] = (jl_adc_slot){ 11, JL_ADC_VV };
	hw.adc1[3] = (jl_adc_slot){ 12, JL_ADC_VW }; hw.adc2[3] = (jl_adc_slot){ 9, JL_ADC_AUX };
	hw.amps_per_count = AMPS; hw.zero_count = 2048; hw.volts_per_count_bus = hw.volts_per_count_phase = VOLTS;
	memset(&c, 0, sizeof c);
	c.pole_pairs = 1; c.r = 0.05f; c.ld = c.lq = 30e-6f; c.flux = 0.004f; c.j = 2e-5f; c.i_max = 40; c.i_brake = 5; c.i_trip = 60;
	c.v_min = 9; c.v_max = 140; c.duty_max = 0.94f; c.rpm_max = 60000; c.align_s = 0.2f; c.i_start = 10; c.open_accel = 8000;
	c.open_rpm = 2500; c.open_max_s = 0.5f; c.accel = c.decel = 60000; c.speed_bw = 15; c.observer_gain = 1; c.reverse = reverse;
	b = jl_rt1064_board(&hw);
	jl_motor_init(&m, &c, &b);
	jl_rectifier_rt1064_times(&hw, &rc);
	CHECK(rc.dt == 50e-6f && rc.lead > 50e-6f && rc.lead < 51e-6f);
	jl_rectifier_init(&r, &rc);
	CHECK(!m.config_error && jl_rt1064_start(&hw, list, 1, 132000000u, 1));
	CHECK(jl_rectifier_rt1064_use(&r, &hw, &m, 0, 132000000u));
	half = 3300;
	trip = false;
	cross = swapped;

	gs_init(&s);
	s.f = 2030;
	s.volt_s *= 80.0 / 78 * 2000 / 2030;
	s.power = 1100;
	s.noise = 0.2;
	conduct = 0;
	run(2000);
	gs_clear(&s);
	run(1500);
	diodes = heat();
	CHECK(conduct == 0 && !jl_rectifier_rt1064_active());
	CHECK(fabs((double)m.rpm / (2030 * 60) - 1) < 0.02);

	jl_rectifier_enable(&r, true);
	run(2500);
	CHECK(jl_rectifier_rt1064_active() && r.state == JL_RECT_WORK);
	gs_clear(&s);
	conduct = 0;
	run(3000);
	printf("%.1f W with diodes, %.1f W now, MOSFETs on %.0f degrees\n", diodes, heat(), conduct / s.t * 60);
	CHECK(heat() < 0.4 * diodes);
	CHECK(s.worst_back < 0.5 && s.both == 0);
	CHECK(conduct / s.t > 1.5 && conduct / s.t < 2.8);
	CHECK(fabs((double)m.rpm / (2030 * 60) - 1) < 0.02);         /* the engine speed is still right */

	/* A trip: everything off, and later on again */
	trip = true;
	run(3);
	CHECK(!jl_rectifier_rt1064_active() && r.stops == 1 && !(p->SM[1].CTRL2 & PWM_CTRL2_INDEP));
	trip = false;
	run(3000);
	CHECK(jl_rectifier_rt1064_active() && r.stops == 1);

	/* The converter shorts the generator */
	conduct = 0;
	jl_rt1064_short(0, true);
	CHECK(!jl_rectifier_rt1064_active() && p->DTSRCSEL == 0x888u && p->MASK == (PWM_MASK_NOW | PWM_MASK_A(7u)));
	CHECK(!((p->SM[0].CTRL2 | p->SM[1].CTRL2 | p->SM[2].CTRL2) & PWM_CTRL2_INDEP));
	run(1500);
	CHECK(!jl_rectifier_rt1064_active() && fabs(conduct / (1500 * T) - 3) < 1e-6);
	jl_rt1064_short(0, false);
	s.v_bus = 72;
	run(3500);
	CHECK(jl_rectifier_rt1064_active() && r.stops == 1);

	/* The motor gets a command: it has its bridge back in the same step */
	jl_motor_speed(&m, 30000);
	run(1);
	CHECK(!jl_rectifier_rt1064_active() && !((p->SM[0].CTRL2 | p->SM[1].CTRL2 | p->SM[2].CTRL2) & PWM_CTRL2_INDEP));
	jl_motor_stop(&m);
	jl_motor_clear(&m);
	run(3000);
	CHECK(jl_rectifier_rt1064_active());
	jl_rectifier_enable(&r, false);
	run(1);
	CHECK(!jl_rectifier_rt1064_active() && (p->MASK & 0xFF0u) == (PWM_MASK_A(7u) | PWM_MASK_B(7u)));

	hw.divider = 2;
	CHECK(!jl_rectifier_rt1064_use(&r, &hw, &m, 0, 132000000u));
}

int main(void)
{
	bridge(false, 0);
	bridge(true, 0);
	bridge(false, 1);
	printf("rectifier port: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
