/* The converter control on the simulated power stage of buck_sim.h. */
#include <stdio.h>
#include <stdlib.h>
#include "buck_sim.h"

static int checks, failures;
static double tell_out, tell_in;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)

static buck_sim s;
static jl_buck b;

static double pick(double low, double high) { return low + (high - low) * rand() / RAND_MAX; }

static void begin(double v_gen)
{
	jl_buck_config c = bs_config();
	jl_buck_board p = bs_board();

	bs_init(&s);
	jl_buck_init(&b, &c, &p);
	CHECK(!b.config_error);
	s.v_gen = v_gen;
	s.i_gen = 0.0;
	if (v_gen > s.v_in + 1.6)
		s.v_in = v_gen - 1.6;            /* the turbine has brought it up slowly */
	bs_run(&s, &b, 0.01);
}

static void work(double v_gen, double load, bool battery)
{
	begin(v_gen);
	s.load = load;
	jl_buck_command(&b, JL_BUCK_DOWN);
	bs_run(&s, &b, 0.06);
	s.battery = battery;
	bs_run(&s, &b, 0.03);
	bs_clear(&s);
}

static void safe(void)                               /* what must hold whatever happens */
{
	CHECK(s.both == 0.0);
	CHECK(s.i_max < 33.0);
	CHECK(s.boot_min > 8.5);
}

static void test_config(void)
{
	jl_buck_config c = bs_config();
	jl_buck_board p = bs_board();

	CHECK(!jl_buck_config_error(&c, &p));
	c.i_max = 50.0f; CHECK(jl_buck_config_error(&c, &p)); c = bs_config();
	c.v_out = 29.5f; CHECK(jl_buck_config_error(&c, &p)); c = bs_config();
	c.v_in_min = 30.0f; CHECK(jl_buck_config_error(&c, &p)); c = bs_config();
	c.v_in_max = (float)NAN; CHECK(jl_buck_config_error(&c, &p)); c = bs_config();
	c.v_out = (float)NAN; CHECK(jl_buck_config_error(&c, &p)); c = bs_config();
	p.phases = 5; CHECK(jl_buck_config_error(&c, &p)); p = bs_board();
	p.l = 0.0f; CHECK(jl_buck_config_error(&c, &p)); p = bs_board();

	c.v_out = 0.0f;                              /* wrong settings: nothing moves */
	bs_init(&s);
	jl_buck_init(&b, &c, &p);
	s.v_gen = 60.0;
	jl_buck_command(&b, JL_BUCK_DOWN);
	bs_run(&s, &b, 0.02);
	CHECK(b.state == JL_BUCK_FAULT && b.fault == JL_BF_CONFIG && s.i_max <= 0.0);
	jl_buck_clear(&b);
	CHECK(b.state == JL_BUCK_FAULT);
	c = bs_config();
	CHECK(jl_buck_configure(&b, &c));
	bs_run(&s, &b, 0.06);
	CHECK(b.state == JL_BUCK_WORKING);
	c.i_max = 80.0f;                             /* refused while it works */
	CHECK(!jl_buck_configure(&b, &c) && b.state == JL_BUCK_WORKING && b.cfg.i_max == 40.0f);
}

/* Voltage, current, sharing and efficiency over the whole range */
static void test_steady(void)
{
	static const double volt[] = { 52, 60, 80, 100 }, amps[] = { 0.3, 2, 6, 15, 30 };
	unsigned i, j;

	for (i = 0; i < 4; i++)
		for (j = 0; j < 5; j++) {
			work(volt[i], amps[j], false);
			bs_run(&s, &b, 0.02);
			CHECK(b.state == JL_BUCK_WORKING);
			if (amps[j] < 20.0 || volt[i] > 55.0)
				CHECK(fabs(s.v_out - 28.0) < 0.12 && s.v_out_max - s.v_out_min < 0.5);
			CHECK(fabs(b.i_out - amps[j]) < 0.15 * amps[j] + 0.3 || volt[i] < 55.0);
			CHECK(s.i_min > -0.5);               /* no reversal */
			CHECK(s.e_back < 1e-3);
			CHECK(b.trips_current + b.trips_reverse + b.trips_voltage == 0);
			if (amps[j] >= 6.0)
				CHECK(s.e_out / s.e_in > 0.96);
			safe();
		}
	work(80, 0, true);                           /* battery: limited by i_max */
	bs_run(&s, &b, 0.02);
	CHECK(fabs(s.i_bat - 40.0) < 1.5 && fabs(b.i_out - 40.0) < 1.0);
	CHECK(fabs(s.i[0] - s.i[1]) < 16.0);
	jl_buck_derate(&b, 0.25f);                   /* hot */
	bs_run(&s, &b, 0.01);
	CHECK(fabs(b.i_out - 10.0) < 0.6);
	jl_buck_derate(&b, 1.0f);
	s.v_bat = 28.4;                              /* full battery: nothing flows back out of it */
	bs_clear(&s);
	bs_run(&s, &b, 0.03);
	CHECK(b.i_out < 0.3 && s.e_back < 5e-3);   /* only the short pulses for the bootstrap supply: 0.1 W */
	safe();
}

