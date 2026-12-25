/* The whole ECU program with a simulated engine, operated over the station link. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ecu_app.h"
#include "sim/ecu_sim.h"

static int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)
#define NEAR(a, b, tol) do { double a_ = (a), b_ = (b); checks++; if (!(fabs(a_ - b_) <= (tol))) { failures++; \
	printf("%s:%d: %s = %g, expected %g\n", __FILE__, __LINE__, #a, a_, b_); } } while (0)

static ecu_app a;
static ecu_sim s;
static ecu_measure m;
static ecu_drive d;
static uint32_t now;
static float throttle;
static bool connected, vibrate;

static uint8_t eeprom[32768];
static bool er(void *c, uint32_t at, uint8_t *p, uint32_t n) { (void)c; memcpy(p, eeprom + at, n); return at + n <= sizeof eeprom; }
static bool ew(void *c, uint32_t at, const uint8_t *p, uint32_t n) { (void)c; memcpy(eeprom + at, p, n); return at + n <= sizeof eeprom; }

/* what the station has received */
static jl_link link;
static int monitored, params_seen, signals_seen, telemetry, acks, last_ack, last_result, maps, scopes, tunes, texts, blob_total;
static char last_text[200], pending[200];
static int state_flags, ups, up_state, up_flags, up_result;
static uint32_t up_got, up_size;
static char up_text[1100];
static uint8_t blob[4096];
static uint32_t set_hash;
static int can_frames; static uint32_t can_id[4096]; static uint8_t can_data[4096][8];
static uint8_t serial[20000]; static uint32_t serial_n;

static bool to_station(void *c, const uint8_t *p, uint32_t n)
{
	(void)c;
	while (n--)
		if (jl_link_byte(&link, *p++)) {
			const uint8_t *q = jl_link_data(&link);
			switch (jl_link_type(&link)) {
			case 2: params_seen++; set_hash += jl_param_hash((const char *)q + 20); break;
			case 4: signals_seen++; break;
			case 5: telemetry++; CHECK(jl_link_len(&link) == 12 + 4 * JL_S_COUNT); break;
			case 6: texts++; snprintf(last_text, sizeof last_text, "%s", (const char *)q + 1); break;
			case 7: maps++; break;
			case 8: tunes++; break;
			case 9: memcpy(blob + (q[0] | q[1] << 8), q + 4, jl_link_len(&link) - 4); blob_total = q[2] | q[3] << 8; break;
			case 10: acks++; last_ack = q[0]; last_result = q[1]; break;
			case 14: monitored++; CHECK(jl_link_len(&link) > 10); break;
			case 11: scopes++; CHECK(jl_link_len(&link) == 484); break;
			case 15:
				ups++; up_state = q[0]; up_flags = q[1]; up_result = q[2]; memcpy(&up_got, q + 3, 4); memcpy(&up_size, q + 7, 4);
				if (jl_link_len(&link) > 11) {
					const char *v = (const char *)q + 11, *o = v + strlen(v) + 1;
					snprintf(up_text, sizeof up_text, "%s|%s|%s", v, o, o + strlen(o) + 1);
				}
				break;
			case 13: state_flags = q[0]; snprintf(pending, sizeof pending, "%s", (const char *)q + 1); break;
			default: break;
			}
		}
	return true;
}
/* The bus as on the board: 128 messages wait, and it takes few per step because it is slow. 0: endless */
static struct { uint8_t n, d[8]; } wait_can[128];
static uint32_t wait_in, wait_out;
static float bus_rate, bus_room;
static uint32_t can_room(void *c) { (void)c; return bus_rate > 0 ? 128u - (wait_in - wait_out) : 128u; }
static void bus_step(void)
{
	bus_room += bus_rate;
	for (; bus_room >= 1; bus_room -= 1)
		if (wait_out != wait_in) { to_station(0, wait_can[wait_out % 128].d, wait_can[wait_out % 128].n); wait_out++; }
}
static bool to_can(void *c, uint32_t id, bool e, const uint8_t *p, uint8_t n)
{
	(void)c;
	CHECK(n <= 8);
	if (e && id == ECU_CAN_TO_STATION && bus_rate > 0) {
		if (wait_in - wait_out >= 128u) return false;
		wait_can[wait_in % 128].n = n; memcpy(wait_can[wait_in++ % 128].d, p, n);
		return true;
	}
	if (e && id == ECU_CAN_TO_STATION) { to_station(0, p, n); return true; }
	if (can_frames < 4096) { can_id[can_frames] = id; memcpy(can_data[can_frames++], p, n); }
	return true;
}
static bool to_serial(void *c, const uint8_t *p, uint32_t n)
{
	(void)c;
	if (serial_n + n <= sizeof serial) { memcpy(serial + serial_n, p, n); serial_n += n; }
	return true;
}

static bool over_can;
static void tell(uint8_t type, const void *p, uint32_t n)
{
	uint8_t f[JL_LINK_MAX + JL_LINK_EXTRA];
	uint32_t i, len = jl_link_build(f, type, 0, p, n);
	if (over_can)
		for (i = 0; i < len; i += 8) ecu_can_rx(&a, ECU_CAN_FROM_STATION, true, f + i, (uint8_t)(len - i < 8 ? len - i : 8));
	else
		ecu_station_rx(&a, f, len);
}
static void control(int command)
{
	uint8_t q[5]; q[0] = (uint8_t)command; memcpy(q + 1, &throttle, 4);
	tell(0x86, q, 5);
}
static void act(int what, float x, float y)
{
	uint8_t q[9]; q[0] = (uint8_t)what; memcpy(q + 1, &x, 4); memcpy(q + 5, &y, 4);
	acks = 0; tell(0x88, q, 9);
	CHECK(acks == 1 && last_ack == what);
}

