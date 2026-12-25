/* Vibration analysis with a made-up engine, sensors on a made-up bus, settings and storage. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "param/jl_eeprom.h"
#include "param/jl_param.h"
#include "sense/jl_sensors.h"
#include "sense/jl_vibe.h"

static int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)
#define NEAR(a, b, tol) do { double got_ = (a), want_ = (b); checks++; if (!(fabs(got_ - want_) <= (tol))) { failures++; \
	printf("%s:%d: %s = %g, expected %g\n", __FILE__, __LINE__, #a, got_, want_); } } while (0)

#define FS 8000.0
static jl_vibe_config cfg(void)
{
	jl_vibe_config c = { 8000, 130000, 12, 25, 2.5f, 5, 2, 0.5f, 0.1f, 1, 1.8f, 1.5f, 0.01f };
	return c;
}

/* mm/s RMS at the shaft speed: rises slowly, with resonances at 48000 and 90000 */
static double healthy(double rpm)
{
	double a = (rpm - 48000) / 2500, b = (rpm - 90000) / 3000;
	return 1.0 + rpm / 100000 + 6 / (1 + a * a) + 4 / (1 + b * b);
}

static double phase, noise_g = 0.15, imbalance = 1, rub;
static double rnd(void) { return (double)rand() / RAND_MAX * 2 - 1; }

static bool feed(jl_vibe *v, double rpm, double seconds)
{
	double t;
	bool any = false;
	for (t = 0.5 / FS; t < seconds; t += 1 / FS) {
		double w = rpm / 60 * 2 * 3.14159265358979, a = healthy(rpm) * imbalance * w / 9806.65 * sqrt(2);
		float g[3];
		phase = fmod(phase + w / FS, 4 * 3.14159265358979);
		g[0] = (float)(0.1 + a * 0.6 * cos(phase) + noise_g * rnd());
		g[1] = (float)(0.2 + a * 0.8 * sin(phase) + noise_g * rnd() + rub * cos(phase / 2));
		g[2] = (float)(-1.0 + noise_g * rnd());
		any = jl_vibe_sample(v, g, (float)rpm) || any;
	}
	return any;
}