/* The failure that destroyed MOSFETs in V6.1. 100 times in each of three runs, with parts and sensors at the ends of their tolerances */
static void test_battery(void)
{
	int n;

	for (n = 0; n < 100; n++) {
		double open = pick(50, 100), load = n % 3 == 0 ? 0.3 : pick(0.3, 30);

		begin(open);
		s.v_bat = pick(23.5, 27.8);
		s.r_bat = pick(0.015, 0.06);
		s.l[0] = pick(16e-6, 28e-6);
		s.l[1] = pick(16e-6, 28e-6);
		s.c_out = pick(1.5e-3, 2.5e-3);
		s.gain[0] = pick(0.97, 1.03);
		s.gain[1] = pick(0.97, 1.03);
		s.offset[0] = pick(-0.5, 0.5);
		s.offset[1] = pick(-0.5, 0.5);
		s.v_out_gain = pick(0.99, 1.01);
		s.load = load;
		bs_run(&s, &b, 0.01);
		jl_buck_command(&b, JL_BUCK_DOWN);
		bs_run(&s, &b, 0.05 + pick(0, 25e-6 * 40));
		bs_clear(&s);
		s.battery = false;
		bs_run(&s, &b, 0.03);
		CHECK(b.state == JL_BUCK_WORKING);
		CHECK(s.v_out_max < 30.6);               /* below the comparator at 30.7 to 35.9 V */
		CHECK(s.v_in_max < fmax(open, 50) + 1.0);   /* the converter does not lift the input */
		CHECK(s.e_back < 2e-3);
		CHECK(b.trips_voltage == 0 && !b.short_input);
		if (load < 15.0)
			CHECK(s.v_out_min > 22.0 && fabs(s.v_out - 28.0) < 0.5);
		tell_out = fmax(tell_out, s.v_out_max);
		tell_in = fmax(tell_in, s.v_in_max - open);
		s.battery = true;                        /* and back, with its cable and without a spark in the program */
		bs_run(&s, &b, 0.02);
		CHECK(b.state == JL_BUCK_WORKING || b.state == JL_BUCK_PAUSE);
		safe();
		if (failures > 20)
			return;
	}
}

static void test_load(void)
{
	work(75, 1, false);
	s.load = 25;
	bs_run(&s, &b, 0.02);
	CHECK(s.v_out_min > 24.5 && fabs(s.v_out - 28.0) < 0.2);
	bs_clear(&s);
	s.load = 0.5;
	bs_run(&s, &b, 0.02);
	CHECK(s.v_out_max < 30.0 && s.v_out_min > 27.0 && s.i_min > -0.6);
	safe();
	/* The turbine slows down and accelerates */
	work(90, 10, false);
	while (s.v_gen > 48) { s.v_gen -= 1.0; bs_run(&s, &b, 0.0005); }
	while (s.v_gen < 98) { s.v_gen += 1.0; bs_run(&s, &b, 0.0005); }
	CHECK(b.state == JL_BUCK_WORKING && s.v_out_min > 27.0 && s.v_out_max < 29.0);
	safe();
}