static void run(double seconds)
{
	int i, n = (int)(seconds * 100 + 0.5);
	for (i = 0; i < n; i++) {
		ecu_sim_step(&s, &a.active, &d, 0.01f, &m);
		if (vibrate) {
			float g[80][3];
			ecu_sim_acceleration(&s, &a.active, g, 80);
			ecu_acceleration(&a, (const float (*)[3])g, 80, m.rpm.value);
		}
		now += 10;
		if (connected && now % 200 == 0) control(0);
		ecu_step(&a, &m, now, &d);
		if (bus_rate > 0) bus_step();
		CHECK(!d.fuel_valve || (a.engine.trip == JC_FAULT_NONE && a.engine.mode != JC_COOL) );
		CHECK(!(d.fuel_valve && d.motor_rpm[1] > 0 && a.engine.mode == JC_OFF));
	}
}
static bool until(jc_mode x, double seconds)
{
	double t;
	for (t = 0; t < seconds && a.engine.mode != x; t += 0.1) run(0.1);
	return a.engine.mode == x;
}

static ecu_io io;
static void power_on(void)
{
	memset(&link, 0, sizeof link); memset(&d, 0, sizeof d);
	io.station = to_station; io.can = to_can; io.can_room = can_room; io.serial = to_serial; io.store.read = er; io.store.write = ew;
	now += 5000;
	a.now_ms = now;
	ecu_init(&a, &io);
	a.now_ms = now;
	throttle = 0; connected = true; vibrate = false;
	tell(0x81, "", 0);
	run(0.3);
}
static void fresh(void)
{
	memset(eeprom, 0xFF, sizeof eeprom);
	ecu_sim_init(&s);
	power_on();
	CHECK(ecu_set(&a, "engine.confirmed", 1) == JL_PARAM_OK);
}
static void start(void)
{
	CHECK(!(state_flags & 64));
	run(0.1); control(JC_CMD_START);
	run(0.1); CHECK(state_flags & 64);       /* the ESP32 must not restart now */
	CHECK(until(JC_RUN, 60)); run(4);
}

static void test_table(void)
{
	uint8_t all[4] = { 0, 0, 0xFF, 0x7F };
	int i, n;
	fresh();
	CHECK(jl_param_table_error(ecu_params(&a), ecu_param_count()) == 0);
	if (jl_param_table_error(ecu_params(&a), ecu_param_count())) printf("%s\n", jl_param_table_error(ecu_params(&a), ecu_param_count()));
	CHECK(a.pending_error == 0);
	if (a.pending_error) printf("%s\n", a.pending_error);
	params_seen = signals_seen = 0;
	tell(0x82, all, 4); tell(0x84, "", 0);
	run(3);
	CHECK(params_seen == ecu_param_count() && signals_seen == JL_S_COUNT);
	printf("%d settings, %d signals\n", ecu_param_count(), JL_S_COUNT);
	CHECK(telemetry > 50);
	n = 0;
	for (i = 0; i < ecu_param_count(); i++) n += 8;
	CHECK(n < 4096 - 32);                    /* fits into its place of the EEPROM */
}

static void test_run(void)
{
	fresh(); start();
	NEAR(m.rpm.value, 45000, 800);
	throttle = 1; run(15); NEAR(m.rpm.value, 150000, 1500);
	CHECK(a.sig[JL_S_FUEL_FLOW] > 200 && a.sig[JL_S_RUN_SECONDS] > 10 && a.sig[JL_S_STARTS] == 1);
	CHECK(ecu_set(&a, "engine.idle_rpm", 50000) == JL_PARAM_LOCKED);
	CHECK(ecu_set(&a, "governor.kp_speed", 2.5f) == JL_PARAM_OK && a.active.engine.kp_speed == 2.5f);
	CHECK(!ecu_save(&a));
	connected = false; run(25); NEAR(m.rpm.value, 45000, 1500);      /* browser closed: idle */
	connected = true; control(JC_CMD_STOP); run(0.1);
	CHECK(a.engine.mode == JC_COOL && !d.fuel_valve && d.motor_rpm[1] == 0);
	CHECK(until(JC_OFF, 100));
	CHECK(ecu_set(&a, "engine.idle_rpm", 50000) == JL_PARAM_OK && ecu_save(&a));
	power_on();
	CHECK(a.active.engine.idle_rpm == 50000 && a.active.engine.kp_speed == 2.5f && a.starts == 1 && a.total_h > 0.003f);
	CHECK(a.engine.mode == JC_OFF);
}