static void test_vibe(void)
{
	static jl_vibe v;
	jl_vibe_config c = cfg();
	jl_vibe_band b[JL_VIBE_BANDS];
	double rpm;
	int n;

	srand(3);
	jl_vibe_init(&v, &c);
	for (rpm = 20000; rpm <= 120000; rpm += 17000) {
		CHECK(feed(&v, rpm, 0.125));
		NEAR(v.shaft_mms, healthy(rpm), 0.05 * healthy(rpm) + 0.1);
		CHECK(v.twice_mms < 0.3f);
	}
	NEAR(v.total_g, sqrt(pow(healthy(rpm - 17000) * (rpm - 17000) / 60 * 2 * 3.14159 / 9806.65, 2) + noise_g * noise_g), 0.2);
	NEAR(v.high_g, noise_g, 0.08);
	/* half of the shaft speed: something rubs */
	rub = 0.5; feed(&v, 60000, 0.25); NEAR(v.half_mms, 0.5 / sqrt(2) * 9806.65 / (500 * 2 * 3.14159), 0.1); rub = 0;

	/* learning run, slowly up and down as an automatic survey does */
	v.learning = true;
	for (rpm = 30000; rpm < 125000; rpm += 400) feed(&v, rpm, 0.125);
	NEAR(jl_vibe_coverage(&v, &v.map, 30000, 124000), 1, 0);
	CHECK(jl_vibe_coverage(&v, &v.map, 0, 27000) == 0);
	n = jl_vibe_bands(&v, b);
	CHECK(n == 2);
	CHECK(b[0].low < 46500 && b[0].low > 40000 && b[0].high > 49500 && b[0].high < 56000);
	CHECK(b[1].low < 88000 && b[1].low > 80000 && b[1].high > 92000 && b[1].high < 100000);
	NEAR(b[0].peak, healthy(48000), 1.2);

	/* the healthy engine stays quiet at every speed, also in a second flight */
	jl_vibe_take_baseline(&v);
	v.learning = false;
	for (rpm = 32000; rpm < 120000; rpm += 700) {
		feed(&v, rpm, 0.125);
		CHECK(v.state == JL_VIBE_GOOD);
		CHECK(v.ratio > 0.4f && v.ratio < 2.0f);
	}
	feed(&v, 70000, 6);
	CHECK(v.state == JL_VIBE_GOOD);
	NEAR(v.ratio, 1, 0.3);

	/* slowly worse: a warning, only after the hold time */
	imbalance = 3.2; feed(&v, 71000, 0.5);
	imbalance = 1; feed(&v, 71000, 6.5); feed(&v, 74000, 1);
	imbalance = 1.6; feed(&v, 74000, 0.5); CHECK(v.state == JL_VIBE_GOOD);
	imbalance = 1.9; feed(&v, 74000, 2); imbalance = 2.4; feed(&v, 74000, 2);
	imbalance = 3; feed(&v, 74000, 2);
	CHECK(v.state == JL_VIBE_WARN_CHANGE);

	/* a blade is gone: a jump at once, then a trip */
	imbalance = 1; feed(&v, 70000, 8); CHECK(v.state == JL_VIBE_GOOD);
	imbalance = 9; feed(&v, 70000, 0.25); CHECK(v.state == JL_VIBE_WARN_JUMP);
	feed(&v, 70000, 1.5); CHECK(v.state == JL_VIBE_TRIP_CHANGE);
	imbalance = 16; feed(&v, 70000, 1.5); CHECK(v.state == JL_VIBE_TRIP_LEVEL);
	imbalance = 1;
	feed(&v, 0, 1); CHECK(v.state == JL_VIBE_GOOD);

	/* accelerating through the map does not raise false alarms */
	{
		double t; int bad = 0;
		for (t = 0; t < 4; t += 1 / FS) {
			feed(&v, 35000 + 80000 * (t < 2 ? t : 4 - t) / 2, 0.5 / FS);
			bad += v.state != JL_VIBE_GOOD;
		}
		CHECK(bad == 0);
	}
	/* a sensor that fails */
	{
		float bad[3] = { NAN, 1e30f, 0 };
		for (n = 0; n < 3000; n++) jl_vibe_sample(&v, bad, 70000);
		CHECK(jl_finite(v.shaft_mms));
	}
}

/* ----------------------------------------------------------------- sensors */
static uint8_t reg[256], fifo[4096];
static uint32_t fifo_at, fifo_len;
static bool dead;
static bool rd(void *c, uint8_t r, uint8_t *d, uint16_t n)
{
	(void)c;
	if (dead) return false;
	if (r == 0x30 && fifo_len) { while (n--) *d++ = fifo_at < fifo_len ? fifo[fifo_at++] : 0xFF; return true; }
	if (r == 0x2E) { d[0] = (uint8_t)((fifo_len - fifo_at) >> 8); d[1] = (uint8_t)(fifo_len - fifo_at); return true; }
	memcpy(d, reg + r, n);
	return true;
}
static bool wr(void *c, uint8_t r, uint8_t v) { (void)c; reg[r] = v; return !dead; }
static void wt(void *c, uint32_t ms) { (void)c; (void)ms; }

/* MAX31865 with a sensor of real_ohm at 1000 ohm. The result comes 65 ms after the start */
static struct { uint8_t cfg; float ohm; int bias_steps, writes; bool dead, reset; } rtd;
static bool rtd_rd(void *c, uint8_t r, uint8_t *d, uint16_t n)
{
	uint32_t v = (uint32_t)jl_clamp(rtd.ohm * 32768.0f / 1000.0f + 0.5f, 0.0f, 32767.0f) << 1;
	(void)c;
	if (rtd.dead) { memset(d, 0, n); return true; }      /* nobody drives the line */
	if (r == 0 && n == 1) d[0] = rtd.reset ? 0 : (uint8_t)(rtd.cfg & ~0x22u);
	else if (r == 1 && n == 2) { d[0] = (uint8_t)(v >> 8); d[1] = (uint8_t)v; }
	else return false;
	return true;
}
static bool rtd_wr(void *c, uint8_t r, uint8_t v) { (void)c; if (r) return false; rtd.cfg = v; rtd.writes++; return true; }

