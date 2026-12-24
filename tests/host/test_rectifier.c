/* The generator bridge with MOSFETs that work as rectifier, against the simulation in gen_sim.h. */
#include <stdio.h>
#include <string.h>
#include "gen_sim.h"
#include "power/jl_rectifier.h"

static int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)

#define DT 50e-6

typedef struct {
	gen_sim s;
	jl_rectifier r;
	jl_rectifier_output o;
	gs_pulse low[2][3], high[2][3];
	float shunt[3], volt[3];
	double hz;                      /* what the speed measurement says, 4 ms late */
	double dir;                     /* -1: two phases exchanged */
	int first;
} rig;

static unsigned seed;
static double rnd(double a, double b)
{
	seed = seed * 1103515245u + 12345u;
	return a + (b - a) * (double)(seed >> 8 & 0xFFFFu) / 65535.0;
}

static jl_rectifier_config config(void)
{
	jl_rectifier_config c = { (float)DT, (float)DT, 1e-6f, 1e-6f, 6, 4, 2.5f };
	return c;
}

static void begin(rig *g, double hz, double volts, double l)
{
	static const rig none;
	jl_rectifier_config c = config();

	*g = none;
	gs_init(&g->s);
	g->s.f = g->hz = hz;
	g->s.volt_s = volts / sqrt(3.0) / (hz * 6.283185307);
	g->s.v_bus = 0.9 * volts;
	g->s.l = l;
	g->dir = 1;
	jl_rectifier_init(&g->r, &c);
}

static void swap(float v[3]) { float t = v[1]; v[1] = v[2]; v[2] = t; }

static void run(rig *g, int periods)
{
	int n, k;

	for (n = 0; n < periods; n++) {
		float i[3], v[3];
		gs_pulse *l, *h;

		memcpy(i, g->shunt, sizeof i);
		memcpy(v, g->volt, sizeof v);
		if (g->dir < 0) {
			swap(i);
			swap(v);
		}
		g->hz += (g->s.f - g->hz) * DT / 4e-3;
		jl_rectifier_step(&g->r, i, (float)atan2((v[1] - v[2]) / sqrt(3.0), (2 * v[0] - v[1] - v[2]) / 3), (float)(g->hz * g->dir), &g->o);
		g->first += !g->o.active && g->first >= 0 ? 1 : 0;
		memcpy(g->low[0], g->low[1], sizeof g->low[0]);
		memcpy(g->high[0], g->high[1], sizeof g->high[0]);
		l = g->low[1];
		h = g->high[1];
		for (k = 0; k < 3; k++) {
			int p = g->dir < 0 && k ? 3 - k : k;
			l[p] = (gs_pulse){ (double)g->o.low_on[k], (double)g->o.low_off[k] };
			h[p] = (gs_pulse){ (double)g->o.high_on[k], (double)g->o.high_off[k] };
			CHECK(l[p].on >= 0 && l[p].off <= 1 && h[p].on >= 0 && h[p].off <= 1);
			CHECK(g->o.active || (l[p].off == 0 && h[p].off == 0));
			CHECK(l[p].on >= l[p].off || h[p].on >= h[p].off || l[p].off + 0.02 < h[p].on || h[p].off + 0.02 < l[p].on);
		}
		gs_period(&g->s, DT, g->low[0], g->high[0], g->o.active ? 1.0 : 6e-6, g->shunt, g->volt);
	}
}

static double heat(const rig *g) { return (g->s.e_diode + g->s.e_fet) / g->s.t; }