/* A generator that cannot deliver what is asked for */
static void test_weak(void)
{
	work(55, 0, true);
	s.r_gen = 1.2;
	bs_run(&s, &b, 0.1);
	CHECK(b.state == JL_BUCK_WORKING && s.v_in > 40.0 && s.v_in < 47.5);
	CHECK(b.i_out > 9.0 && b.i_out < 20.0);
	bs_clear(&s);
	bs_run(&s, &b, 0.02);
	CHECK(s.v_in_max < s.v_in + 1.0);            /* steady, it does not swing */
	s.v_gen = 30;                                /* flame-out */
	bs_run(&s, &b, 0.1);
	CHECK(b.i_out < 0.3 && s.v_in > 28.0 && s.e_back < 0.2 * 0.1);
	s.v_gen = 70;
	bs_run(&s, &b, 0.1);
	CHECK(b.i_out > 15.0);
	safe();
}

static void test_pass(void)
{
	int n;

	begin(0);
	jl_buck_command(&b, JL_BUCK_PASS);
	bs_run(&s, &b, 0.08);
	CHECK(jl_buck_passing(&b));
	s.starter = 40;
	bs_run(&s, &b, 0.05);
	bs_clear(&s);
	bs_run(&s, &b, 0.05);
	CHECK(jl_buck_passing(&b) && b.v_out - b.v_in < 0.6f);
	CHECK(fabs(b.i_out + 40.0) < 2.5);
	/* The body diodes would make 32 W */
	CHECK(s.e_loss / 0.05 < 15.0 && s.v_in_max < 28.0);
	CHECK(b.trips_current + b.trips_reverse + b.trips_voltage == 0);
	safe();
	s.starter = 0;
	jl_buck_command(&b, JL_BUCK_OFF);
	bs_run(&s, &b, 0.01);
	CHECK(b.state == JL_BUCK_STOPPED && s.v_in < 32.0);

	/* The battery goes during a start. Afterwards it comes back */
	for (n = 0; n < 100; n++) {
		begin(0);
		s.v_bat = pick(23.5, 27.8);
		s.l[0] = pick(16e-6, 28e-6);
		jl_buck_command(&b, JL_BUCK_PASS);
		bs_run(&s, &b, 0.08);
		s.starter = pick(0, 40);
		bs_run(&s, &b, 0.02 + pick(0, 1e-3));
		bs_clear(&s);
		s.battery = false;
		bs_run(&s, &b, 0.02);
		CHECK(s.v_in_max < 31.0 && s.v_out_max < 30.0 && s.i_min > -32.0);
		CHECK(s.both == 0.0);
	}

	/* The input is still charged from the last run: it must not be thrown onto the battery */
	begin(0);
	s.v_in = 78.0;
	bs_clear(&s);
	jl_buck_command(&b, JL_BUCK_PASS);
	bs_run(&s, &b, 0.008);
	CHECK(b.state == JL_BUCK_DRAINING);
	bs_run(&s, &b, 0.2);
	CHECK(jl_buck_passing(&b) && s.i_max < 26.0 && s.i_min > -12.0);
	CHECK(b.trips_current == 0);
	/* The starter does not stop in time and the turbine drives it: high sides off */
	s.v_gen = 45.0;
	bs_run(&s, &b, 0.05);
	CHECK(s.i_max < 33.0);
	safe();
}