/* A board that says which settings its outputs can do, and one that must not start */
static const char *locked;
static const char *lock(void *c) { (void)c; return locked; }
static const char *wrong;
static const char *check_all(void *c, const ecu_settings *q) { (void)c; (void)q; return wrong; }
static const char *no_test(void *c, int test) { (void)c; return test == ECU_TEST_CONVERTER ? "not here" : 0; }
static bool board(void *c, int motor, const ecu_settings *q, jl_motor_board *b)
{
	(void)c;
	if (q->motor_pwm_khz[motor] > 70.0f)
		return false;
	b->has_phase_v = motor == 0;
	return true;
}
static void test_board(void)
{
	io.board = board; io.start_lock = lock;
	fresh();
	CHECK(!a.pending_error);
	CHECK(ecu_set(&a, "pump.rpm_max", 15000) == JL_PARAM_OK && ecu_set(&a, "pump.mode", 1) == JL_PARAM_OK);
	CHECK(a.pending_error && strstr(a.pending_error, "phase voltages") && a.active.motor[1].mode == (float)JL_MODE_FOC);
	CHECK(strstr(ecu_test_error(&a, ECU_TEST_PUMP), "settings"));       /* it would run with the old ones */
	CHECK(ecu_set(&a, "pump.mode", 0) == JL_PARAM_OK && !a.pending_error);
	CHECK(ecu_set(&a, "pump.pwm_khz", 75) == JL_PARAM_OK && a.pending_error && strstr(a.pending_error, "hardware"));
	CHECK(ecu_set(&a, "pump.pwm_khz", 40) == JL_PARAM_OK && !a.pending_error);

	io.check = check_all; fresh();               /* the whole board */
	wrong = "test";
	CHECK(ecu_set(&a, "power.out_v", 26) == JL_PARAM_OK && a.pending_error == wrong && a.active.out_v == 28);
	wrong = 0;
	CHECK(ecu_set(&a, "power.out_v", 27) == JL_PARAM_OK && !a.pending_error && a.active.out_v == 27);
	io.check = 0;
	{                                            /* standards and tests of another board */
		static const ecu_standard own[] = { { "pump.pwm_khz", 25 }, { "pump.i_max", 12 }, { 0, 0 } };
		io.standards = own; io.test_lock = no_test; fresh();
		CHECK(a.active.motor_pwm_khz[1] == 25 && a.active.motor[1].i_max == 12 && a.active.motor_pwm_khz[2] == 40);
		CHECK(!strcmp(ecu_test_error(&a, ECU_TEST_CONVERTER), "not here") && !ecu_test_error(&a, ECU_TEST_PUMP));
		io.standards = 0; io.test_lock = 0;
	}
	fresh();
	CHECK(a.active.motor_pwm_khz[1] == 40 && a.active.motor[1].i_max == 15);

	locked = "start refused: test";
	control(JC_CMD_START); run(1);
	CHECK(a.engine.mode == JC_OFF && !strcmp(last_text, locked) && !d.fuel_valve && d.motor_rpm[0] <= 0);
	locked = 0;
	run(0.3);
	start();
	locked = "too late";                         /* does not stop an engine that runs */
	run(2);
	CHECK(a.engine.mode == JC_RUN);
	locked = 0;
	CHECK(ecu_serial_baud(&a) == 0 || (int)a.active.serial_protocol != ECU_SERIAL_OFF);
	io.board = 0; io.start_lock = 0;
	fresh();
	CHECK(ecu_set(&a, "comm.serial", ECU_SERIAL_MAVLINK) == JL_PARAM_OK && ecu_serial_baud(&a) == 57600);
	CHECK(ecu_set(&a, "comm.serial_baud", 115200) == JL_PARAM_OK && ecu_serial_baud(&a) == 115200);
	CHECK(ecu_set(&a, "comm.serial", ECU_SERIAL_SWIWIN) == JL_PARAM_OK && ecu_set(&a, "comm.serial_baud", 0) == JL_PARAM_OK);
	run(0.1);
	CHECK(ecu_serial_baud(&a) == 9600);
	CHECK(ecu_set(&a, "comm.serial", ECU_SERIAL_OFF) == JL_PARAM_OK && ecu_serial_baud(&a) == 0);
}

static void test_bad_settings(void)
{
	int i_old;
	fresh();
	CHECK(ecu_set(&a, "engine.idle_rpm", 200000) == JL_PARAM_OK);        /* above the maximum: kept, but not used */
	CHECK(a.pending_error != 0 && a.active.engine.idle_rpm == 45000);
	run(0.1); CHECK(pending[0] != 0);
	control(JC_CMD_START); run(0.2);
	CHECK(a.engine.mode == JC_OFF && strstr(last_text, "refused"));
	CHECK(ecu_set(&a, "engine.idle_rpm", 46000) == JL_PARAM_OK && !a.pending_error && a.active.engine.idle_rpm == 46000);
	run(0.1); CHECK(pending[0] == 0);
	CHECK(ecu_set(&a, "pump.mode", 1) == JL_PARAM_OK && a.pending_error);      /* 30000 rpm with 4 pole pairs is too fast */
	CHECK(ecu_set(&a, "pump.rpm_max", 20000) == JL_PARAM_OK && !a.pending_error);
	CHECK(ecu_set(&a, "separator.rpm_max", 20000) == JL_PARAM_OK && ecu_set(&a, "separator.mode", 1) == JL_PARAM_OK && !a.pending_error);
	CHECK(ecu_set(&a, "pump.mode", 0) == JL_PARAM_OK && ecu_set(&a, "pump.rpm_max", 30000) == JL_PARAM_OK && !a.pending_error);
	CHECK(ecu_set(&a, "pump.mode", 2) != JL_PARAM_OK && a.active.motor[1].mode == (float)JL_MODE_FOC);     /* chosen by resistors on V7 */
	CHECK(ecu_set(&a, "starter.mode", 2) == JL_PARAM_OK && !a.pending_error && a.active.motor[0].mode == (float)JL_MODE_AUTO);
	CHECK(ecu_set(&a, "starter.mode", 1) == JL_PARAM_OK);
	if (a.pending_error) printf("starter six-step: %s\n", a.pending_error);
	fresh();
	ecu_set(&a, "engine.confirmed", 0);
	control(JC_CMD_START); run(0.2);
	CHECK(a.engine.mode == JC_OFF && a.engine.start_block == JC_BLOCK_UNCONFIRMED);
	act(2, 1, 0);                                /* preset TJ100 */
	CHECK(!a.pending_error && a.active.engine.max_rpm == 60000 && a.active.confirmed == 0 && a.active.can_protocol == ECU_CAN_TJ100);
	if (a.pending_error) printf("%s\n", a.pending_error);
	ecu_set(&a, "engine.confirmed", 1);
	start(); NEAR(m.rpm.value, 30000, 500);
	{ uint8_t q = 6; monitored = 0; tell(0x89, &q, 1); run(9); CHECK(monitored > 40); run(2); i_old = monitored; run(2); CHECK(monitored == i_old); }
	CHECK(ecu_can_kbit(&a) == 50 && a.active.can_node == 16);
	can_frames = 0; run(1); CHECK(can_frames > 50 && can_id[0] >= 200 && can_id[0] < 217);
	{   /* the factory way: write the throttle and STOP over CAN */
		uint8_t stop[5] = { 0, 11, 103, 61, 1 };
		ecu_can_rx(&a, 128, false, stop, 5); run(0.1); CHECK(a.engine.mode == JC_COOL);
	}
	act(1, 0, 0); CHECK(last_result == 1);       /* not while it turns */
}