static int rtd_run(jl_max31865 *m, float seconds)
{
	jl_reg_bus bus = { 0, rtd_rd, rtd_wr, wt };
	int got = 0, k, n = (int)(seconds * 1000.0f);
	for (k = 0; k < n; k++) {
		got += jl_max31865_step(&bus, m, 1000.0f, 1.0f, 0.001f);
		rtd.bias_steps += (rtd.cfg & 0x80u) != 0;
	}
	return got;
}

static void test_rtd(void)
{
	jl_max31865 m = { 0 };
	float t;

	/* platinum, IEC 60751 */
	NEAR(jl_rtd_celsius(100.0f, 100, 3.9083e-3f, -5.775e-7f), 0, 1e-4);
	NEAR(jl_rtd_celsius(119.40f, 100, 3.9083e-3f, -5.775e-7f), 50, 0.02);
	NEAR(jl_rtd_celsius(138.51f, 100, 3.9083e-3f, -5.775e-7f), 100, 0.02);
	NEAR(jl_rtd_celsius(84.27f, 100, 3.9083e-3f, -5.775e-7f), -40, 0.05);
	NEAR(jl_rtd_celsius(55.0f, 50, 4e-3f, 0), 25, 1e-4);    /* linear */
	for (t = -60; t <= 100; t += 7) NEAR(jl_rtd_celsius(100 * (1 + t * (3.9083e-3f - 5.775e-7f * t)), 100, 3.9083e-3f, -5.775e-7f), t, 0.01);

	rtd.ohm = 107.79f;
	CHECK(rtd_run(&m, 10) == 10); CHECK(m.good); NEAR(m.ohm, 107.79, 0.02); CHECK(m.age_s < 1.1f);
	CHECK(rtd.bias_steps > 700 && rtd.bias_steps < 900);    /* current for 8 % of the time */
	CHECK((rtd.cfg & 0x80u) == 0 && (rtd.cfg & 0x10u));
	rtd.ohm = 1e9f; CHECK(rtd_run(&m, 3) == 0); CHECK(!m.good);           /* broken wire */
	rtd.ohm = 0.5f; CHECK(rtd_run(&m, 3) == 0); CHECK(!m.good);           /* short circuit */
	rtd.ohm = 100; CHECK(rtd_run(&m, 3) >= 2); CHECK(m.good);             /* recovers */
	rtd.dead = true; CHECK(rtd_run(&m, 3) == 0); CHECK(!m.good); rtd.dead = false;
	rtd.reset = true; CHECK(rtd_run(&m, 3) == 0); CHECK(!m.good); rtd.reset = false;
	CHECK(rtd_run(&m, 3) >= 2); CHECK(m.good);
}

