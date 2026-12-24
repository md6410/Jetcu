/* The order in which board V7 gets its power, with everything that can go wrong. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../../firmware/board/v7/power.h"

static int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)

static power p;
static power_in in;
static double battery, bus, tau, load;       /* load: V that are missing at the resistors */
static bool gate_dead, open_switch;
static double worst_step;

static void fresh(void)
{
	memset(&p, 0, sizeof p);
	memset(&in, 0, sizeof in);
	battery = 25; bus = 0; tau = 0.15; load = 0; gate_dead = open_switch = false; worst_step = 0;
	in.battery.valid = in.bus.valid = in.gate.valid = true;
}

static bool run(double seconds)
{
	bool ready = false, was;
	for (; seconds > 0; seconds -= 0.01) {
		in.battery.value = (float)battery;
		in.bus.value = (float)bus;
		in.gate.value = p.gate_12v && !gate_dead ? 12.0f : 0.0f;
		in.gate_good = in.gate.value > 11;
		was = p.main_switch;
		ready = power_step(&p, &in, 0.01f);
		CHECK(ready == (p.state == POWER_READY));
		CHECK(!p.gate_12v || p.main_switch);
		if (p.main_switch && !was && battery - bus > worst_step)
			worst_step = battery - bus;
		if (p.main_switch && !open_switch) bus = battery;
		else if (p.precharge) bus += (battery - load - bus) * (1 - exp(-0.01 / tau));
		else bus *= exp(-0.01 / 2.0);
	}
	return ready;
}

int main(void)
{
	int k;

	fresh();                                 /* as it should be */
	CHECK(!run(0.3) && !p.main_switch && p.precharge);
	CHECK(run(1.5) && p.main_switch && p.gate_12v && !p.precharge && !p.error);
	CHECK(worst_step < 1.0);
	battery = 17;                            /* the starter pulls the battery down */
	CHECK(run(3));

	for (k = 0; k < 40; k++) {               /* the monitor is missing or wrong, capacitors of any size */
		fresh();
		tau = 0.05 + 0.02 * k;
		in.battery.valid = (k & 1) != 0;
		for (; bus < battery - 0.5 && !p.main_switch; ) {
			battery = 14; (void)run(0.01); battery = 25;     /* 11 V too low */
			if (p.state == POWER_FAILED || p.state == POWER_PAUSE) break;
		}
		run(3);
		CHECK(worst_step < 3.0);
	}

	fresh();                                 /* short circuit: three tries, then never again */
	load = 24;
	CHECK(!run(60) && p.state == POWER_FAILED && p.tries == 3 && !p.precharge && !p.main_switch && strstr(p.error, "short"));
	load = 0;
	CHECK(!run(60) && !p.main_switch);

	fresh();                                 /* gone after the first try */
	load = 24;
	run(3.5);
	CHECK(p.state == POWER_PAUSE && !p.precharge);
	load = 0;
	CHECK(run(15) && !p.error);
	run(61);
	CHECK(p.tries == 0);

	fresh();                                 /* a second try with capacitors that are still half full */
	in.battery.valid = false;
	gate_dead = true;
	run(3);
	CHECK(p.state == POWER_PAUSE && strstr(p.error, "gate"));
	gate_dead = false;
	tau = 1.0;
	worst_step = 0;
	run(20);
	CHECK(worst_step < 2.0);

	fresh();                                 /* the 12 V fail while it runs */
	CHECK(run(2));
	gate_dead = true;
	CHECK(!run(0.1) && !p.gate_12v && !p.main_switch && strstr(p.error, "failed"));

	fresh();                                 /* the switch does not close, or opens */
	CHECK(run(2));
	open_switch = true;
	CHECK(!run(1.0) && strstr(p.error, "opened"));

	fresh();
	battery = 11;
	CHECK(!run(5) && !p.main_switch && strstr(p.error, "too low"));
	fresh();
	in.bus.valid = false;
	CHECK(!run(5) && !p.main_switch && strstr(p.error, "measured"));

	printf("power of board V7: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