static void test_survey(void)
{
	double before, worst;
	int i;
	fresh(); vibrate = true;
	act(3, ECU_TUNE_SURVEY, 0); CHECK(a.tune.state == ECU_TS_FAILED);
	start();
	act(3, ECU_TUNE_SURVEY, 0); CHECK(a.tune.state == ECU_TS_BUSY);
	for (i = 0; i < 300 && a.tune.state == ECU_TS_BUSY; i++) run(1);
	CHECK(a.tune.state == ECU_TS_DONE && a.tune.n == 16);
	printf("survey: %d s, %d bands:", i, a.tune.bands);
	for (i = 0; i < a.tune.bands; i++) printf(" %.0f-%.0f", (double)a.tune.band[i].low, (double)a.tune.band[i].high);
	printf("\n");
	CHECK(a.tune.bands == 2);
	CHECK(a.tune.band[0].low < 78000 && a.tune.band[0].high > 78000 && a.tune.band[1].low < 121500 && a.tune.band[1].high > 121500);
	act(5, 0, 0); CHECK(last_result == 1);       /* only with the engine off */
	control(JC_CMD_STOP); CHECK(until(JC_OFF, 100));
	act(5, 0, 0); CHECK(last_result == 0 && !a.pending_error);
	if (a.pending_error) printf("%s\n", a.pending_error);
	CHECK(a.vibe.has_base && a.active.engine.avoid[1].high > 0);
	CHECK(ecu_save(&a)); power_on(); vibrate = true; CHECK(a.vibe.has_base && a.active.engine.avoid[1].high > 0);

	/* the new table works, and the speed is never held in a band */
	start();
	for (i = 0; i <= 40; i++) {
		int k;
		throttle = (float)i / 40; run(3);
		for (k = 0; k < 2; k++) {
			const jc_band *b = &a.active.engine.avoid[k];
			CHECK(!(m.rpm.value > b->low + 1000 && m.rpm.value < b->high - 1000));
		}
		CHECK(a.vibe.state == JL_VIBE_GOOD);
	}
	NEAR(m.rpm.value, 150000, 1500);
	CHECK(jc_fault_seen(&a.engine, JC_FAULT_VIBRATION_WARNING) == false);
	/* a damaged engine: warning first, stop only if that is chosen */
	throttle = 0.35f; run(8); before = (double)a.vibe.shaft_mms; s.imbalance = 5; run(3);
	worst = (double)a.vibe.shaft_mms; CHECK(worst > 3 * before);
	CHECK(jc_fault_seen(&a.engine, JC_FAULT_VIBRATION_WARNING) && a.engine.mode == JC_RUN);
	ecu_set(&a, "vibration.action", 3); s.imbalance = 12; run(3);
	CHECK(a.engine.trip == JC_FAULT_VIBRATION && !d.fuel_valve);
	CHECK(a.sig[JL_S_FAULT] == 33);
	{ uint8_t q = 1; maps = 0; tell(0x89, &q, 1); CHECK(maps == 1); q = 2; scopes = 0; tell(0x89, &q, 1); run(0.5); CHECK(scopes == 4); }
}

static void test_governor(void)
{
	int i;
	double worst = 0;
	fresh(); start();
	act(3, ECU_TUNE_GOVERNOR, 0);
	for (i = 0; i < 100 && a.tune.state == ECU_TS_BUSY; i++) {
		run(1);
		worst = fmax(worst, fabs((double)m.rpm.value - 97500) * (i > 9 && a.tune.state == ECU_TS_BUSY));
	}
	CHECK(a.tune.state == ECU_TS_DONE);
	/* in the simulator: x' = u - 0.04 - 0.76 x^2, so 1 / tau = 2 * 0.76 * 0.65 = 0.99 */
	CHECK(a.active.engine.kp_speed == 2 && a.active.engine.ki_speed == 1.5f);
	printf("governor: tau %.2f s, gain %.2f, kp %.2f, ki %.2f, speed moved by %.0f\n", (double)a.tune.value[2], (double)a.tune.value[3],
		(double)a.tune.value[0], (double)a.tune.value[1], worst);
	NEAR(a.tune.value[2], 1.01, 0.3); NEAR(a.tune.value[3], 1.01, 0.3);
	CHECK(worst < 6000);
	control(JC_CMD_STOP); until(JC_OFF, 100);
	act(5, 0, 0); CHECK(last_result == 0 && fabsf(a.active.engine.kp_speed - 1) < 0.35f);
	start(); throttle = 0.5f; run(12); NEAR(m.rpm.value, 97500, 700);
	/* the page is closed during a tuning run: ends, engine idles */
	act(3, ECU_TUNE_GOVERNOR, 0); run(5); connected = false; run(25);
	CHECK(a.tune.state == ECU_TS_FAILED); NEAR(m.rpm.value, 45000, 1500); CHECK(a.active.engine.ki_speed > 0.5f);
}