static void test_sensors(void)
{
	jl_reg_bus bus = { 0, rd, wr, wt };
	jl_bmp390 cal;
	jl_air air;
	float g[40][3], t = 0, p = 0;
	int k;

	CHECK(!jl_icm42688_start(&bus));
	reg[0x75] = 0x47;
	CHECK(jl_icm42688_start(&bus));
	CHECK(reg[0x4E] == 3 && reg[0x50] == 3 && reg[0x5F] == 5);
	for (k = 0; k < 30; k++) {
		int16_t x = (int16_t)(k * 100), y = -2048, z = 16384;
		uint8_t q[8] = { 0x40, (uint8_t)(x >> 8), (uint8_t)x, (uint8_t)(y >> 8), (uint8_t)y, (uint8_t)(z >> 8), (uint8_t)z, 10 };
		memcpy(fifo + fifo_len, q, 8); fifo_len += 8;
	}
	CHECK(jl_icm42688_read(&bus, g, 40, &t) == 30);
	NEAR(g[7][0], 700 * 16.0 / 32768, 1e-6); NEAR(g[29][1], -1, 0); NEAR(g[3][2], 8, 0); NEAR(t, 29.8, 0.1);
	dead = true; CHECK(jl_icm42688_read(&bus, g, 40, &t) == -1); dead = false;

	/* A calibration with simple numbers: t = d / 1000, p = 100000 + raw / 1000 */
	memset(&cal, 0, sizeof cal);
	{
		uint8_t raw[21] = { 0 };
		raw[0] = 0x10; raw[1] = 0x70; raw[2] = 0x50; raw[3] = 0x4A;      /* T1 28688, T2 19024 */
		raw[12] = 0x30; raw[6] = 0x40; raw[8] = 0x40;                     /* P5, P1 and P2 give no slope */
		jl_bmp390_calibration(&cal, raw);
		jl_bmp390_convert(&cal, 7000000, 28688 * 256 + 1411000, &p, &t);
		NEAR(t, 25.0, 0.01); NEAR(p, 0x3000 * 8, 0.1);
	}
	memset(&air, 0, sizeof air);
	jl_air_update(&air, false, 0, 0, 0.1f);
	NEAR(air.pascal, 101325, 0); CHECK(!air.good);
	for (k = 0; k < 100; k++) jl_air_update(&air, true, 90000, 5, 0.1f);
	NEAR(air.pascal, 90000, 1); CHECK(air.good);
	for (k = 0; k < 30; k++) jl_air_update(&air, true, 0, 5, 0.1f);          /* fails: value kept, not trusted */
	NEAR(air.pascal, 90000, 1); CHECK(!air.good);
	NEAR(jl_air_altitude(101325), 0, 0.5); NEAR(jl_air_altitude(89875), 1000, 3); NEAR(jl_air_altitude(70109), 3000, 6);
}

/* An EEPROM that is busy for 4 ms after a page, and that can lose its power */
static uint8_t chip[2048];
static uint32_t clock_ms, busy_until;
static int pages_left, dead_page = -1;
static bool answers = true;
static bool chip_read(void *c, uint32_t a, uint8_t *d, uint32_t n)
{
	(void)c;
	if (!answers || clock_ms < busy_until) return false;
	CHECK(a + n <= sizeof chip);
	memcpy(d, chip + a, n);
	return true;
}
static bool chip_write(void *c, uint32_t a, const uint8_t *d, uint32_t n)
{
	(void)c;
	if (!answers || clock_ms < busy_until) return false;
	CHECK(n > 0 && a / 64 == (a + n - 1) / 64);      /* stays in a page */
	if (pages_left == 0) return true;                /* no power any more */
	pages_left--;
	busy_until = clock_ms + 4;
	if ((int)(a / 64) == dead_page) return true;
	memcpy(chip + a, d, pages_left ? n : n / 2);     /* the last one only half */
	return true;
}