static void test_faults(void)
{
	double before;

	/* Short circuit at the output. (The supplies of the board die with it, here they do not) */
	work(80, 10, true);
	s.load_r = 0.02;
	s.battery = false;
	bs_run(&s, &b, 0.02);
	CHECK(b.state == JL_BUCK_FAULT || b.state == JL_BUCK_PAUSE || b.state == JL_BUCK_STOPPED);
	CHECK(s.i_max < 36.0 && s.i_min > -1.0 && fabs(s.i[0]) < 0.1);

	/* The generator runs away: off, and it has to be shorted */
	work(80, 10, true);
	while (s.v_gen < 140) { s.v_gen += 0.5; bs_run(&s, &b, 0.0002); }
	CHECK(b.fault == JL_BF_INPUT_HIGH && b.short_input && s.v_in_max < 110.0);
	bs_run(&s, &b, 0.02);
	CHECK(s.i[0] == 0.0 && s.i[1] == 0.0);
	jl_buck_command(&b, JL_BUCK_OFF);
	bs_run(&s, &b, 0.02);
	CHECK(b.short_input);                        /* until somebody says so */
	jl_buck_clear(&b);
	CHECK(!b.short_input && b.state == JL_BUCK_STOPPED);

	/* The battery goes and the output comparator trips as well: a pause, then on */
	work(80, 8, false);
	s.latched_v = true;
	bs_run(&s, &b, 0.03);
	CHECK(b.state == JL_BUCK_WORKING && b.trips_voltage == 1 && b.pauses == 1);
	CHECK(s.v_out_min > 20.0 && fabs(s.v_out - 28.0) < 0.2);
	for (before = 0; before < 30 && b.state != JL_BUCK_FAULT; before++) {     /* not for ever */
		s.latched_v = true;
		bs_run(&s, &b, 0.004);
	}
	CHECK(b.state == JL_BUCK_FAULT && b.fault == JL_BF_OUTPUT_HIGH);

	/* A high side that is shorted */
	begin(70);
	s.high_shorted = true;
	bs_run(&s, &b, 0.02);
	CHECK(b.state == JL_BUCK_FAULT && b.short_input);
	work(60, 5, false);
	s.high_shorted = true;
	bs_run(&s, &b, 0.02);
	CHECK(b.state == JL_BUCK_FAULT && b.short_input);

	/* Sensors */
	work(80, 10, true);
	s.s.i[0] = 0;
	{
		jl_buck_output o;
		jl_buck_sample bad = s.s;
		bad.i[1] = (float)NAN;
		jl_buck_step(&b, &bad, &o);
		CHECK(o.leg[0] == JL_BUCK_LEG_OFF && o.leg[1] == JL_BUCK_LEG_OFF);
		jl_buck_step(&b, &bad, &o);
		CHECK(b.fault == JL_BF_SIGNAL && o.leg[0] == JL_BUCK_LEG_OFF);
	}
	work(80, 5, true);
	s.gain[0] = 0.0;                             /* one current is not seen: the comparator limits it */
	bs_run(&s, &b, 0.05);
	CHECK(s.i_max < 36.0 && b.state == JL_BUCK_FAULT && b.fault == JL_BF_OVERCURRENT);
	CHECK(jl_buck_fault_name(b.fault)[0] && jl_buck_fault_name((jl_buck_fault)99)[0] == '?');

	/* Gate supply */
	work(80, 5, true);
	s.latched_gate = true;
	bs_run(&s, &b, 0.05);
	CHECK(b.state == JL_BUCK_WORKING && b.trips_gate == 1);
	safe();
}

/* Commands at random moments, one after the other */
static void test_commands(void)
{
	int n;

	begin(60);
	for (n = 0; n < 400; n++) {
		jl_buck_command(&b, (jl_buck_mode)(rand() % 3));
		s.v_gen = rand() % 4 ? pick(0, 95) : s.v_gen;
		s.load = pick(0, 20);
		s.battery = rand() % 5 != 0;
		bs_run(&s, &b, pick(0, 0.02));
	}
	CHECK(s.both == 0.0 && s.i_max < 36.0 && s.i_min > -36.0);
	CHECK(s.v_in_max < 110.0 && s.v_out_max < 33.0);
}

int main(int argc, char **argv)
{
	static const struct { const char *name; void (*f)(void); } test[] = {
		{ "config", test_config }, { "steady", test_steady }, { "battery", test_battery }, { "load", test_load },
		{ "weak", test_weak }, { "pass", test_pass }, { "faults", test_faults }, { "commands", test_commands }
	};
	unsigned i;

	srand(argc > 2 ? (unsigned)atoi(argv[2]) : 1);
	for (i = 0; i < sizeof test / sizeof *test; i++)
		if (argc < 2 || !strcmp(argv[1], test[i].name))
			test[i].f();
	if (tell_out > 0.0)
		printf("buck: battery lost 100 times: 28 V bus at most %.1f V, input at most %.1f V above the generator\n", tell_out, tell_in);
	printf("buck %s: %d checks, %d failures\n", argc > 1 ? argv[1] : "all", checks, failures);
	return failures != 0;
}