/* A board on the bench. The measurements are made by hand here: no engine at all */
static void bench(double seconds)
{
	int i, n = (int)(seconds * 100 + 0.5);
	for (i = 0; i < n; i++) {
		now += 10;
		if (connected && now % 200 == 0) control(0);
		ecu_step(&a, &m, now, &d);
	}
}

static void test_bench(void)
{
	static const ecu_measure none;
	int k;

	fresh();
	m = none; m.rpm.valid = true;            /* no thermocouple */
	bench(1);
	for (k = ECU_TEST_IGNITER; k <= ECU_TEST_SEPARATOR; k++) { act(6, (float)k, 1); CHECK(last_result == 1); bench(0.1); CHECK(!a.test && !d.igniter && !d.fuel_valve); }
	act(6, 77, 0); CHECK(last_result == 1); act(6, (float)ECU_TEST_LAST + 1, 0); CHECK(last_result == 1);
	act(6, NAN, 0); bench(0.1); CHECK(!a.test);

	/* the converter needs a voltage of the generator, inside its limits, and nothing else */
	act(6, ECU_TEST_CONVERTER, 0); CHECK(last_result == 0); bench(0.1); CHECK(a.test == ECU_TEST_CONVERTER && !d.converter);
	m.generator_v.valid = true;
	m.generator_v.value = a.active.engine.gen_min_v - 1; bench(0.1); CHECK(!d.converter);
	m.generator_v.value = 60; bench(0.1); CHECK(d.converter && !d.pass && !d.gates && d.motor_rpm[0] == 0 && !d.fuel_valve);
	m.generator_v.value = a.active.engine.gen_trip_v + 1; bench(0.1); CHECK(!d.converter);
	m.generator_v.value = 60; m.rpm.value = 30000; bench(600); CHECK(d.converter);      /* a drill turns the generator */
	act(6, ECU_TEST_PASS, 0); CHECK(last_result == 1); act(6, ECU_TEST_GATES, 0); CHECK(last_result == 1);
	bench(3100); CHECK(!d.converter && !a.test);
	act(6, ECU_TEST_CONVERTER, 0); bench(0.1); CHECK(d.converter); connected = false; bench(2); CHECK(!d.converter && !a.test); connected = true;

	bench(0.3); act(6, ECU_TEST_CONVERTER, 0); bench(0.1); CHECK(d.converter); control(JC_CMD_STOP); bench(0.1); CHECK(!d.converter && !a.test);

	m.rpm.value = 0; bench(0.3);
	act(6, ECU_TEST_PASS, 0); CHECK(last_result == 0); bench(0.1); CHECK(d.pass && !d.converter && !d.gates && d.motor_rpm[0] == 0);
	m.rpm.value = 5000; bench(0.1); CHECK(!d.pass && !a.test); m.rpm.value = 0; bench(0.1);
	for (k = 0; k < ECU_MOTORS; k++) { act(6, (float)(ECU_TEST_GATES + k), 0); bench(0.1); CHECK(d.gates == k + 1 && !d.pass && !d.converter); }
	bench(61); CHECK(!d.gates && !a.test);
	m.trips = ECU_TRIP_VOLTAGE | ECU_TRIP_PUMP; bench(0.1); CHECK(a.sig[JL_S_IO_TRIP] == 66);
}