static void test_eeprom(void)
{
	static uint8_t copy[2048], d[300], back[300];
	static uint16_t order[32];
	jl_eeprom e = { { 0, chip_read, chip_write }, copy, order, 2048, 64, 0, 0, 0, 0, false, false, 0 };
	jl_store_io io = { &e, jl_eeprom_read, jl_eeprom_write };
	static const jl_store_place at = { 0, 512 };
	int k, i, round;

	answers = false;
	CHECK(!jl_eeprom_load(&e) && !jl_eeprom_read(&e, 0, d, 1) && !jl_eeprom_write(&e, 0, d, 1) && jl_eeprom_step(&e, 0));
	answers = true;
	memset(chip, 0xFF, sizeof chip);
	pages_left = 1000000;
	CHECK(jl_eeprom_load(&e) && jl_eeprom_idle(&e));
	CHECK(!jl_eeprom_write(&e, 2040, d, 9) && !jl_eeprom_read(&e, 2049, d, 0) && !jl_eeprom_read(&e, 0xFFFFFFFFu, d, 2));

	/* power fails after every possible page: after the restart the old or the new record */
	for (round = 0; round < 40; round++) {
		int n;
		pages_left = 1000000;
		for (k = 0; k < 300; k++) d[k] = (uint8_t)(k * 7 + round);
		CHECK(jl_store_write(&io, &at, d, 300));
		if (round == 0)
			for (k = 0; k < 200; k++) { clock_ms += 2; CHECK(jl_eeprom_step(&e, clock_ms)); }
		pages_left = round == 0 ? 1000000 : round % 9 + 1;
		for (k = 0; k < 200; k++) { clock_ms += 2; (void)jl_eeprom_step(&e, clock_ms); }
		clock_ms += 10;
		pages_left = 1000000;
		CHECK(jl_eeprom_load(&e));
		n = jl_store_read(&io, &at, back, sizeof back);
		CHECK(n == 300);
		i = (back[0] - round) & 255;
		for (k = 0; k < 300; k++) CHECK(back[k] == (uint8_t)(k * 7 + back[0]));
		CHECK(round == 0 ? i == 0 : (i == 0 || i >= 246));      /* this one, or one from before */
	}

	/* a page that cannot be written: told once, the others still arrive */
	dead_page = 20;
	memset(d, 0x11, 200);
	CHECK(jl_eeprom_write(&e, 20 * 64 - 10, d, 90));
	for (i = 0, k = 0; k < 200; k++) { clock_ms += 2; i += !jl_eeprom_step(&e, clock_ms); }
	CHECK(i == 1 && e.failures == 1 && jl_eeprom_idle(&e) && chip[20 * 64 - 1] == 0x11 && chip[20 * 64] != 0x11 && chip[21 * 64] == 0x11);
	dead_page = -1;

	/* a page that changes while the chip writes it is written again */
	CHECK(jl_eeprom_write(&e, 0, d, 1)); clock_ms += 2; (void)jl_eeprom_step(&e, clock_ms);
	d[0] = 0x22;
	CHECK(jl_eeprom_write(&e, 0, d, 1));
	for (k = 0; k < 20; k++) { clock_ms += 2; CHECK(jl_eeprom_step(&e, clock_ms)); }
	CHECK(chip[0] == 0x22 && jl_eeprom_idle(&e));

	/* the counter of the order runs over */
	for (i = 0; i < 70000; i++) {
		d[0] = (uint8_t)i;
		CHECK(jl_eeprom_write(&e, (uint32_t)(i % 5) * 64, d, 1));
		if (i % 50 == 0) { clock_ms += 6; (void)jl_eeprom_step(&e, clock_ms); }
	}
	for (k = 0; k < 100; k++) { clock_ms += 3; CHECK(jl_eeprom_step(&e, clock_ms)); }
	CHECK(jl_eeprom_idle(&e) && !memcmp(chip, copy, 5 * 64));
}