/* 80 V, 14 A: the bridge at 40 A on the 28 V side */
static void steady(void)
{
	static const double volts[3] = { 80, 78, 55 }, hz[3] = { 2030, 1450, 1210 }, power[3] = { 1150, 700, 1150 };
	int k, dir;

	for (k = 0; k < 3; k++)
		for (dir = 1; dir >= -1; dir -= 2) {
			rig g;
			double diodes, amps;

			begin(&g, hz[k], volts[k], 30e-6);
			g.dir = dir;
			g.s.power = power[k];
			g.s.noise = 0.3;
			g.s.offset[0] = 0.8;
			g.s.offset[1] = -0.6;
			run(&g, 2000);
			CHECK(!g.o.active && g.r.state == JL_RECT_OFF && g.r.amps == 0.0f);
			gs_clear(&g.s);
			run(&g, 1000);
			diodes = heat(&g);
			jl_rectifier_enable(&g.r, true);
			run(&g, 2500);
			gs_clear(&g.s);
			run(&g, 4000);
			amps = g.s.q_bus / g.s.t;
			printf("%.0f V %.1f A: %.1f W with diodes, %.1f W now\n", volts[k], amps, diodes, heat(&g));
			CHECK(g.r.state == JL_RECT_WORK && g.r.stops == 0);
			CHECK(heat(&g) < 0.4 * diodes);
			CHECK(g.s.worst_back < 0.5 && g.s.both == 0);
			CHECK(fabs((double)g.r.amps - amps) < 0.06 * amps + 0.3);
			CHECK(fabs((double)(g.r.rate / DT) / g.s.f - 1) < 0.002);
			jl_rectifier_enable(&g.r, false);
			run(&g, 1);
			CHECK(!g.o.active && g.r.amps == 0.0f);
		}
}

/* All kinds of generators and speeds, also those with exactly 8, 9, 10, 12, 15 samples per turn */
static void survey(int from, int count)
{
	static const double whole[7] = { 20, 15, 12, 10, 9, 8, 7.5 };
	double before = 0, after = 0, worst = 0;
	int n, k, idle = 0;

	seed = (unsigned)from * 7919u + 1u;
	for (n = 0; n < count; n++) {
		rig g;
		double hz = rnd(0, 1) < 0.4 ? 20000 / whole[(int)rnd(0, 6.99)] : rnd(600, 3000), volts = rnd(35, 100), l = rnd(10e-6, 80e-6);
		double amps = rnd(7, 30), most = 0.45 * volts / (sqrt(3) * 6.283 * hz * l), d;

		begin(&g, hz, volts, l);
		amps = amps > most ? most : amps;
		g.s.power = amps * volts * 0.85;
		g.s.r = rnd(0.005, 0.035);
		g.s.third = rnd(-0.2, 0.2);
		g.s.noise = rnd(0, 0.6);
		g.s.skew = rnd(0, 1e-6);
		g.s.delay = rnd(0, 0.4e-6);
		for (k = 0; k < 3; k++)
			g.s.offset[k] = rnd(-1, 1);
		g.s.turn = rnd(0, 1);
		run(&g, 700);
		gs_clear(&g.s);
		run(&g, 600);
		d = heat(&g);
		gs_clear(&g.s);
		jl_rectifier_enable(&g.r, true);
		run(&g, 1800);
		worst = fmax(worst, g.s.worst_back);
		CHECK(g.s.both == 0);
		gs_clear(&g.s);
		run(&g, 1000);
		worst = fmax(worst, g.s.worst_back);
		CHECK(heat(&g) < 1.03 * d + 0.2);
		CHECK(g.s.both == 0);
		if (amps > 9) {
			before += d;
			after += heat(&g);
			idle += heat(&g) > 0.8 * d;
		}
	}
	printf("%d generators: %.0f W with diodes, %.0f W now, worst current backward %.1f A, %d without a gain\n", count, before, after, worst, idle);
	CHECK(after < 0.45 * before);
	CHECK(worst < 4);
	CHECK(idle <= count / 10);
}