static void test_others(void)
{
	float old;
	int i;
	fresh();
	act(3, ECU_TUNE_MOTOR, 1); run(1); CHECK(d.identify == 2 && a.tune.state == ECU_TS_BUSY);
	control(JC_CMD_STOP); run(0.1); CHECK(d.identify == 0 && a.tune.state == ECU_TS_FAILED);
	act(3, ECU_TUNE_MOTOR, 1); run(1); CHECK(d.identify == 2);
	run(6); CHECK(a.tune.state == ECU_TS_DONE && d.identify == 0);
	act(5, 0, 0); CHECK(last_result == 0); NEAR(a.active.motor[1].flux, 0.00134, 1e-6);
	/* single parts */
	act(6, 1, 0); run(0.1); CHECK(d.igniter && !d.fuel_valve); run(4); CHECK(!d.igniter);
	act(6, 3, 0.4f); run(0.1); CHECK(d.motor_rpm[1] == 10000 && !d.fuel_valve);
	connected = false; run(2); CHECK(d.motor_rpm[1] == 0); connected = true; run(0.5);
	act(6, 2, 0); run(0.1); CHECK(d.fuel_valve && d.motor_rpm[1] == 0);
	control(JC_CMD_START); run(0.1); CHECK(a.test == 0 && a.engine.mode == JC_START);
	act(6, 2, 0); CHECK(last_result == 1);
	act(6, ECU_TEST_CONVERTER, 0); CHECK(last_result == 1);
	control(JC_CMD_STOP); until(JC_OFF, 100);

	/* RC: full for a second and back starts, trim down stops */
	fresh(); ecu_set(&a, "command.source", ECU_SOURCE_RC); connected = false;
	run(2); s.rc_us = 1900; run(3); CHECK(a.engine.mode == JC_OFF); s.rc_us = 1100; run(0.2); CHECK(a.engine.mode == JC_START);
	CHECK(until(JC_RUN, 60)); s.rc_us = 1500; run(12); NEAR(m.rpm.value, 97500, 1500);
	s.rc_us = 1900; run(3); s.rc_us = 1100; run(8); CHECK(a.engine.mode == JC_RUN);
	connected = true; control(JC_CMD_START); run(0.1); CHECK(strstr(last_text, "another source"));
	s.rc_us = 1000; run(0.1); CHECK(a.engine.mode == JC_COOL);
	until(JC_OFF, 100); run(5); s.rc_us = 1100; run(1); CHECK(a.engine.mode == JC_OFF);
	/* calibration of the stick */
	act(3, ECU_TUNE_THROTTLE, 0);
	for (i = 0; i < 160; i++) { s.rc_us = 1500 + 430 * (float)sin(i * 0.1); run(0.1); }
	CHECK(a.tune.state == ECU_TS_DONE); act(5, 0, 0); NEAR(a.active.cmd_rc_low, 1080, 3); NEAR(a.active.cmd_rc_high, 1920, 3);

	/* Swiwin controller on the serial line */
	fresh(); ecu_set(&a, "command.source", ECU_SOURCE_PROTOCOL); ecu_set(&a, "comm.serial", ECU_SERIAL_SWIWIN); connected = false;
	{
		uint8_t q[4]; int sw = 3, k, pass;
		for (pass = 0; pass < 3; pass++) {       /* START at power-up is ignored; READY, then START works */
			sw = pass == 0 ? 3 : (pass == 1 ? 2 : 3);
			for (k = 0; k < 20; k++) {
				q[0] = 0xFF; q[1] = (uint8_t)(1 << 4 | sw << 2 | 500 >> 8); q[2] = 500 & 255;
				q[3] = (uint8_t)jl_crc(JL_CRC_8_MAXIM, q + 1, 2);
				ecu_serial_rx(&a, q, 4); run(0.04);
			}
			CHECK((a.engine.mode == JC_START) == (pass == 2));
		}
		CHECK(serial_n > 100 && serial_n % 7 == 0);
		for (k = 0; k < 1500; k++) { ecu_serial_rx(&a, q, 4); run(0.04); }
		NEAR(m.rpm.value, 97500, 1500);
		run(10); NEAR(m.rpm.value, 45000, 1500);         /* line cut: idle */
	}
	/* own protocol: a description from the page */
	fresh();
	{
		uint8_t q = 4, part[404]; uint32_t at, n;
		blob_total = 0; tell(0x89, &q, 1); run(0.3);
		CHECK(blob_total > 500);
		n = (uint32_t)blob_total;
		for (at = 0; at < n; at += 400) {
			uint32_t k = n - at > 400 ? 400 : n - at;
			part[0] = (uint8_t)at; part[1] = (uint8_t)(at >> 8); part[2] = (uint8_t)n; part[3] = (uint8_t)(n >> 8);
			memcpy(part + 4, blob + at, k);
			tell(0x8A, part, k + 4);
		}
		CHECK(last_ack == 0x8A && last_result == 0 && a.user_ok);
		CHECK(ecu_set(&a, "comm.can", ECU_CAN_USER) == JL_PARAM_OK && a.pending_error);          /* it is a serial one */
		ecu_set(&a, "comm.can", 0); ecu_set(&a, "comm.serial", ECU_SERIAL_USER);
		CHECK(!a.pending_error); serial_n = 0; run(1); CHECK(serial_n > 100 && serial_n % 7 == 0);
		CHECK(ecu_save(&a)); power_on(); CHECK(a.user_ok && !a.pending_error);
	}
	ecu_set(&a, "comm.serial", ECU_SERIAL_MAVLINK); serial_n = 0; run(2); CHECK(serial_n == 10 * JL_EFI_STATUS_LEN);

	/* by hand: a knob between 10 V and ground, and a switch */
	fresh(); ecu_set(&a, "command.source", ECU_SOURCE_ANALOG); run(1);
	s.knob_v = 10; run(0.05); CHECK(a.knob_bad); s.knob_v = 0; run(0.1); CHECK(!a.knob_bad);
	#define TURN(to, seconds) do { float from_ = s.knob_v; int k_, n_ = (int)((seconds) * 20); for (k_ = 1; k_ <= n_; k_++) { s.knob_v = from_ + ((to) - from_) * k_ / n_; run(0.05); } } while (0)
	TURN(10, 0.5); run(1.5); CHECK(a.engine.mode == JC_OFF); TURN(0, 0.5); run(0.1); CHECK(a.engine.mode == JC_START);
	CHECK(until(JC_RUN, 60)); NEAR(m.rpm.value, 45000, 1500); TURN(4.9, 1); run(12); NEAR(m.rpm.value, 97500, 1500); NEAR(a.sig[JL_S_V_CONTROL], 4.9, 0.01);
	s.knob_v = 0; run(8); NEAR(m.rpm.value, 45000, 1500); CHECK(a.engine.mode == JC_RUN);      /* signal wire broken: idle */
	s.knob_v = 6.3f; run(8); NEAR(m.rpm.value, 45000, 1500);     /* ground wire broken: stays at idle */
	TURN(0, 0.5); TURN(3, 1); run(10); CHECK(m.rpm.value > 60000);
	control(JC_CMD_STOP); run(0.1); CHECK(a.engine.mode == JC_COOL);
	fresh(); ecu_set(&a, "command.source", ECU_SOURCE_ANALOG); ecu_set(&a, "command.switch", 2); CHECK(ecu_save(&a));
	s.closed = true; power_on(); run(1); CHECK(a.active.cmd_switch == 2 && a.sw_closed && a.engine.mode == JC_OFF);   /* closed at power-up */
	s.closed = false; run(0.2); s.knob_v = 2; run(0.1); s.closed = true; run(0.3); CHECK(a.engine.mode == JC_OFF);     /* knob not at zero */
	s.closed = false; s.knob_v = 0; run(0.2); s.closed = true; run(0.02); s.closed = false; run(0.02); CHECK(a.engine.mode == JC_OFF); run(0.2);
	control(JC_CMD_START); run(0.1); CHECK(a.engine.mode == JC_OFF);   /* open switch: nobody starts */
	run(1); s.closed = true; run(0.2); CHECK(a.engine.mode == JC_START); CHECK(until(JC_RUN, 60));
	s.closed = false; run(0.1); CHECK(a.engine.mode == JC_COOL);
	s.closed = false; s.knob_v = 0;

	/* the speed of the bus */
	fresh();
	CHECK(ecu_can_kbit(&a) >= 125);
	ecu_set(&a, "comm.can_kbit", 250); run(0.1); CHECK(ecu_can_kbit(&a) == 250);
	ecu_set(&a, "comm.can", 0); run(0.1); CHECK(ecu_can_kbit(&a) == 0);

	/* the serial line to the station fails: the same over CAN */
	fresh(); over_can = true; telemetry = params_seen = 0; run(1);
	{ uint8_t q[4] = { 0, 0, 0xFF, 0x7F }; tell(0x82, q, 4); run(0.6); telemetry = 0; run(5); CHECK(params_seen == ecu_param_count()); }
	NEAR(telemetry, 10, 1);                  /* two per second */
	start(); control(JC_CMD_STOP); run(0.1); CHECK(a.engine.mode == JC_COOL);
	/* a bus of 50 kbit/s: 350 messages per second, 100 of them for the aircraft. Only whole messages, values while the settings are read */
	fresh(); bus_rate = 2.5f; run(1);
	{
		uint8_t q[4] = { 0, 0, 0xFF, 0x7F }, x[9] = { 0 }; uint32_t hurt = link.bad;
		tell(0x82, q, 4); run(1); telemetry = params_seen = 0; tell(0x82, q, 4);
		run(4); CHECK(telemetry >= 6); acks = 0; x[0] = 200; tell(0x88, x, 9); run(0.6); CHECK(acks == 1 && last_ack == 200);
		run(20); CHECK(params_seen >= ecu_param_count()); CHECK(link.bad == hurt);
	}
	bus_rate = 0; over_can = false;

	/* thin air: corrected by the pressure sensor */
	fresh(); s.air_pa = 70000; s.air_c = -5; start(); old = m.egt.value; CHECK(old < 760);
	throttle = 1; run(20); NEAR(m.rpm.value, 150000, 2000); NEAR(a.sig[JL_S_ALTITUDE], 3000, 60);
	NEAR(a.sig[JL_S_T_INLET], -5, 0.1);
	/* the wire of the inlet sensor breaks: the engine keeps running, the value is not used */
	s.inlet_lost = true; run(1); CHECK(!a.in.air_c.valid); CHECK(a.sig[JL_S_T_INLET] == 0); CHECK(a.engine.mode == JC_RUN);
}