static void test_chips(void)
{
	jl_reg_bus bus = { 0, rd, wr, wt };
	jl_tc_state st;
	float t = 0, c = 0, v = 0, a = 0;
	uint8_t tx[JL_ADC128_LEN], rx[JL_ADC128_LEN] = { 0 };
	uint16_t in[8];
	int k;

	/* thermocouple: values of the table in the data sheet */
	memset(reg, 0, sizeof reg);
	reg[0x80] = 0;
	{
		static const struct { uint8_t b[3]; float t; } x[] = { { { 0x64, 0, 0 }, 1600 }, { { 0x3E, 0x80, 0 }, 1000 }, { { 0x06, 0x4F, 0 }, 100.9375f },
			{ { 0x01, 0x90, 0 }, 25 }, { { 0, 0, 0x20 }, 0.0078125f }, { { 0xFF, 0xFF, 0xE0 }, -0.0078125f }, { { 0xF0, 0x60, 0 }, -250 } };
		CHECK(jl_max31856_start(&bus, JL_TC_K) && reg[1] == 3 && (reg[0] & 0x80));
		for (k = 0; k < 7; k++) {
			memcpy(reg + 0x0C, x[k].b, 3);
			reg[0x0A] = 0xE7;
			CHECK(jl_max31856_read(&bus, JL_TC_K, &st, &t, &c) && st == JL_TC_GOOD);
			NEAR(t, x[k].t, 1e-4); NEAR(c, -25, 0);
		}
		reg[0x0F] = 1; CHECK(jl_max31856_read(&bus, JL_TC_K, &st, &t, &c) && st == JL_TC_OPEN);
		reg[0x0F] = 2; CHECK(jl_max31856_read(&bus, JL_TC_K, &st, &t, &c) && st == JL_TC_VOLTAGE);
		reg[0x0F] = 0x40; CHECK(jl_max31856_read(&bus, JL_TC_K, &st, &t, &c) && st == JL_TC_RANGE);
		reg[0] = 0; CHECK(!jl_max31856_read(&bus, JL_TC_K, &st, &t, &c) && st == JL_TC_NO_ANSWER);        /* was reset */
		dead = true; CHECK(!jl_max31856_start(&bus, JL_TC_K) && !jl_max31856_read(&bus, JL_TC_K, &st, &t, &c)); dead = false;
	}

	/* 28 V at 1 Mohm and 6.2 kohm, and 10 A out of 90 */
	k = (int)(28 * 6.2 / 1006.2 / 0.25 * 27500 + 0.5);
	reg[0x2A] = (uint8_t)k; reg[0x2B] = (uint8_t)(k >> 8); reg[0x2C] = (uint8_t)(-3056); reg[0x2D] = (uint8_t)(-3056 >> 8);
	CHECK(jl_acs37800_read(&bus, 1006.2f / 6.2f, 90, &v, &a)); NEAR(v, 28, 0.01); NEAR(a, -10, 0.01);
	dead = true; CHECK(!jl_acs37800_read(&bus, 1, 90, &v, &a)); dead = false;

	/* the answer to a request comes one word later */
	jl_adc128_request(tx);
	for (k = 0; k < 8; k++) {
		int channel = tx[2 * k] >> 3 & 7;
		CHECK(channel == k);
		rx[2 * k + 2] = (uint8_t)(k + 1); rx[2 * k + 3] = (uint8_t)(0x10 * k);
	}
	CHECK(jl_adc128_result(rx, in));
	for (k = 0; k < 8; k++) CHECK(in[k] == ((k + 1) << 8 | 0x10 * k));
	memset(rx, 0xFF, sizeof rx); CHECK(!jl_adc128_result(rx, in));

	/* NTC 10 kohm, beta 3950, 10 kohm to the supply */
	CHECK(jl_ntc_celsius(0.5f, 1e4f, 1e4f, 3950, &t)); NEAR(t, 25, 1e-3);
	for (k = -30; k <= 130; k += 10) {
		double r = 1e4 * exp(3950 * (1 / (k + 273.15) - 1 / 298.15));
		CHECK(jl_ntc_celsius((float)(r / (r + 1e4)), 1e4f, 1e4f, 3950, &t)); NEAR(t, k, 0.05);
	}
	CHECK(!jl_ntc_celsius(0, 1e4f, 1e4f, 3950, &t) && !jl_ntc_celsius(1, 1e4f, 1e4f, 3950, &t) && !jl_ntc_celsius(NAN, 1e4f, 1e4f, 3950, &t));
	CHECK(!jl_ntc_celsius(0.5f, 0, 1e4f, 3950, &t));
}

/* ---------------------------------------------------------------- settings */
static float a_, b_, c_, d_;
static const jl_param T[] = {
	{ "g.a", "rpm", 0, &a_, 100, 0, 1000, JL_PT_FLOAT, 0 }, { "g.b", "", 0, &b_, 3, 1, 9, JL_PT_INT, JL_PF_STOPPED },
	{ "g.c", "", 0, &c_, 1, 0, 1, JL_PT_BOOL, 0 }, { "h.d", "", "x|y|z", &d_, 2, 0, 2, JL_PT_CHOICE, 0 }
};
static uint8_t eeprom[2048];
static uint32_t writes_left;
static bool er(void *c, uint32_t a, uint8_t *d, uint32_t n) { (void)c; if (a + n > sizeof eeprom) return false; memcpy(d, eeprom + a, n); return true; }
static bool ew(void *c, uint32_t a, const uint8_t *d, uint32_t n)
{
	(void)c;
	while (n--) { if (!writes_left) return false; writes_left--; eeprom[a++] = *d++; }
	return true;
}

