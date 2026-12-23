/* Tests of the engine logic against the simulated engine. */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "engine_sim.h"

static int checks, failures;
static const char *test_name;

#define CHECK(c) do { checks++; if (!(c)) { failures++; \
	printf("FAIL %s:%d [%s, %s] %s\n", __FILE__, __LINE__, test_name, r.profile.name, #c); } } while (0)

typedef struct {
	jc_profile profile;
	engine_sim sim;
	jc_engine e;
	jc_inputs in;
	jc_outputs out;
	uint32_t now;
	/* sensor faults, applied after the simulator */
	bool rpm_lost, egt_lost, rpm_zero, egt_nan;
	float rpm_noise;
	float peak_rpm, peak_egt;
	uint32_t random;
} rig;

static rig r;
static const jc_profile *base;

static float noise(void)
{
	r.random = r.random * 1664525u + 1013904223u;
	return (float)(r.random >> 16) / 32768.0f - 1.0f;
}

/* Must hold after every step of every test. */
static void check_safe(void)
{
	bool fueled_mode = r.e.mode == JC_RUN || (r.e.mode == JC_START && r.e.step >= JC_STEP_LIGHT);

	CHECK(r.out.fuel >= 0.0f && r.out.fuel <= 1.0f);
	CHECK(!r.out.fuel_valve || (fueled_mode && r.e.trip == JC_FAULT_NONE));
	CHECK(r.out.fuel_valve || (r.out.fuel == 0.0f && (!r.out.igniter || r.profile.preheat_s > 0.0f)));
	CHECK(!r.out.igniter || (r.e.mode == JC_START && r.e.step == JC_STEP_LIGHT) ||
	      (r.e.mode == JC_START && r.e.step == JC_STEP_ACCEL));
	CHECK(r.e.mode != JC_RUN || r.out.starter_rpm == 0.0f);
	CHECK(r.e.mode != JC_OFF || (r.out.starter_rpm == 0.0f && r.out.separator_rpm == 0.0f && !r.out.converter));
	CHECK(!r.out.converter || r.e.mode == JC_RUN);
}

static void tick(uint32_t ms)
{
	sim_step(&r.sim, &r.out, (float)ms / 1000.0f);
	sim_read(&r.sim, &r.in);
	if (r.in.rpm.value > r.peak_rpm) r.peak_rpm = r.in.rpm.value;
	if (r.in.egt.value > r.peak_egt) r.peak_egt = r.in.egt.value;
	r.in.rpm.value += r.rpm_noise * noise();
	if (r.in.rpm.value < 0.0f) r.in.rpm.value = 0.0f;
	if (r.rpm_zero) r.in.rpm.value = 0.0f;
	if (r.rpm_lost) r.in.rpm.valid = false;
	if (r.egt_lost) r.in.egt.valid = false;
	if (r.egt_nan) r.in.egt.value = NAN;
	r.now += ms;
	jc_step(&r.e, &r.in, r.now, &r.out);
	check_safe();
}

static void run(float seconds)
{
	int i, n = (int)(seconds * 100.0f + 0.5f);
	for (i = 0; i < n; i++)
		tick(10);
}

/* Runs until the mode is reached. Returns the seconds, or -1. */
static float until(jc_mode mode, float limit)
{
	int i, n = (int)(limit * 100.0f);
	for (i = 0; i < n; i++) {
		if (r.e.mode == mode)
			return (float)i / 100.0f;
		tick(10);
	}
	return -1.0f;
}

static void send(jc_command c)
{
	r.in.command = JC_CMD_NONE;
	tick(10);
	r.in.command = c;
	tick(10);
}

static void begin_at(const char *name, uint32_t start_ms)
{
	test_name = name;
	memset(&r, 0, sizeof r);
	r.random = 1;
	r.profile = *base;
	r.profile.confirmed = true;     /* for the simulator only */
	r.now = start_ms;
	r.in.link_ok = true;
	sim_init(&r.sim, &r.profile);
	jc_init(&r.e, &r.profile);
	run(0.1f);
}

static void begin(const char *name) { begin_at(name, 0); }

static void begin_running(const char *name)
{
	begin(name);
	send(JC_CMD_START);
	CHECK(until(JC_RUN, 60) > 0.0f);
	run(3);
}

static float rpm(void) { return r.sim.n * r.profile.max_rpm; }
static bool near_rpm(float target) { return fabsf(rpm() - target) < 0.01f * r.profile.max_rpm; }

/* The engine stopped for this reason, with the fuel off in the same step. */
static void expect_trip(jc_fault code, float within)
{
	CHECK(until(JC_COOL, within) >= 0.0f);
	CHECK(r.e.trip == code);
	CHECK(jc_fault_seen(&r.e, code));
	CHECK(!r.out.fuel_valve && r.out.fuel == 0.0f);
}

/* ------------------------------------------------------------ normal use */

static void test_full_run(void)
{
	begin("full run");
	CHECK(r.e.mode == JC_OFF);
	send(JC_CMD_START);
	CHECK(r.e.mode == JC_START && r.e.start_block == JC_READY);      /* F7 */
	CHECK(until(JC_RUN, 60) > 0.0f);
	run(5);
	CHECK(near_rpm(r.profile.idle_rpm));
	CHECK(r.out.converter == r.profile.has_generator);
	CHECK(r.peak_egt < r.profile.egt_trip);

	r.in.throttle = 1.0f;
	run(20);
	CHECK(near_rpm(r.profile.max_rpm));
	CHECK(r.peak_rpm < r.profile.overspeed_rpm);
	r.in.throttle = 0.5f;
	run(20);
	CHECK(near_rpm(0.5f * (r.profile.idle_rpm + r.profile.max_rpm)));
	r.in.throttle = 0.0f;
	run(20);
	CHECK(near_rpm(r.profile.idle_rpm));
	CHECK(r.e.mode == JC_RUN && r.e.trip == JC_FAULT_NONE && r.e.faults == 0);

	send(JC_CMD_STOP);
	CHECK(r.e.mode == JC_COOL && !r.out.fuel_valve);
	CHECK(until(JC_OFF, r.profile.cool_max_s + 1) > 0.0f);
	CHECK(r.e.trip == JC_FAULT_NONE);
}

static void test_throttle_jumps(void)
{
	int i;
	begin_running("throttle jumps");
	for (i = 0; i < 40; i++) {
		r.in.throttle = (float)((i * 7) % 11) / 10.0f;
		run(1.3f);
	}
	CHECK(r.e.mode == JC_RUN);
	CHECK(r.peak_rpm < r.profile.overspeed_rpm && r.peak_egt < r.profile.egt_trip);
}

static void test_noise(void)
{
	begin("noisy speed");
	r.rpm_noise = 0.003f * r.profile.max_rpm;
	send(JC_CMD_START);
	CHECK(until(JC_RUN, 60) > 0.0f);
	r.in.throttle = 1.0f;
	run(20);
	CHECK(r.e.mode == JC_RUN && near_rpm(r.profile.max_rpm));
}

static void test_step_rates(void)
{
	static const uint32_t rate[] = { 1, 2, 5, 10, 20, 50 };
	unsigned i, k;
	for (i = 0; i < sizeof rate / sizeof rate[0]; i++) {
		begin("step rates");
		send(JC_CMD_START);
		for (k = 0; k < 60000 / rate[i]; k++)
			tick(rate[i]);
		CHECK(r.e.mode == JC_RUN && near_rpm(r.profile.idle_rpm));
	}
}

static void test_clock_wrap(void)
{
	begin_at("clock wrap", 0xFFFFFFFFu - 9000u);    /* wraps during the start */
	send(JC_CMD_START);
	CHECK(until(JC_RUN, 60) > 0.0f);
	run(5);
	CHECK(r.e.trip == JC_FAULT_NONE);
}

static void test_dry_crank(void)
{
	begin("dry crank");
	send(JC_CMD_DRY_CRANK);
	CHECK(r.e.mode == JC_DRY_CRANK);
	run(5);
	CHECK(near_rpm(r.profile.dry_crank_rpm) && !r.out.fuel_valve);
	CHECK(until(JC_OFF, r.profile.dry_crank_s) > 0.0f);

	send(JC_CMD_DRY_CRANK);
	run(1);
	send(JC_CMD_STOP);
	CHECK(r.e.mode == JC_OFF && r.out.starter_rpm == 0.0f);
}

/* -------------------------------------------------------------- commands */

static void test_start_refused(void)
{
	begin("start refused");
	r.profile.confirmed = false;
	send(JC_CMD_START);
	CHECK(r.e.mode == JC_OFF && r.e.start_block == JC_BLOCK_UNCONFIRMED);
	CHECK(jc_fault_seen(&r.e, JC_FAULT_COMMAND_REJECTED));
	send(JC_CMD_DRY_CRANK);                       /* cranking stays possible */
	CHECK(r.e.mode == JC_DRY_CRANK);

	begin("start refused: hot");
	r.sim.egt = 300;
	send(JC_CMD_START);
	CHECK(r.e.mode == JC_OFF && r.e.start_block == JC_BLOCK_HOT);

	begin("start refused: turning");
	r.sim.n = 1.2f * r.profile.starter_cutoff_rpm / r.profile.max_rpm;
	jc_init(&r.e, &r.profile);
	tick(10);
	send(JC_CMD_START);
	CHECK(r.e.mode == JC_OFF && r.e.start_block == JC_BLOCK_SPEED);

	begin("start refused: signals");
	r.rpm_lost = true;
	send(JC_CMD_START);
	CHECK(r.e.start_block == JC_BLOCK_SPEED_SIGNAL);
	r.rpm_lost = false;
	r.egt_nan = true;
	send(JC_CMD_START);
	CHECK(r.e.start_block == JC_BLOCK_EGT_SIGNAL);

	begin("start refused: drive");
	r.in.pump_fault = true;
	send(JC_CMD_START);
	CHECK(r.e.start_block == JC_BLOCK_DRIVE && r.e.mode == JC_OFF);

	begin("start refused: battery");
	r.profile.start_battery_min_v = 29;           /* the simulator has 28 V */
	send(JC_CMD_START);
	CHECK(r.e.start_block == JC_BLOCK_BATTERY && r.e.mode == JC_OFF);
}

static void test_start_held_at_power_up(void)
{
	begin("start held at power-up");
	jc_init(&r.e, &r.profile);
	r.in.command = JC_CMD_START;
	run(5);
	CHECK(r.e.mode == JC_OFF);
}

static void test_no_restart_by_itself(void)
{
	begin("no restart while START is held");
	r.sim.no_light = true;
	send(JC_CMD_START);                           /* stays at START */
	CHECK(until(JC_COOL, 60) > 0.0f);
	CHECK(until(JC_OFF, 100) > 0.0f);
	r.sim.no_light = false;
	run(20);
	CHECK(r.e.mode == JC_OFF);

	send(JC_CMD_START);                           /* fault not cleared yet */
	CHECK(r.e.mode == JC_OFF && r.e.start_block == JC_BLOCK_FAULT);
	send(JC_CMD_STOP);
	CHECK(r.e.trip == JC_FAULT_NONE && r.e.faults == 0);
	send(JC_CMD_START);
	CHECK(until(JC_RUN, 60) > 0.0f);
}

static void test_stop_any_time(void)
{
	float t;
	for (t = 0.0f; t < 25.0f; t += 0.5f) {
		begin("stop at any time");
		send(JC_CMD_START);
		run(t);
		r.in.command = JC_CMD_STOP;
		tick(10);
		/* An engine that is still cold and slow needs no cooling. */
		CHECK(r.e.mode == JC_COOL || (r.e.mode == JC_OFF && !r.sim.lit));
		CHECK(!r.out.fuel_valve && !r.out.igniter);
		CHECK(until(JC_OFF, r.profile.cool_max_s + 1) >= 0.0f);
	}
}

/* ---------------------------------------------------------- failed starts */

static void test_no_light(void)
{
	begin("no light");
	r.sim.no_light = true;
	send(JC_CMD_START);
	expect_trip(JC_FAULT_START_TIMEOUT, 60);
	run(1);
	CHECK(r.e.mode == JC_COOL);
	run(3);
	CHECK(r.out.starter_rpm > 0.0f || rpm() > r.profile.cool_rpm);   /* blows the fuel out */
	CHECK(r.e.mode == JC_COOL);
}

static void test_warm_engine_is_not_a_light(void)
{
	begin("warm engine is not a light");
	r.profile.light_egt = 101;
	r.sim.egt = 99;
	r.sim.no_light = true;
	send(JC_CMD_START);
	CHECK(r.e.mode == JC_START);
	run(0.1f);
	r.sim.egt = 110;
	expect_trip(JC_FAULT_START_TIMEOUT, 60);
}

static void test_dead_starter(void)
{
	begin("dead starter");
	r.sim.starter_dead = true;
	send(JC_CMD_START);
	expect_trip(JC_FAULT_STARTER_GENERATOR, 60);
	run(1);
	CHECK(r.out.starter_rpm == 0.0f);             /* not driven again */
}

static void test_hung_start(void)
{
	begin("hung start");
	r.profile.fuel[1].max_fuel = r.profile.fuel[0].max_fuel = 0.11f;
	r.profile.fuel[2].max_fuel = 0.07f;
	r.profile.fuel[3].max_fuel = 0.15f;
	send(JC_CMD_START);
	expect_trip(JC_FAULT_START_TIMEOUT, 90);
}

static void test_hot_start(void)
{
	begin("hot start");
	r.sim.extra_heat = 900;
	send(JC_CMD_START);
	expect_trip(JC_FAULT_OVERTEMP, 60);
}

/* ------------------------------------------------------ faults while running */

static void test_overspeed(void)
{
	begin_running("overspeed");
	r.in.throttle = 1.0f;
	run(15);
	r.sim.pump_stuck = true;
	expect_trip(JC_FAULT_OVERSPEED, 10);
	CHECK(r.peak_rpm < 1.05f * r.profile.overspeed_rpm);
	run(1);
	CHECK(!r.sim.lit);
}

static void test_speed_signal(void)
{
	float fuel;

	begin_running("speed signal lost");
	r.rpm_lost = true;
	expect_trip(JC_FAULT_SPEED_SIGNAL, 0.5f);

	/* A broken wire that reads 0 must not make the governor add fuel. */
	begin_running("speed signal drops to 0");
	fuel = r.out.fuel;
	r.rpm_zero = true;
	tick(10);
	CHECK(r.out.fuel <= fuel + 1e-6f);
	expect_trip(JC_FAULT_SPEED_SIGNAL, 0.5f);

	begin_running("short dropout");
	r.in.throttle = 1.0f;
	run(2);
	fuel = r.out.fuel;
	r.rpm_lost = true;
	run(0.1f);
	CHECK(r.out.fuel == fuel);                    /* held, not guessed */
	r.rpm_lost = false;
	run(2);
	CHECK(r.e.mode == JC_RUN && r.e.trip == JC_FAULT_NONE);
}

static void test_egt_signal(void)
{
	begin_running("EGT lost");
	r.egt_lost = true;
	expect_trip(JC_FAULT_EGT_SIGNAL, 0.5f);
	begin_running("EGT not a number");
	r.egt_nan = true;
	expect_trip(JC_FAULT_EGT_SIGNAL, 0.5f);
}

static void test_overtemp(void)
{
	begin_running("fuel is reduced at the EGT limit");
	r.in.throttle = 1.0f;
	run(15);
	r.sim.extra_heat = 120;
	run(20);
	CHECK(r.e.mode == JC_RUN);
	CHECK(r.sim.egt < r.profile.egt_limit_run + 10.0f);
	CHECK(rpm() < 0.99f * r.profile.max_rpm);
	r.sim.extra_heat = 0;                         /* back to full speed, no windup */
	r.peak_rpm = 0;
	run(20);
	CHECK(near_rpm(r.profile.max_rpm) && r.peak_rpm < r.profile.overspeed_rpm);

	begin_running("overtemperature");
	r.sim.extra_heat = 900;
	expect_trip(JC_FAULT_OVERTEMP, 10);
}

static void test_flameout(void)
{
	begin_running("flameout");
	r.sim.flame_out = true;
	expect_trip(JC_FAULT_UNDERSPEED, 20);

	/* Each of the two signs is enough: speed low, or temperature low. */
	begin_running("underspeed with a hot engine");
	r.profile.flameout_egt = 1;
	r.sim.flame_out = true;
	expect_trip(JC_FAULT_UNDERSPEED, 20);
	begin_running("cold engine at speed");
	r.profile.underspeed_rpm = 1;
	r.sim.flame_out = true;
	expect_trip(JC_FAULT_UNDERSPEED, 20);
}

static void test_drives(void)
{
	begin_running("fuel pump fault");
	r.in.pump_fault = true;
	expect_trip(JC_FAULT_FUEL_PUMP, 0.1f);
	begin_running("fault of the unused starter");
	r.in.starter_fault = true;
	run(1);
	CHECK(r.e.mode == JC_RUN);
}

static void test_link(void)
{
	begin_running("link lost");
	r.in.throttle = 1.0f;
	run(15);
	r.in.link_ok = false;
	run(15);
	CHECK(r.e.mode == JC_RUN && near_rpm(r.profile.idle_rpm));
	CHECK(jc_fault_seen(&r.e, JC_FAULT_LINK_LOST));
	r.in.link_ok = true;
	r.in.throttle = NAN;
	run(5);
	CHECK(near_rpm(r.profile.idle_rpm));
}

static void test_stall(void)
{
	begin_running("control loop stalled");
	tick(JC_MAX_STEP_MS + 50);
	CHECK(r.e.trip == JC_FAULT_LOOP_STALL && !r.out.fuel_valve);
}

/* ------------------------------------------- separator, oil and generator */

static void test_oil(void)
{
	begin("separator dead at start");
	r.sim.separator_dead = true;
	send(JC_CMD_START);
	expect_trip(JC_FAULT_SEPARATOR, 20);
	CHECK(r.peak_rpm < 1.0f);

	begin("no oil pressure at start");
	r.sim.oil_dead = true;
	send(JC_CMD_START);
	expect_trip(JC_FAULT_OIL_PRESSURE, 20);
	CHECK(r.peak_rpm < 1.0f);

	begin_running("oil pressure lost");
	r.sim.oil_dead = true;
	expect_trip(JC_FAULT_OIL_PRESSURE, 2);
	while (r.e.mode == JC_COOL) {                 /* no cranking without oil */
		r.sim.egt = 300;
		tick(10);
		CHECK(r.out.starter_rpm == 0.0f);
	}

	begin_running("separator lost");
	r.sim.separator_dead = true;
	r.profile.has_oil_switch = false;
	expect_trip(JC_FAULT_SEPARATOR, 5);
}

static void test_generator(void)
{
	begin("generator dead");
	r.sim.generator_dead = true;
	send(JC_CMD_START);
	expect_trip(JC_FAULT_STARTER_GENERATOR, 60);

	begin("generator voltage too high at idle");
	r.profile.gen_idle_max_v = 41;
	r.profile.gen_min_v = 30;
	send(JC_CMD_START);
	expect_trip(JC_FAULT_STARTER_GENERATOR, 60);

	begin_running("generator voltage too high");
	r.profile.gen_trip_v = 71;
	r.in.throttle = 1.0f;
	expect_trip(JC_FAULT_STARTER_GENERATOR, 20);
}

/* ------------------------------------------------ profiles, CAN, random */

static void expect_bad_profile(jc_profile p)
{
	jc_engine e;
	jc_inputs in;
	jc_outputs out;
	int i;

	CHECK(jc_profile_error(&p) != NULL);
	memset(&in, 0, sizeof in);
	jc_init(&e, &p);
	for (i = 0; i < 10; i++) {
		in.command = i % 2 ? JC_CMD_START : JC_CMD_DRY_CRANK;
		jc_step(&e, &in, (uint32_t)i * 10u, &out);
		CHECK(e.mode == JC_OFF && !out.fuel_valve && out.starter_rpm == 0.0f);
	}
	CHECK(jc_fault_seen(&e, JC_FAULT_PROFILE));
}

static void start_engine(void)
{
	send(JC_CMD_START);
	CHECK(until(JC_RUN, 90) >= 0.0f);
	run(3);
}

static void test_preheat(void)
{
	int i, heat = 0;
	begin("preheat");
	r.profile.preheat_s = 4;
	send(JC_CMD_START);
	for (i = 0; i < 9000 && r.e.mode == JC_START; i++) {
		tick(10);
		if (r.out.igniter && !r.out.fuel_valve) {
			heat++;
			CHECK(r.out.fuel == 0.0f && r.out.starter_rpm > 0.0f);
		}
	}
	CHECK(heat >= 398 && heat <= 402);
	CHECK(r.e.mode == JC_RUN);
	begin("preheat, no light");
	r.profile.preheat_s = 4; r.sim.no_light = true;
	send(JC_CMD_START);
	until(JC_COOL, 90);
	CHECK(r.e.trip == JC_FAULT_START_TIMEOUT);
}

static void test_avoid(void)
{
	const float idle = base->idle_rpm, span = base->max_rpm - idle;
	int i, inside;
	float t;

	begin("avoid bands");
	r.profile.avoid[0].low = idle + 0.30f * span; r.profile.avoid[0].high = idle + 0.42f * span;
	r.profile.avoid[1].low = idle - 100; r.profile.avoid[1].high = idle + 0.08f * span;
	r.profile.avoid[2].low = idle + 0.95f * span; r.profile.avoid[2].high = r.profile.max_rpm + 500;
	r.profile.avoid_dwell_s = 3;
	CHECK(jc_profile_error(&r.profile) == 0);
	start_engine();
	run(5);
	CHECK(fabsf(r.in.rpm.value - r.profile.avoid[1].high) < 0.02f * span);     /* idle moved up */
	for (i = 0; i <= 100; i++) {        /* slowly up and down: never held inside */
		r.in.throttle = (float)(i <= 50 ? i : 100 - i) / 50.0f;
		run(4);
		t = r.in.rpm.value;
		inside = t > r.profile.avoid[0].low + 0.015f * span && t < r.profile.avoid[0].high - 0.015f * span;
		CHECK(!inside);
		CHECK(t > r.profile.avoid[1].high - 0.02f * span && t < r.profile.avoid[2].low + 0.02f * span);
	}
	CHECK(!jc_fault_seen(&r.e, JC_FAULT_AVOID_BAND));
	/* small movements of the stick around the middle do not make it jump to and fro */
	r.in.throttle = 0.30f; run(5); r.in.throttle = 0.345f; run(5);
	t = r.in.rpm.value;
	for (i = 0; i < 20; i++) { r.in.throttle = i & 1 ? 0.34f : 0.37f; run(1); CHECK(fabsf(r.in.rpm.value - t) < 0.02f * span); }

	/* a survey may look inside */
	r.in.hold_rpm = idle + 0.36f * span; run(6);
	CHECK(fabsf(r.in.rpm.value - r.in.hold_rpm) < 0.01f * span);
	r.in.hold_rpm = 0;

	/* Too hot to get through the band: back below it, and there it stays */
	begin("avoid band, stuck");
	r.profile.avoid[0].low = idle + 0.30f * span; r.profile.avoid[0].high = idle + 0.60f * span;
	r.profile.avoid_dwell_s = 3;
	start_engine();
	r.in.throttle = 0.2f; run(5);
	for (i = 0; i < 100 && !jc_fault_seen(&r.e, JC_FAULT_AVOID_BAND); i++) {
		r.in.throttle = 0.9f;
		/* the temperature that belongs to the middle of the band becomes the limit */
		if (r.sim.n * r.profile.max_rpm > idle + 0.45f * span && r.profile.egt_limit_run == base->egt_limit_run) {
			float n = (idle + 0.45f * span) / r.profile.max_rpm;
			r.profile.egt_limit_run = 15 + 900 * (0.04f + 0.76f * n * n) / (0.15f + 0.85f * n);
		}
		run(0.2f);
	}
	CHECK(jc_fault_seen(&r.e, JC_FAULT_AVOID_BAND));
	r.profile.egt_limit_run = base->egt_limit_run;
	run(15);
	CHECK(r.e.mode == JC_RUN && fabsf(r.in.rpm.value - r.profile.avoid[0].low) < 0.03f * span);
	r.in.throttle = 0.8f; run(12);
	CHECK(fabsf(r.in.rpm.value - (idle + 0.8f * span)) < 0.03f * span);
}

static void test_vibration(void)
{
	int action;
	for (action = 0; action < 4; action++) {
		begin("vibration");
		r.profile.vibration_action = (jc_vibration_action)action;
		start_engine();
		r.in.throttle = 0.7f; run(8);
		r.in.vibration = 1; run(1);
		CHECK(r.e.mode == JC_RUN && jc_fault_seen(&r.e, JC_FAULT_VIBRATION_WARNING) == (action > 0));
		r.in.vibration = 2; tick(10);
		CHECK((r.e.mode == JC_COOL) == (action == JC_VIBE_STOP));
		CHECK((r.e.trip == JC_FAULT_VIBRATION) == (action == JC_VIBE_STOP));
		run(10);
		if (action == JC_VIBE_IDLE)
			CHECK(fabsf(r.in.rpm.value - base->idle_rpm) < 0.03f * base->max_rpm);
		else if (action < JC_VIBE_IDLE)
			CHECK(r.in.rpm.value > 1.2f * base->idle_rpm);
	}
}

/* 3000 m and higher: the table of sea level is too rich, the corrected one fits */
static void test_air(void)
{
	float hot[2];
	int k;
	for (k = 0; k < 2; k++) {
		begin("thin air");
		r.sim.air = 0.6f;
		r.profile.air_gain = (float)k;
		run(0.1f);
		CHECK(fabsf(r.e.air_fuel - (k ? 0.6f : 1.0f)) < 0.001f);
		send(JC_CMD_START);
		until(JC_RUN, 120);
		hot[k] = r.peak_egt;
		if (k) {
			CHECK(r.e.mode == JC_RUN);
			r.in.throttle = 1; run(15);
			CHECK(fabsf(r.in.rpm.value - base->max_rpm) < 0.02f * base->max_rpm);
			CHECK(r.peak_egt < base->egt_trip);
			r.in.throttle = 0; run(15);
			CHECK(r.e.mode == JC_RUN);
		}
	}
	CHECK(hot[1] < hot[0]);
	begin("air sensor lost");
	r.profile.air_gain = 1; r.sim.air = 0.8f; run(0.1f);
	for (k = 0; k < 50; k++) {
		sim_read(&r.sim, &r.in);
		r.in.air_pa.valid = k & 1; r.in.air_pa.value = k & 1 ? NAN : 101325.0f;
		r.now += 10; jc_step(&r.e, &r.in, r.now, &r.out);
		CHECK(fabsf(r.e.air_fuel - 0.8f) < 0.001f);
	}
}

static void test_tuning_inputs(void)
{
	float before;
	begin("tuning inputs");
	start_engine();
	r.in.hold_rpm = base->idle_rpm + 0.5f * (base->max_rpm - base->idle_rpm);
	run(10);
	CHECK(fabsf(r.in.rpm.value - r.in.hold_rpm) < 0.01f * base->max_rpm);
	before = r.in.rpm.value;
	r.in.fuel_offset = 0.02f; run(0.4f);
	CHECK(r.in.rpm.value > before);
	r.in.fuel_offset = 5.0f; tick(10); r.in.fuel_offset = NAN; tick(10);     /* nonsense is ignored */
	CHECK(r.out.fuel < 0.9f);
	r.in.fuel_offset = 0;
	r.in.hold_rpm = 10 * base->max_rpm; r.in.throttle = 0; run(10);
	CHECK(fabsf(r.in.rpm.value - base->idle_rpm) < 0.02f * base->max_rpm);
	r.in.hold_rpm = base->max_rpm; run(2);
	r.in.link_ok = false; run(12);           /* the page is closed: back to idle */
	CHECK(fabsf(r.in.rpm.value - base->idle_rpm) < 0.02f * base->max_rpm);
}

static void test_profiles(void)
{
	jc_profile p;

	begin("profiles");
	CHECK(jc_profile_error(base) == NULL);
	CHECK(!base->confirmed);                      /* until checked with the manual */
	CHECK(jc_profile_error(NULL) != NULL);
	p = *base; p.overspeed_rpm = p.max_rpm - 1; expect_bad_profile(p);
	p = *base; p.egt_trip = NAN; expect_bad_profile(p);
	p = *base; p.idle_rpm = 0; expect_bad_profile(p);
	p = *base; p.overspeed_s = 5; expect_bad_profile(p);
	p = *base; p.fuel[2].rpm = p.fuel[1].rpm; expect_bad_profile(p);
	p = *base; p.fuel[5].max_fuel = 1.2f; expect_bad_profile(p);
	memset(&p, 0, sizeof p); expect_bad_profile(p);
}

static void test_fault_frame(void)
{
	uint8_t d[8];

	begin("fault frame");
	CHECK(jc_fault_frame(JC_FAULT_OVERTEMP, 5, 9, d) == 6);
	CHECK(d[0] == 5 && d[1] == 7 && d[2] == 0 && d[3] == 9 && d[4] == 0 && d[5] == 22);   /* F17 */
}

static float random_value(void)
{
	static const float odd[] = { NAN, INFINITY, -INFINITY, -1, 0, 1e30f, 100, 30000, 61000, 700 };
	return odd[(unsigned)(noise() * 5.0f + 5.0f) % 10u];
}

/* Random commands and faults. check_safe() must hold in every step. */
static void test_random(void)
{
	int round, i;
	int reached_run = 0;

	for (round = 0; round < 300; round++) {
		bool wild = round % 3 == 0;
		begin("random");
		r.random = (uint32_t)round * 7919u + 1u;
		send(JC_CMD_START);
		for (i = 0; i < 4000; i++) {
			if (noise() > 0.998f)
				r.in.command = (jc_command)((unsigned)(noise() * 3.0f + 3.0f) % 5u);
			if (noise() > 0.98f)
				r.in.throttle = wild ? random_value() : noise();
			if (noise() > 0.999f) r.rpm_lost = !r.rpm_lost;
			if (noise() > 0.999f) r.egt_lost = !r.egt_lost;
			if (noise() > 0.9995f) r.sim.oil_dead = !r.sim.oil_dead;
			if (noise() > 0.9995f) r.sim.flame_out = !r.sim.flame_out;
			if (noise() > 0.9995f) r.in.pump_fault = !r.in.pump_fault;
			if (noise() > 0.9995f) r.in.starter_fault = !r.in.starter_fault;
			tick(10);
			if (r.e.mode == JC_RUN)
				reached_run++;
			if (wild && noise() > 0.9f) {
				r.in.rpm.value = random_value();
				r.in.egt.value = random_value();
				r.in.bus_v.value = random_value();
				r.now += 10;
				jc_step(&r.e, &r.in, r.now, &r.out);
				check_safe();
			}
		}
	}
	CHECK(reached_run > 1000);     /* else the test shows nothing */
}

int main(void)
{
	const jc_profile *const profiles[] = { &jc_profile_tj100, &jc_profile_small };
	int i;

	for (i = 0; i < 2; i++) {
		base = profiles[i];
		test_full_run();
		test_throttle_jumps();
		test_noise();
		test_step_rates();
		test_clock_wrap();
		test_dry_crank();
		test_start_refused();
		test_start_held_at_power_up();
		test_no_restart_by_itself();
		test_stop_any_time();
		test_no_light();
		test_warm_engine_is_not_a_light();
		test_dead_starter();
		test_hung_start();
		test_hot_start();
		test_overspeed();
		test_speed_signal();
		test_egt_signal();
		test_overtemp();
		test_flameout();
		test_drives();
		test_link();
		test_stall();
		if (base->has_separator)
			test_oil();
		if (base->has_generator)
			test_generator();
		test_preheat();
		test_avoid();
		test_vibration();
		test_air();
		test_tuning_inputs();
		test_profiles();
		test_fault_frame();
		test_random();
	}
	printf("%d checks, %d failures\n", checks, failures);
	return failures ? 1 : 0;
}