/* Rubbish from the network must not break anything or start the engine */
/* A new program for the ECU: what the station sends, what the board does with it */
static uint8_t up_buffer[3000 + 8];
static const char *up_wrong, *up_failed;
static const uint8_t *installed;
static uint32_t installed_len;
static int installs;
static const char *up_check(void *c, const uint8_t *f, uint32_t n) { (void)c; CHECK(f == up_buffer && n <= 3000); return up_wrong; }
static const char *up_install(void *c, const uint8_t *f, uint32_t n)
{
	(void)c; CHECK(a.engine.mode == JC_OFF && a.test == ECU_TEST_NONE);
	installs++; installed = f; installed_len = n;
	return up_failed;
}
static ecu_update updater = { up_buffer, 3000, "now", 0, 0, false, up_check, up_install };
static void up(int what, uint32_t v, uint32_t bytes)
{
	uint8_t q[512];
	uint32_t i;
	q[0] = (uint8_t)what; memcpy(q + 1, &v, 4);
	for (i = 0; i < bytes; i++) q[5 + i] = (uint8_t)((v + i) * 7);
	ups = 0;
	tell(0x8B, q, 5 + bytes);
}
static void whole(void)
{
	uint32_t at;
	up(1, 1100, 0);
	CHECK(ups == 1 && up_state == 1 && up_got == 0 && up_size == 1100);
	for (at = 0; at < 1100; at += 480) up(2, at, at + 480 <= 1100 ? 480 : 1100 - at);
}
static void test_update(void)
{
	uint32_t i;
	uint8_t q = 7;
	fresh();
	tell(0x89, &q, 1);
	CHECK(up_flags == 0 && !strcmp(up_text, "||"));      /* a board that cannot do it */
	up(1, 100, 0);
	CHECK(ups == 1 && up_state == 0 && up_flags == 0);

	io.update = &updater; fresh();
	memset(up_buffer, 0xEE, sizeof up_buffer);
	tell(0x89, &q, 1);
	CHECK(up_flags == 1 && up_state == 0 && !strcmp(up_text, "now||"));
	up(1, 0, 0); CHECK(up_state == 0 && strstr(up_text, "too large"));
	up(1, 3001, 0); CHECK(up_state == 0 && strstr(up_text, "too large"));
	up(2, 0, 10); CHECK(up_state == 0 && up_buffer[0] == 0xEE);
	up(3, 0, 0); CHECK(up_state == 0 && strstr(up_text, "not complete"));
	up(5, 0, 0); CHECK(up_state == 0 && strstr(up_text, "no program before"));
	/* lost, repeated and too long pieces */
	up(1, 1000, 0);
	up(2, 0, 480); CHECK(ups == 1 && up_got == 480);
	up(2, 960, 40); CHECK(ups == 1 && up_got == 480 && up_state == 1);
	up(2, 0, 480); CHECK(up_got == 480);
	up(2, 480, 505); CHECK(up_got == 985);
	up(2, 985, 16); CHECK(up_got == 985 && up_state == 1);
	up(2, 985, 0); CHECK(up_got == 985);
	up(3, 0, 0); CHECK(up_state == 0 && strstr(up_text, "not complete"));    /* that ends it */
	whole();
	CHECK(up_state == 2 && up_got == 1100 && up_buffer[1100] == 0xEE && !strcmp(up_text, "now||"));
	for (i = 0; i < 1100; i++) CHECK(up_buffer[i] == (uint8_t)(i * 7));
	up(4, 0, 0); CHECK(up_state == 0);
	up(3, 0, 0); CHECK(up_state == 0);
	up_wrong = "wrong"; whole(); CHECK(up_state == 0 && !strcmp(up_text, "now||wrong")); up_wrong = 0;
	/* installing, a little later, once */
	whole(); up(3, 0, 0);
	CHECK(up_state == 3 && installs == 0);
	control(JC_CMD_START); run(0.1);
	CHECK(a.engine.mode == JC_OFF && strstr(last_text, "being installed") && installs == 0);
	run(1);
	CHECK(installs == 1 && installed == up_buffer && installed_len == 1100);
	up(1, 100, 0); CHECK(up_state == 3);
	/* the board says why not: everything goes on */
	fresh(); up_failed = "flash"; whole(); up(3, 0, 0); run(1);
	CHECK(installs == 2 && up_state == 0 && !strcmp(up_text, "now||flash"));
	up_failed = 0;
	/* back to the program before */
	updater.previous = "older"; updater.result = 1; fresh();
	tell(0x89, &q, 1);
	CHECK(up_flags == 5 && up_result == 1 && !strcmp(up_text, "now|older|"));
	up(5, 0, 0); CHECK(up_state == 3); run(1);
	CHECK(installs == 3 && !installed);
	/* a program on trial: no start, no other program */
	updater.trial = true; fresh();
	tell(0x89, &q, 1); CHECK(up_flags == 7);
	control(JC_CMD_START); run(0.5);
	CHECK(a.engine.mode == JC_OFF && strstr(last_text, "on trial"));
	up(1, 100, 0); CHECK(up_state == 0 && strstr(up_text, "on trial"));
	up(5, 0, 0); run(1); CHECK(installs == 3);
	updater.trial = false; updater.previous = 0; fresh();
	/* tests and the engine come first */
	act(6, ECU_TEST_IGNITER, 0); run(0.1);
	up(1, 100, 0); CHECK(up_state == 0 && strstr(up_text, "test"));
	run(5);
	whole(); up(3, 0, 0); act(6, ECU_TEST_IGNITER, 0); run(1);
	CHECK(installs == 3 && up_state == 0 && strstr(up_text, "test"));
	run(5);
	whole(); up(3, 0, 0); act(6, ECU_TEST_IGNITER, 0); run(0.02); control(JC_CMD_STOP); run(1);
	CHECK(installs == 3 && up_state == 0);               /* a short test ends it too */
	run(5);
	up(1, 1100, 0); up(2, 0, 480); CHECK(up_state == 1);
	start();
	CHECK(up_state == 0 && strstr(up_text, "started"));
	up(1, 100, 0); CHECK(up_state == 0 && strstr(up_text, "stop the engine"));
	run(1); CHECK(a.engine.mode == JC_RUN && installs == 3);
	/* over a slow bus: one piece takes 60 messages */
	fresh(); over_can = true; bus_rate = 5;
	tell(0x81, "", 0); run(3);
	up(1, 960, 0); run(2); CHECK(up_state == 1);
	up(2, 0, 480); up(2, 480, 480); run(2); CHECK(up_state == 2 && up_got == 960);
	over_can = false; bus_rate = 0;
	io.update = 0; fresh();
}