static void test_param(void)
{
	jl_store_io io = { 0, er, ew };
	jl_store_place at = { 256, 300 };
	uint8_t d[256], e[256], f[256];
	uint32_t n, k;

	CHECK(jl_param_table_error(T, 4) == 0);
	jl_param_defaults(T, 4);
	CHECK(a_ == 100 && d_ == 2);
	CHECK(jl_param_find(T, 4, "h.d") == 3 && jl_param_find(T, 4, "h") == -1);
	CHECK(jl_param_set(T, 4, 0, 1001, false) == JL_PARAM_RANGE && jl_param_set(T, 4, 0, NAN, false) == JL_PARAM_RANGE && a_ == 100);
	CHECK(jl_param_set(T, 4, 1, 2.5f, false) == JL_PARAM_RANGE && jl_param_set(T, 4, 1, 5, true) == JL_PARAM_LOCKED);
	CHECK(jl_param_set(T, 4, 1, 5, false) == JL_PARAM_OK && b_ == 5);
	CHECK(jl_param_set(T, 4, 4, 0, false) == JL_PARAM_UNKNOWN && jl_param_set(T, 4, -1, 0, false) == JL_PARAM_UNKNOWN);
	jl_param_set(T, 4, 0, 777, false);
	n = jl_param_save(T, 4, d, sizeof d);
	CHECK(n == 32 && jl_param_save(T, 4, e, 31) == 0);
	jl_param_defaults(T, 4);
	CHECK(jl_param_load(T, 4, d, n) == 4 && a_ == 777 && b_ == 5);
	jl_param_defaults(T, 4);
	CHECK(jl_param_load(T + 1, 3, d, n) == 3 && a_ == 100 && b_ == 5);       /* another version of the table */
	d[7] = 0x7F; CHECK(jl_param_load(T, 4, d, n) == 3);                      /* value out of range */

	/* power fails at every possible byte of a write: the old or the new record, never rubbish */
	memset(eeprom, 0xFF, sizeof eeprom);
	CHECK(jl_store_read(&io, &at, f, sizeof f) == 0);
	for (k = 0; k < 100; k++) { d[k] = (uint8_t)k; e[k] = (uint8_t)(200 - k); }
	writes_left = 1000000;
	CHECK(jl_store_write(&io, &at, d, 100) && jl_store_read(&io, &at, f, sizeof f) == 100 && !memcmp(d, f, 100));
	for (k = 0; k < 130; k++) {
		bool done;
		writes_left = k;
		done = jl_store_write(&io, &at, k & 1 ? e : d, 100);
		CHECK(done == (k >= 116));
		n = jl_store_read(&io, &at, f, sizeof f);
		CHECK(n == 100 && (!memcmp(d, f, 100) || !memcmp(e, f, 100)));
		if (done) CHECK(!memcmp(k & 1 ? e : d, f, 100));
	}
	for (k = 0; k < 256; k++) CHECK(eeprom[k] == 0xFF);
	for (k = 256 + 600; k < 2048; k++) CHECK(eeprom[k] == 0xFF);
	writes_left = 100000;
	CHECK(!jl_store_write(&io, &at, d, 285));
}

/* Table of the standard (NIST, IEC 60584), mV */
static void test_type_k(void)
{
	static const struct { double t, mv; } table[] = { { -40, -1.527 }, { 0, 0 }, { 25, 1.000 }, { 100, 4.096 }, { 200, 8.138 }, { 300, 12.209 },
		{ 400, 16.397 }, { 500, 20.644 }, { 600, 24.905 }, { 700, 29.129 }, { 800, 33.275 }, { 900, 37.326 }, { 1000, 41.276 },
		{ 1100, 45.119 }, { 1200, 48.838 } };
	int i;

	for (i = 0; i < 15; i++) {
		NEAR(jl_tc_k_celsius((float)table[i].mv), table[i].t, 0.1);
		NEAR(jl_tc_k_mv((float)table[i].t), table[i].mv, 0.004);
	}
	for (i = -50; i < 1300; i += 13)
		NEAR(jl_tc_k_celsius(jl_tc_k_mv((float)i)), (double)i, 0.05);
	CHECK(jl_tc_k_celsius(500) < 1380 && jl_tc_k_celsius(-500) > -210);
}

int main(void)
{
	test_vibe();
	test_type_k();
	test_sensors();
	test_rtd();
	test_param();
	test_eeprom();
	test_chips();
	printf("sense and param: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
