/* Tests of the motor library against a simulated motor and inverter. */
#include <stdio.h>
#include <string.h>
#include "motor_sim.h"

static int checks, failures;
static bool verbose, trace, one;      /* one: one shunt in place of three */

#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)
#define NEAR(a, b, tol) do { double a_ = (a), b_ = (b); checks++; if (!(fabs(a_ - b_) <= (tol))) { failures++; \
	printf("%s:%d: %s = %g, expected %g\n", __FILE__, __LINE__, #a, a_, b_); } } while (0)

typedef struct {
	jl_motor m;
	motor_sim s;
	jl_motor_board b;
	jl_motor_sample in;
	jl_motor_output out;
	double t;
} rig;

/* A pump motor: 28 V, 4 pole pairs, 35000 RPM */
static jl_motor_config pump_config(void)
{
	jl_motor_config c;
	memset(&c, 0, sizeof c);
	c.pole_pairs = 4;
	c.r = 0.035f; c.ld = 22e-6f; c.lq = 22e-6f; c.flux = 0.00085f; c.j = 6e-6f;
	c.i_max = 25; c.i_brake = 5; c.i_trip = 32; c.i_ground_trip = 4; c.ibus_max = 25;
	c.ifw_max = 0;
	c.v_min = 9; c.v_max = 40; c.duty_max = 0.94f; c.rpm_max = 40000;
	c.align_s = 0.2f; c.i_start = 10; c.open_accel = 8000; c.open_rpm = 2500; c.open_max_s = 0.5f;
	c.retries = 2;
	c.accel = 60000; c.decel = 60000; c.speed_bw = 15; c.observer_gain = 1;
	c.advance_deg = 5; c.start_duty = 0.10f;
	c.ident_i = 12; c.ident_rpm = 6000;
	return c;
}

static void rig_init(rig *r, const jl_motor_config *c)
{
	memset(r, 0, sizeof *r);
	ms_init(&r->s);
	r->s.r = c->r; r->s.ld = c->ld; r->s.lq = c->lq; r->s.flux = c->flux; r->s.j = c->j; r->s.pp = c->pole_pairs;
	r->s.load0 = 0.004; r->s.load2 = 0.06 / (3665.0 * 3665.0);   /* 0.06 Nm at 35000 RPM */
	r->s.vbus = 28;
	r->s.sense_max = 41.25; r->s.noise = 0.05;
	r->s.offset[0] = 0.4; r->s.offset[1] = -0.3; r->s.offset[2] = 0.2;
	r->s.theta = 2.0;
	r->b.dt = 25e-6f; r->b.pwm_dt = 25e-6f; r->b.dead_time = 0.3e-6f; r->b.min_low = 1.5e-6f;
	r->b.sense_i_max = 41.25f; r->b.has_phase_v = true;
	r->b.one_shunt = one; r->b.window = 2.2e-6f; r->b.sample_time = 0.4e-6f; r->b.scan_time = 1.5e-6f;
	jl_motor_init(&r->m, c, &r->b);
	r->in.vbus = 28;
	r->out.commutate_in = -1;
}

static void run(rig *r, double seconds)
{
	double end = r->t + seconds, show = r->t;
	while (r->t < end) {
		jl_motor_step(&r->m, &r->in, &r->out);
		ms_period(&r->s, &r->out, &r->b, &r->in);
		r->t += r->b.dt;
		if (trace && r->t >= show) {
			show += seconds / 20;
			printf("  t %.3f state %d fault %d rpm %7.0f est %7.0f id %6.2f iq %6.2f vd %6.2f vq %6.2f mod %.2f flux %.2f duty %.3f\n",
				r->t, r->m.state, r->m.fault, ms_rpm(&r->s), (double)r->m.rpm, (double)r->m.id, (double)r->m.iq,
				(double)r->m.vd, (double)r->m.vq, (double)r->m.modulation, (double)(r->m.flux_mag * r->m.lambda_i), (double)r->m.duty);
		}
	}
}

/* ------------------------------------------------------------------ math */

static void test_math(void)
{
	double worst_s = 0, worst_a = 0, worst_e = 0, worst_l = 0, a;
	float s, c;
	for (a = -20; a < 20; a += 0.0007) {
		jl_sincos((float)a, &s, &c);
		worst_s = fmax(worst_s, fmax(fabs((double)s - sin((double)(float)a)), fabs((double)c - cos((double)(float)a))));
		worst_a = fmax(worst_a, fabs(remainder((double)jl_atan2(s, c) - a, 6.283185307179586)));
	}
	for (a = -30; a < 30; a += 0.01) {
		worst_e = fmax(worst_e, fabs((double)jl_exp((float)a) / exp((double)(float)a) - 1));
		worst_l = fmax(worst_l, fabs((double)jl_ln((float)exp(a)) - a));
	}
	if (verbose)
		printf("sincos %g atan %g exp %g ln %g\n", worst_s, worst_a, worst_e, worst_l);
	CHECK(worst_s < 1e-5);
	CHECK(worst_a < 3e-4);
	CHECK(worst_e < 2e-5);
	CHECK(worst_l < 2e-5);
	NEAR(jl_atan2(0, 0), 0, 0);
	NEAR(jl_atan2(0, -1), 3.14159, 1e-3);
	NEAR(jl_sqrt(-1), 0, 0);
	NEAR(jl_pow(2, 0.5f), 1.414214, 1e-4);
	CHECK(!jl_finite((float)NAN) && !jl_finite((float)INFINITY) && jl_finite(1e30f));
	{
		const float x[3] = { 0, 1, 3 }, y[3] = { 5, 7, 1 };
		NEAR(jl_table(x, y, 3, -1), 5, 0);
		NEAR(jl_table(x, y, 3, 2), 4, 1e-6);
		NEAR(jl_table(x, y, 3, 9), 1, 0);
		NEAR(jl_table(x, y, 3, (float)NAN), 5, 0);
	}
}

/* ------------------------------------------------------------------- FOC */

static void test_foc_runs(void)
{
	static rig r;
	jl_motor_config c = pump_config();
	double angle, rate, eta;
	rig_init(&r, &c);
	CHECK(r.m.config_error == 0);
	jl_motor_speed(&r.m, 5000);
	run(&r, 1.5);
	CHECK(r.m.state == JL_MOTOR_RUN);
	NEAR(ms_rpm(&r.s), 5000, 50);
	jl_motor_speed(&r.m, 30000);
	run(&r, 1.5);
	NEAR(ms_rpm(&r.s), 30000, 150);
	NEAR(r.m.rpm, ms_rpm(&r.s), 100);
	NEAR(r.m.id, 0, 0.7);
	/* The simulation is one period ahead of the last estimate, with one shunt two */
	angle = remainder((double)(r.m.theta + r.m.omega * r.b.dt * (one ? 2.0f : 1.0f)) - r.s.theta, 6.283185307) * 57.3;
	if (verbose)
		printf("angle error %.1f degrees\n", angle);
	NEAR(angle, 0, 3);
	r.s.e_in = r.s.e_out = 0;
	r.s.switches = 0;
	run(&r, 0.2);
	eta = r.s.e_out / r.s.e_in;
	rate = (double)r.s.switches / 0.2 / 3 / 80000;
	if (verbose)
		printf("efficiency %.3f (reported %.3f), switching %.2f of continuous\n", eta, (double)r.m.efficiency, rate);
	CHECK(eta > 0.93);
	CHECK(rate < (one ? 0.72 : 0.70));              /* one leg rests at this modulation */
	NEAR(r.m.efficiency, eta, 0.04);
	NEAR(r.m.power, r.s.e_in / 0.2, 0.06 * r.s.e_in / 0.2);
	/* Sudden load */
	r.s.load0 += 0.03;
	run(&r, 0.3);
	NEAR(ms_rpm(&r.s), 30000, 300);
	jl_motor_speed(&r.m, 8000);
	run(&r, 1.0);
	NEAR(ms_rpm(&r.s), 8000, 100);
	jl_motor_stop(&r.m);
	run(&r, 0.01);
	CHECK(r.m.state == JL_MOTOR_OFF && r.out.leg[0] == JL_LEG_OFF);
}

static void test_foc_any_angle(void)
{
	static rig r;
	int k;
	for (k = 0; k < 24; k++) {
		jl_motor_config c = pump_config();
		c.reverse = (float)(k & 1);
		rig_init(&r, &c);
		r.s.theta = k * 0.2618;
		r.s.load0 = (k % 3) * 0.008;
		if (k & 1) {                 /* a reversed motor turns the phase order around */
			r.s.offset[1] = 0.1;
		}
		jl_motor_speed(&r.m, 6000);
		if (k & 1) {
			/* Swap two phases of the rig by hand */
			double end = r.t + 1.5;
			while (r.t < end) {
				jl_motor_output o;
				jl_motor_sample in = r.in;
				in.i[1] = r.in.i[2]; in.i[2] = r.in.i[1];
				jl_motor_step(&r.m, &in, &o);
				r.out = o;
				r.out.duty[1] = o.duty[2]; r.out.duty[2] = o.duty[1];
				r.out.shift[1] = o.shift[2]; r.out.shift[2] = o.shift[1];
				r.out.leg[1] = o.leg[2]; r.out.leg[2] = o.leg[1];
				ms_period(&r.s, &r.out, &r.b, &r.in);
				r.t += r.b.dt;
			}
		} else {
			run(&r, 1.5);
		}
		CHECK(r.m.state == JL_MOTOR_RUN);
		NEAR(ms_rpm(&r.s), 6000, 80);
	}
}

/* 60 V starter with saliency, 20 kHz, heavy rotor */
static jl_motor_config starter_config(void)
{
	jl_motor_config c = pump_config();
	c.pole_pairs = 2;
	c.r = 0.05f; c.ld = 60e-6f; c.lq = 90e-6f; c.flux = 0.0060f; c.j = 2e-4f;
	c.i_max = 40; c.i_brake = 0; c.i_trip = 60; c.ibus_max = 40; c.rpm_max = 20000;
	c.i_start = 20; c.open_accel = 1500; c.open_rpm = 700; c.align_s = 0.3f; c.open_max_s = 1;
	c.accel = 8000; c.decel = 8000; c.speed_bw = 5; c.mtpa = 1; c.ifw_max = 20;
	c.ident_i = 25; c.ident_rpm = 3000;
	return c;
}

static void starter_rig(rig *r, const jl_motor_config *c)
{
	rig_init(r, c);
	r->s.load0 = 0.03; r->s.load2 = 0.25 / (1000.0 * 1000.0);
	r->s.sense_max = 82.5; r->s.noise = 0.1;
	r->b.dt = r->b.pwm_dt = 50e-6f; r->b.window = 3e-6f; r->b.sense_i_max = 82.5f; r->b.dead_time = 0.4e-6f;
	jl_motor_init(&r->m, c, &r->b);
}

static void test_foc_salient(void)
{
	static rig r;
	jl_motor_config c = starter_config();
	double without, with_mtpa;
	starter_rig(&r, &c);
	r.s.load2 *= 3;
	jl_motor_speed(&r.m, 8000);
	run(&r, 3.0);
	CHECK(r.m.state == JL_MOTOR_RUN);
	NEAR(ms_rpm(&r.s), 8000, 80);
	CHECK(r.m.id < -0.3f);           /* reluctance torque in use */
	with_mtpa = (double)(r.m.id * r.m.id + r.m.iq * r.m.iq);
	jl_motor_stop(&r.m);
	run(&r, 0.001);
	c.mtpa = 0;
	CHECK(jl_motor_configure(&r.m, &c));
	r.s.w = 0;
	jl_motor_speed(&r.m, 8000);
	run(&r, 3.0);
	without = (double)(r.m.id * r.m.id + r.m.iq * r.m.iq);
	if (verbose)
		printf("i^2 with mtpa %.1f, without %.1f\n", with_mtpa, without);
	CHECK(with_mtpa < without);
}

static void test_field_weakening(void)
{
	static rig r;
	jl_motor_config c = starter_config();
	double top;
	c.accel = 30000;
	starter_rig(&r, &c);
	c.ifw_max = 0;
	r.s.load2 = 0.02 / (1000.0 * 1000.0);
	CHECK(jl_motor_configure(&r.m, &c));
	jl_motor_speed(&r.m, 20000);
	run(&r, 3.0);
	top = ms_rpm(&r.s);
	jl_motor_stop(&r.m);
	run(&r, 0.001);
	c.ifw_max = 25;
	CHECK(jl_motor_configure(&r.m, &c));
	r.s.w = 0;
	jl_motor_speed(&r.m, 20000);
	run(&r, 3.0);
	if (verbose)
		printf("top speed %.0f, with field weakening %.0f\n", top, ms_rpm(&r.s));
	CHECK(r.m.state == JL_MOTOR_RUN);
	CHECK(ms_rpm(&r.s) > 1.05 * top);
}

static void test_catch(void)
{
	static rig r;
	jl_motor_config c = starter_config();
	c.catch_spinning = 1;
	starter_rig(&r, &c);
	r.s.w = 6000 / 9.5493;
	jl_motor_speed(&r.m, 6000);
	run(&r, 0.12);
	CHECK(r.m.state == JL_MOTOR_RUN);
	CHECK(ms_rpm(&r.s) > 5000);      /* not braked down to zero first */
	run(&r, 1.0);
	NEAR(ms_rpm(&r.s), 6000, 80);
	/* And a standing one starts as usual */
	starter_rig(&r, &c);
	jl_motor_speed(&r.m, 6000);
	run(&r, 3.0);
	NEAR(ms_rpm(&r.s), 6000, 80);
}

static void test_limits(void)
{
	static rig r;
	jl_motor_config c = pump_config();
	double worst = 0, end;
	rig_init(&r, &c);
	c.i_max = 12; c.ibus_max = 0;
	c.i_start = 8;
	CHECK(jl_motor_configure(&r.m, &c));
	c.open_accel = 1500;
	CHECK(jl_motor_configure(&r.m, &c));
	r.s.j = 6e-5;                     /* ten times the inertia: long at the limit */
	jl_motor_speed(&r.m, 35000);
	run(&r, 2.5);
	end = r.t + 0.5;
	while (r.t < end) {
		double id, iq;
		run(&r, 25e-6);
		id = r.s.i[0] * cos(r.s.theta) + (r.s.i[1] - r.s.i[2]) / 1.7320508 * sin(r.s.theta);
		iq = (r.s.i[1] - r.s.i[2]) / 1.7320508 * cos(r.s.theta) - r.s.i[0] * sin(r.s.theta);
		worst = fmax(worst, sqrt(id * id + iq * iq));
	}
	if (verbose)
		printf("current limit 12 A, worst %.1f A\n", worst);
	CHECK(worst < 14.0 && worst > 10.0);

	/* Supply current */
	c = pump_config();
	c.ibus_max = 6;
	rig_init(&r, &c);
	r.s.load2 *= 4;
	jl_motor_speed(&r.m, 35000);
	run(&r, 1.5);
	r.s.e_in = 0;
	run(&r, 0.1);
	NEAR(r.s.e_in / 0.1 / 28, 6, 0.6);

	/* Heating: the current comes down to the continuous one */
	c.ibus_max = 0; c.i_cont = 8; c.i_cont_s = 6; c.i_max = 20;
	rig_init(&r, &c);
	r.s.load2 *= 6;
	jl_motor_speed(&r.m, 35000);
	run(&r, 1.0);
	CHECK(r.m.iq > 15);
	run(&r, 7.0);
	CHECK(r.m.iq < 8.6f);

	/* No braking into a supply that is already high */
	c = pump_config();
	c.v_brake = 29;
	rig_init(&r, &c);
	jl_motor_speed(&r.m, 30000);
	run(&r, 1.5);
	r.s.vbus = 30;
	jl_motor_speed(&r.m, 5000);
	r.s.load2 = 0;
	run(&r, 0.05);
	CHECK(r.m.iq > -0.8f);
}

static void test_faults(void)
{
	static rig r;
	jl_motor_config c = pump_config();
	int k;

	for (k = 0; k < 3; k++) {         /* an open phase never starts */
		rig_init(&r, &c);
		r.s.open_phase[k] = true;
		jl_motor_speed(&r.m, 6000);
		run(&r, 6);
		CHECK(r.m.state == JL_MOTOR_FAULT);
		CHECK(r.m.fault == JL_MF_PHASE || r.m.fault == JL_MF_START || r.m.fault == JL_MF_STALL ||
			r.m.fault == JL_MF_OVERCURRENT);
	}
	rig_init(&r, &c);                 /* blocked rotor */
	r.s.locked = true;
	jl_motor_speed(&r.m, 6000);
	run(&r, 6);
	CHECK(r.m.state == JL_MOTOR_FAULT && (r.m.fault == JL_MF_START || r.m.fault == JL_MF_STALL));
	CHECK(r.m.trips == 3);

	rig_init(&r, &c);                 /* blocked while running */
	jl_motor_speed(&r.m, 6000);
	run(&r, 1.2);
	CHECK(r.m.state == JL_MOTOR_RUN);
	r.s.locked = true;
	run(&r, 6);
	CHECK(r.m.state == JL_MOTOR_FAULT);
	r.s.locked = false;
	jl_motor_speed(&r.m, 6000);       /* stays off until the fault is cleared */
	run(&r, 0.5);
	CHECK(r.m.state == JL_MOTOR_FAULT);
	jl_motor_clear(&r.m);
	jl_motor_speed(&r.m, 6000);
	run(&r, 1.5);
	NEAR(ms_rpm(&r.s), 6000, 80);

	if (!one) {                       /* one shunt cannot tell */
		r.s.ground_leak = true;
		run(&r, 0.02);
		CHECK(r.m.fault == JL_MF_GROUND);
	}

	rig_init(&r, &c);
	jl_motor_speed(&r.m, 6000);
	run(&r, 1.2);
	r.in.hw_trip = true;
	jl_motor_step(&r.m, &r.in, &r.out);
	CHECK(r.m.fault == JL_MF_HARDWARE && r.out.leg[0] == JL_LEG_OFF && r.out.duty[1] == 0);

	rig_init(&r, &c);
	jl_motor_speed(&r.m, 6000);
	run(&r, 1.2);
	r.s.vbus = 45;
	run(&r, 0.002);
	CHECK(r.m.fault == JL_MF_OVERVOLTAGE);
	rig_init(&r, &c);
	jl_motor_speed(&r.m, 6000);
	run(&r, 1.2);
	r.s.vbus = 7;
	run(&r, 0.01);
	CHECK(r.m.fault == JL_MF_UNDERVOLTAGE);
	rig_init(&r, &c);
	jl_motor_speed(&r.m, 6000);
	run(&r, 1.2);
	r.in.i[1] = r.in.dc[1] = (float)NAN;
	jl_motor_step(&r.m, &r.in, &r.out);
	CHECK(r.m.fault == JL_MF_SIGNAL && r.out.leg[0] == JL_LEG_OFF);
	rig_init(&r, &c);
	r.s.offset[one ? 0 : 2] = 9;
	jl_motor_speed(&r.m, 6000);
	run(&r, 0.05);
	CHECK(r.m.fault == JL_MF_OFFSET);
}

static void test_ident(void)
{
	static rig r;
	int k;
	for (k = 0; k < 3; k++) {
		jl_motor_config c = k < 2 ? pump_config() : starter_config(), t;
		if (k == 1) {                 /* small, slow and high-ohmic */
			c.r = 0.4f; c.ld = 150e-6f; c.lq = 150e-6f; c.flux = 0.0018f; c.j = 1.5e-6f;
			c.ident_i = 5; c.i_max = 8; c.i_start = 4; c.i_trip = 14; c.rpm_max = 25000;
		}
		t = c;
		if (k < 2)
			rig_init(&r, &c);
		else
			starter_rig(&r, &c);
		if (k == 1)
			r.s.load2 *= 0.05;
		c.r = c.ld = c.lq = c.flux = c.j = 0;
		CHECK(jl_motor_configure(&r.m, &c));
		jl_motor_speed(&r.m, 5000);   /* refused without data */
		CHECK(r.m.state == JL_MOTOR_FAULT && r.m.config_error);
		jl_motor_clear(&r.m);
		CHECK(jl_motor_identify(&r.m));
		run(&r, 12);
		CHECK(r.m.ident == JL_ID_DONE);
		if (verbose)
			printf("ident: r %.4f/%.4f ld %.1f/%.1f lq %.1f/%.1f flux %.5f/%.5f j %.2g/%.2g\n",
				(double)r.m.cfg.r, (double)t.r, (double)r.m.cfg.ld * 1e6, (double)t.ld * 1e6, (double)r.m.cfg.lq * 1e6,
				(double)t.lq * 1e6, (double)r.m.cfg.flux, (double)t.flux, (double)r.m.cfg.j, (double)t.j);
		NEAR(r.m.cfg.r / t.r, 1, 0.08);
		NEAR(r.m.cfg.ld / t.ld, 1, 0.10);
		NEAR(r.m.cfg.lq / t.lq, 1, 0.10);
		NEAR(r.m.cfg.flux / t.flux, 1, 0.05);
		NEAR(r.m.cfg.j / t.j, 1, 0.25);
		r.s.w = 0;
		jl_motor_speed(&r.m, k == 2 ? 8000 : 15000);   /* and it runs with what it found */
		run(&r, 3);
		NEAR(ms_rpm(&r.s), k == 2 ? 8000 : 15000, 150);
	}
}

static void test_wrong_data(void)
{
	/* A hot winding, a wrong inductance and weak magnets must not stop it */
	static rig r;
	int k;
	for (k = 0; k < 8; k++) {
		jl_motor_config c = pump_config();
		rig_init(&r, &c);
		r.s.r *= k & 1 ? 1.4 : 0.8;
		r.s.ld *= k & 2 ? 1.25 : 0.8;
		r.s.lq = r.s.ld;
		r.s.flux *= k & 4 ? 1.1 : 0.9;
		jl_motor_speed(&r.m, 25000);
		run(&r, 2.0);
		CHECK(r.m.state == JL_MOTOR_RUN);
		NEAR(ms_rpm(&r.s), 25000, 200);
	}
}

/* -------------------------------------------------------------- six-step */

static void test_sixstep(void)
{
	static rig r;
	int k;
	for (k = 0; k < 24; k++) {        /* the start, from everywhere and with other loads */
		jl_motor_config c = pump_config();
		c.mode = JL_MODE_SIXSTEP; c.rpm_max = 20000;
		rig_init(&r, &c);
		r.s.theta = k * 0.2618;
		r.s.load0 = (k % 4) * 0.004;
		r.s.j *= k & 1 ? 3 : 1;
		if (k % 3 == 0)
			r.m.cfg.r = r.m.cfg.ld = r.m.cfg.flux = r.m.cfg.j = 0;     /* also without motor data */
		jl_motor_derive(&r.m);
		jl_motor_speed(&r.m, 6000);
		run(&r, 1.5);
		CHECK(r.m.state == JL_MOTOR_RUN && r.m.tries == 0);
		NEAR(ms_rpm(&r.s), 6000, 120);
	}
	for (k = 0; k < 6; k++) {
		jl_motor_config c = pump_config();
		c.mode = JL_MODE_SIXSTEP; c.rpm_max = 20000;
		rig_init(&r, &c);
		r.s.theta = k * 1.05;
		CHECK(r.m.config_error == 0);
		jl_motor_speed(&r.m, 6000);
		run(&r, 2.0);
		CHECK(r.m.state == JL_MOTOR_RUN);
		NEAR(ms_rpm(&r.s), 6000, 60);
		jl_motor_speed(&r.m, 18000);
		run(&r, 2.0);
		NEAR(ms_rpm(&r.s), 18000, 180);
		NEAR(r.m.rpm, ms_rpm(&r.s), 200);
	}
	r.s.e_in = r.s.e_out = 0;
	run(&r, 0.2);
	if (verbose)
		printf("six-step efficiency %.3f\n", r.s.e_out / r.s.e_in);
	jl_motor_duty(&r.m, 0.45f);     /* 0.5 would be at the highest speed */
	run(&r, 1.0);
	CHECK(r.m.state == JL_MOTOR_RUN);
	NEAR(r.m.duty, 0.45, 0.01);
	r.s.locked = true;
	run(&r, 5);
	CHECK(r.m.state == JL_MOTOR_FAULT || r.m.state == JL_MOTOR_WAIT);
	{
		jl_motor_config c = pump_config();
		c.mode = JL_MODE_SIXSTEP; c.rpm_max = 20000;
		rig_init(&r, &c);
		r.b.has_phase_v = false;      /* the board cannot do this */
		jl_motor_init(&r.m, &c, &r.b);
		CHECK(r.m.fault == JL_MF_CONFIG);
		jl_motor_speed(&r.m, 5000);
		CHECK(r.m.state == JL_MOTOR_FAULT);
		rig_init(&r, &c);
		r.b.only_sum_i = true; r.b.one_shunt = false;
		jl_motor_init(&r.m, &c, &r.b); CHECK(!r.m.config_error);
		CHECK(!jl_motor_identify(&r.m));
		c.mode = JL_MODE_FOC; CHECK(jl_motor_config_error(&c, &r.b) != 0);
		c.mode = JL_MODE_AUTO; CHECK(jl_motor_config_error(&c, &r.b) != 0);
	}
	/* The board has the resistors for FOC, the settings say six-step: the inputs for the voltages
	 * show the middle of the range. And the other way round: 0 V where the currents are expected. */
	{
		jl_motor_config c = pump_config();
		jl_motor_sample in = { .v = { 26.5f, 26.4f, 26.6f }, .vbus = 28 };
		jl_motor_output o;
		c.mode = JL_MODE_SIXSTEP; c.rpm_max = 20000; c.retries = 0;
		rig_init(&r, &c);
		jl_motor_speed(&r.m, 5000);
		for (k = 0; k < 4000; k++) jl_motor_step(&r.m, &in, &o);
		CHECK(r.m.state == JL_MOTOR_FAULT && r.m.fault == JL_MF_OFFSET);
		in.v[1] = 3;                  /* a turning motor does not look like that */
		rig_init(&r, &c);
		jl_motor_speed(&r.m, 5000);
		for (k = 0; k < 1000; k++) jl_motor_step(&r.m, &in, &o);
		CHECK(r.m.fault == JL_MF_NONE);
		c.mode = JL_MODE_FOC;
		in.i[0] = in.i[1] = in.i[2] = in.dc[0] = in.dc[1] = -41.25f; in.v[0] = in.v[1] = in.v[2] = 0;
		c.i_trip = 41;
		rig_init(&r, &c);
		jl_motor_speed(&r.m, 5000);
		for (k = 0; k < 4000; k++) jl_motor_step(&r.m, &in, &o);
		CHECK(r.m.state == JL_MOTOR_FAULT && r.m.fault == JL_MF_OFFSET);
	}
}

/* FOC first, six-step when FOC fails */
static void test_auto(void)
{
	static rig r;
	int k;
	for (k = 0; k < 6; k++) {
		jl_motor_config c = pump_config();
		c.mode = JL_MODE_AUTO;
		CHECK(!jl_motor_config_error(&c, &(jl_motor_board){ 25e-6f, 25e-6f, 0.3e-6f, 1.5e-6f, 41.25f, true, false, false, 0, 0, 0 }));
		rig_init(&r, &c);
		r.s.theta = k;
		jl_motor_speed(&r.m, 6000); run(&r, 1.5);
		CHECK(r.m.state == JL_MOTOR_RUN && !r.m.sixstep && r.m.fallbacks == 0);
		NEAR(ms_rpm(&r.s), 6000, 60);
		/* the observer gets lost: wrong magnet flux */
		r.m.cfg.flux *= 3; jl_motor_derive(&r.m);
		run(&r, 2.5);
		CHECK(r.m.state == JL_MOTOR_RUN && r.m.sixstep && r.m.fallbacks == 1);
		NEAR(ms_rpm(&r.s), 6000, 200);
		/* six-step cannot follow the highest speeds and does not try */
		jl_motor_speed(&r.m, 30000); run(&r, 2);
		CHECK(r.m.state == JL_MOTOR_RUN && ms_rpm(&r.s) < 20600);
		/* the next start tries FOC again */
		jl_motor_stop(&r.m); r.m.cfg.flux /= 3; jl_motor_derive(&r.m); run(&r, 1);
		jl_motor_speed(&r.m, 6000); run(&r, 2);
		CHECK(r.m.state == JL_MOTOR_RUN && !r.m.sixstep && r.m.fallbacks == 1);
	}
	{   /* without motor data at once in six-step; a locked rotor ends in a fault */
		jl_motor_config c = pump_config();
		c.mode = JL_MODE_AUTO;
		rig_init(&r, &c);
		r.m.cfg.r = r.m.cfg.ld = r.m.cfg.lq = r.m.cfg.flux = r.m.cfg.j = 0; jl_motor_derive(&r.m);
		jl_motor_speed(&r.m, 6000); run(&r, 1.5);
		CHECK(r.m.state == JL_MOTOR_RUN && r.m.sixstep && r.m.fallbacks == 0);
		c = pump_config(); c.mode = JL_MODE_AUTO;
		rig_init(&r, &c);
		r.s.locked = true;
		jl_motor_speed(&r.m, 6000); run(&r, 15);
		CHECK(r.m.state == JL_MOTOR_FAULT && r.m.fallbacks == 1);
		c.mode = 3;
		CHECK(jl_motor_config_error(&c, &r.b) != 0);
		c.mode = JL_MODE_AUTO; r.b.has_phase_v = false;
		CHECK(jl_motor_config_error(&c, &r.b) != 0);
	}
}

/* What the calculation makes of the two samples, against the mean current in the simulated motor */
static void current_error(double rpm, double hz, double window, double wrong_l, int late, double limit)
{
	static rig r;
	jl_motor_config c = pump_config();
	double sum = 0, pa = 0, pb = 0, size = 0;
	int n, steps = 4000;
	unsigned seed = 1;

	c.rpm_max = 34000; c.duty_max = 0.9f;
	rig_init(&r, &c);
	r.b.dt = r.b.pwm_dt = (float)(1 / hz);
	r.b.one_shunt = true; r.b.window = (float)window;
	r.b.dead_time = (float)(window * 0.5); /* 0.25 of the window at each edge */
	jl_motor_init(&r.m, &c, &r.b);
	r.s.ld *= wrong_l; r.s.lq *= wrong_l;
	CHECK(!r.m.config_error);
	jl_motor_speed(&r.m, (float)rpm);
	run(&r, 1.5);
	r.s.bad_samples = 0;
	for (n = 0; n < steps; n++) {
		double a, b, th;
		r.in.late = late && ((seed = seed * 1103515245u + 12345u) >> 16) % (unsigned)late == 0;
		if (r.in.late)
			r.in.dc[0] = r.in.dc[1] = 9;
		jl_motor_step(&r.m, &r.in, &r.out);
		ms_period(&r.s, &r.out, &r.b, &r.in);
		if (n)
			sum += (r.m.os_ia - pa) * (r.m.os_ia - pa) + (r.m.os_ib - pb) * (r.m.os_ib - pb);
		/* the mean belongs to the middle of the period, the result to its beginning */
		th = -r.s.w * r.s.pp * 0.5 / hz;
		a = r.s.mean[0];
		b = (r.s.mean[1] - r.s.mean[2]) / 1.7320508;
		pa = a * cos(th) - b * sin(th);
		pb = a * sin(th) + b * cos(th);
		size += a * a + b * b;
	}
	if (verbose)
		printf("%5.0f rpm %2.0f kHz: %.2f A, error %.3f A\n", ms_rpm(&r.s), hz / 1000, sqrt(size / steps), sqrt(sum / steps));
	CHECK(r.m.state == JL_MOTOR_RUN && r.m.trips == 0 && r.s.bad_samples == 0);
	NEAR(ms_rpm(&r.s), rpm, 80 + 0.01 * rpm);
	CHECK(sqrt(sum / steps) < limit);
}

static void test_oneshunt(void)
{
	jl_motor_config c = pump_config();
	jl_motor_board b = { .dt = 25e-6f, .pwm_dt = 25e-6f, .dead_time = 1e-6f, .sense_i_max = 41, .one_shunt = true, .window = 2.5e-6f, .sample_time = 0.4e-6f };
	double rpm;

	c.duty_max = 0.9f;
	CHECK(!jl_motor_config_error(&c, &b));
	b.window = 3.2e-6f; CHECK(jl_motor_config_error(&c, &b) != 0);       /* too long for 40 kHz */
	b.window = 0.3e-6f; CHECK(jl_motor_config_error(&c, &b) != 0);       /* shorter than the sampling */
	b.window = 2.5e-6f; b.only_sum_i = true; CHECK(jl_motor_config_error(&c, &b) != 0);

	for (rpm = 3000; rpm < 34000; rpm += 5000)
		current_error(rpm, 40000, 2.2e-6, 1, 0, 0.3);
	for (rpm = 4000; rpm < 30000; rpm += 8000)
		current_error(rpm, 25000, 2.8e-6, 1, 0, 0.45);
	current_error(12000, 40000, 2.2e-6, 1.3, 0, 0.5);    /* the inductance in the settings is wrong */
	current_error(12000, 40000, 2.2e-6, 0.75, 0, 0.8);
	current_error(20000, 40000, 2.2e-6, 1, 50, 1.0);     /* the calculation is late now and then */
}

static void test_config(void)
{
	jl_motor_config ok = pump_config(), c;
	jl_motor_board b = { 25e-6f, 25e-6f, 0.3e-6f, 1.5e-6f, 41.25f, true, false, false, 0, 0, 0 };
	static jl_motor m;
	CHECK(jl_motor_config_error(&ok, &b) == 0);
#define BAD(x) do { c = ok; x; CHECK(jl_motor_config_error(&c, &b) != 0); } while (0)
	BAD(c.pole_pairs = 0);
	BAD(c.i_max = 40);
	BAD(c.i_trip = 60);
	BAD(c.v_min = 50);
	BAD(c.duty_max = 1);
	BAD(c.rpm_max = 100000);
	BAD(c.open_rpm = 50000);
	BAD(c.i_start = 26);
	BAD(c.flux = (float)NAN);
	BAD(c.r = -1);
	BAD(c.accel = 0);
	BAD((c.mode = 1, c.rpm_max = 20000, c.advance_deg = 40));
	BAD(c.mode = 1);
#undef BAD
	jl_motor_init(&m, &ok, &b);
	jl_motor_speed(&m, (float)NAN);
	CHECK(m.state == JL_MOTOR_OFF);
	jl_motor_speed(&m, 5000);
	CHECK(m.state == JL_MOTOR_OFFSET);
	CHECK(!jl_motor_configure(&m, &ok));      /* not while it runs */
}

static void test_servo(void)
{
	jl_servo_in in = { 1000, 2000, 0.1f, false, 0, 0, 0 };
	int k;
	for (k = 0; k < 200; k++)
		CHECK(jl_servo_update(&in, 1800, true, 0.02f) == 0);     /* throttle open at power-up */
	for (k = 0; k < 60; k++)
		CHECK(jl_servo_update(&in, 1000, true, 0.02f) == 0);
	NEAR(jl_servo_update(&in, 1500, true, 0.02f), 0.5, 1e-3);
	NEAR(jl_servo_update(&in, 0, false, 0.02f), 0.5, 1e-3);
	for (k = 0; k < 10; k++)
		(void)jl_servo_update(&in, 0, false, 0.02f);
	CHECK(jl_servo_update(&in, 1500, true, 0.02f) == 0);
}

/* Speed of a motor without current, from the voltages of a turning rotor. The rotor hangs at
 * the diodes to ground, and the ADC sees nothing below 0. */
static void test_coast(void)
{
	static rig r;
	static const double rpm[] = { 6000, 20000, 60000, 120000 };
	int k, i, n;
	for (k = 0; k < 8; k++) {
		jl_motor_config c = pump_config();
		double w = rpm[k / 2] / 60 * 6.283185307, th = 0, lowest = 1e9, highest = 0;
		c.pole_pairs = 1; c.flux = 0.002f; c.rpm_max = 130000;
		rig_init(&r, &c);
		for (n = 0; n < 16000; n++) {            /* 0.4 s */
			double e[3], low = 0;
			for (i = 0; i < 3; i++) {
				e[i] = -w * 0.002 * sin((k & 1 ? -th : th) - i * 2.0943951);
				if (e[i] < low) low = e[i];
			}
			for (i = 0; i < 3; i++) {
				double v = e[i] + (-low > 0.7 ? -low - 0.7 : 0);
				r.in.v[i] = (float)(floor((v > 0 ? v : 0) / 153 * 4096) / 4096 * 153);
				r.in.i[i] = 0;
			}
			th = fmod(th + w * 25e-6, 6.283185307);
			jl_motor_step(&r.m, &r.in, &r.out);
			if (n > 12000) {
				lowest = fmin(lowest, (double)r.m.rpm);
				highest = fmax(highest, (double)r.m.rpm);
			}
		}
		CHECK(r.m.state == JL_MOTOR_OFF && r.out.leg[0] == JL_LEG_OFF);
		NEAR(lowest, rpm[k / 2], 0.05 * rpm[k / 2]);
		NEAR(highest, rpm[k / 2], 0.05 * rpm[k / 2]);
		for (i = 0; i < 3; i++) r.in.v[i] = 0;
		for (n = 0; n < 16000; n++) jl_motor_step(&r.m, &r.in, &r.out);
		CHECK(r.m.rpm < 20);
	}
	{   /* a motor that was running: the speed goes on without a gap */
		jl_motor_config c = pump_config();
		double worst = 0;
		rig_init(&r, &c);
		jl_motor_speed(&r.m, 15000);
		run(&r, 2.0);
		CHECK(r.m.state == JL_MOTOR_RUN);
		jl_motor_stop(&r.m);
		for (n = 0; n < 20000 && ms_rpm(&r.s) > 7000; n++) {
			run(&r, 25e-6);
			worst = fmax(worst, fabs((double)r.m.rpm - ms_rpm(&r.s)));
		}
		CHECK(r.m.state == JL_MOTOR_OFF);
		if (verbose)
			printf("coasting: %d steps, error up to %.0f rpm\n", n, worst);
		CHECK(n > 200 && worst < 800);
	}
}

int main(int argc, char **argv)
{
	struct { const char *name; void (*f)(void); } t[] = {
		{ "math", test_math }, { "config", test_config }, { "servo", test_servo }, { "foc", test_foc_runs },
		{ "angle", test_foc_any_angle }, { "salient", test_foc_salient }, { "weak", test_field_weakening },
		{ "catch", test_catch }, { "limits", test_limits }, { "faults", test_faults }, { "ident", test_ident },
		{ "wrong", test_wrong_data }, { "sixstep", test_sixstep }, { "auto", test_auto }, { "coast", test_coast },
		{ "oneshunt", test_oneshunt }
	};
	unsigned k;
	if (argc > 1 && !strcmp(argv[1], "one")) {
		one = true;
		argc--;
		argv++;
	}
	verbose = argc > 1;
	trace = argc > 2;
	for (k = 0; k < sizeof t / sizeof *t; k++)
		if (argc < 2 || !strcmp(argv[1], t[k].name)) {
			int before = failures;
			t[k].f();
			if (failures != before)
				printf("FAILED: %s\n", t[k].name);
		}
	printf("motor: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