/* What happens in flight: the load goes, comes, swings; the engine runs up, dies */
static void changes(int from, int count)
{
	double worst = 0, high = 0;
	unsigned stops = 0;
	int n, k;

	seed = (unsigned)from * 104729u + 5u;
	for (n = 0; n < count; n++) {
		rig g;
		int kind = n % 8, at = 1400 + (int)rnd(0, 100);
		double hz = rnd(900, 2200), to = rnd(900, 2200), ramp = rnd(600, 2000), volts = rnd(45, 95), l = rnd(10e-6, 60e-6);
		double most = 0.4 * volts / (sqrt(3) * 6.283 * hz * l), amps = fmin(rnd(5, 25), most), power = amps * volts * 0.85, swing = rnd(20, 90);

		begin(&g, hz, volts, l);
		g.s.power = power;
		g.s.r = rnd(0.005, 0.035);
		g.s.third = rnd(-0.2, 0.2);
		g.s.noise = rnd(0, 0.6);
		g.s.delay = rnd(0, 0.4e-6);
		for (k = 0; k < 3; k++)
			g.s.offset[k] = rnd(-1, 1);
		run(&g, 500);
		jl_rectifier_enable(&g.r, true);
		gs_clear(&g.s);
		run(&g, at);
		for (k = 0; k < 2500; k++) {
			switch (kind) {
			case 0: g.s.power = 0; break;
			case 1: g.s.power = k < 1200 ? 0.3 * power : power; break;
			case 2: g.s.f += (to > g.s.f ? 1 : -1) * ramp * DT; break;
			case 3: if (k == 0) g.s.v_bus += 6; break;
			case 4: g.s.power = power * (1 + 0.6 * sin(k * DT * 6.283 * swing)); break;
			case 5: g.s.f = hz * (1 + 0.01 * sin(k * DT * 6.283 * 25)); break;
			case 6: g.s.power = k < 100 ? 0 : power; break;
			default: g.s.f *= g.s.f > 0.4 * hz ? 1 - 3 * DT : 1; break;     /* flame-out */
			}
			run(&g, 1);
		}
		if (g.s.worst_back > 9)
			printf("kind %d: %.0f Hz %.0f uH %.0f V %.1f A: backward %.1f A\n", kind, hz, l * 1e6, volts, amps, g.s.worst_back);
		worst = fmax(worst, g.s.worst_back);
		high = fmax(high, g.s.v_top / volts);
		stops += g.r.stops;
		CHECK(g.s.both == 0);
	}
	printf("%d changes: worst current backward %.1f A, %u stops\n", count, worst, stops);
	CHECK(worst < 15);
	CHECK(high < 1.6);
	CHECK(stops <= (unsigned)count / 10u);
}

static void rules(void)
{
	rig g;
	int n, active;

	/* Little current: the diodes are good enough */
	begin(&g, 2030, 80, 30e-6);
	g.s.power = 200;
	jl_rectifier_enable(&g.r, true);
	run(&g, 4000);
	CHECK(g.first == 4000 && g.s.worst_back == 0);
	CHECK(fabs((double)g.r.amps - 2.6) < 1);

	/* Not too soon, then it works. A trip stops it at once, and it comes back */
	g.s.power = 1000;
	g.first = 0;
	jl_rectifier_enable(&g.r, false);
	jl_rectifier_enable(&g.r, true);
	run(&g, 3000);
	CHECK(g.first > 800 && g.first < 2500 && g.o.active);
	jl_rectifier_stop(&g.r);
	CHECK(g.r.stops == 1);
	run(&g, 1);
	CHECK(!g.o.active);
	run(&g, 3000);
	CHECK(g.o.active && g.r.stops == 1);

	/* Always tripping: less and less often */
	for (n = active = 0; n < 60000; n++) {
		run(&g, 1);
		active += g.o.active;
		if (g.o.active)
			jl_rectifier_stop(&g.r);
	}
	CHECK(active >= 2 && active <= 8 && g.r.wait > 0.3f);

	/* Values that cannot be */
	begin(&g, 2030, 80, 30e-6);
	g.s.power = 1000;
	jl_rectifier_enable(&g.r, true);
	run(&g, 3000);
	CHECK(g.o.active);
	g.shunt[1] = NAN;
	run(&g, 1);
	CHECK(!g.o.active);
	run(&g, 3000);
	CHECK(g.o.active);
	g.hz = 1e9;
	run(&g, 1);
	CHECK(!g.o.active);
	g.hz = 0;
	run(&g, 1);
	CHECK(!g.o.active);
	g.hz = 2030;
	run(&g, 3000);
	CHECK(g.o.active);
	{       /* current from the bus through a MOSFET */
		float i[3] = { -4, 0, 0 };
		jl_rectifier_step(&g.r, i, 0, 2030, &g.o);
		CHECK(!g.o.active);
	}
	CHECK(g.s.worst_back < 0.5 && g.s.both == 0);
}

int main(int argc, char **argv)
{
	const char *what = argc > 1 ? argv[1] : "rules";
	int from = argc > 2 ? atoi(argv[2]) : 1, count = argc > 3 ? atoi(argv[3]) : 60;

	if (!strcmp(what, "steady"))
		steady();
	else if (!strcmp(what, "survey"))
		survey(from, count);
	else if (!strcmp(what, "changes"))
		changes(from, count);
	else
		rules();
	printf("%s: %d checks, %d failures\n", what, checks, failures);
	return failures != 0;
}