static void test_fuzz(void)
{
	int i, k;
	io.update = &updater;
	fresh(); srand(5);
	for (i = 0; i < 60000; i++) {
		uint8_t p[64], type = (uint8_t)(0x80 + rand() % 12);
		uint32_t n = (uint32_t)rand() % 64;
		for (k = 0; k < 64; k++) p[k] = (uint8_t)rand();
		if (type == 0x86 && n) p[0] = (uint8_t)(rand() & 1);
		if (type == 0x88) p[0] = (uint8_t)(rand() % 14);
		if (type == 0x83) { float v = (float)rand() / 1000; p[0] = (uint8_t)rand(); p[1] = rand() & 1; memcpy(p + 2, &v, 4); }
		tell(type, p, n);
		if (i % 4 == 0) {
			ecu_can_rx(&a, (uint32_t)rand() % 2048, false, p, 8); ecu_serial_rx(&a, p, n);
			ecu_sim_step(&s, &a.active, &d, 0.01f, &m); now += 10; ecu_step(&a, &m, now, &d);
			CHECK(a.engine.mode != JC_RUN);
			CHECK(!jc_profile_error(&a.active.engine));
		}
	}
	for (i = 0; i < 5000; i++) {     /* and a lost sensor in every step of a start */
		if (i % 500 == 0) { fresh(); control(JC_CMD_START); }
		if (i % 500 == 50 * (i / 500)) m.rpm.valid = false;
		run(0.01);
	}
}

int main(int argc, char **argv)
{
	const char *t = argc > 1 ? argv[1] : "";
#define T(name) if (!*t || !strcmp(t, #name)) test_##name()
	T(table); T(run); T(board); T(bad_settings); T(survey); T(governor); T(others); T(bench); T(update); T(fuzz);
	printf("ecu %s: %d checks, %d failures\n", t, checks, failures);
	return failures != 0;
}
