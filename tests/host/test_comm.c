/* Protocol tables, frames and the ready protocols. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "comm/jl_link.h"
#include "comm/jl_turbine.h"

static int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)
#define NEAR(a, b, tol) do { double a_ = (a), b_ = (b); checks++; if (!(fabs(a_ - b_) <= (tol))) { failures++; \
	printf("%s:%d: %s = %g, expected %g\n", __FILE__, __LINE__, #a, a_, b_); } } while (0)

/* A side of a link: its signals, and what it has sent */
typedef struct {
	float s[JL_S_COUNT];
	bool was_set[JL_S_COUNT];
	uint8_t bytes[4096];
	uint32_t n;
	struct { uint32_t id; uint8_t d[64], len; } frame[256];
	int frames;
	bool full;
} side;

static float get(void *c, uint16_t i) { return i < JL_S_COUNT ? ((side *)c)->s[i] : 0; }
static void set(void *c, uint16_t i, float v)
{
	if (i < JL_S_COUNT) { ((side *)c)->s[i] = v; ((side *)c)->was_set[i] = true; }
}
static bool send(void *ctx, uint32_t id, bool ext, const uint8_t *d, uint8_t len)
{
	side *c = ctx;
	(void)ext;
	if (c->full || c->frames >= 256 || c->n + len > sizeof c->bytes)
		return false;
	memcpy(c->bytes + c->n, d, len);
	c->n += len;
	c->frame[c->frames].id = id;
	c->frame[c->frames].len = len;
	memcpy(c->frame[c->frames++].d, d, len);
	return true;
}
static jl_proto_io io(side *s) { jl_proto_io i = { s, get, set, send }; return i; }

static void test_crc(void)
{
	const uint8_t *t = (const uint8_t *)"123456789";     /* published check values */
	CHECK(jl_crc(JL_CRC_8_MAXIM, t, 9) == 0xA1);
	CHECK(jl_crc(JL_CRC_8_CCITT, t, 9) == 0xF4);
	CHECK(jl_crc(JL_CRC_16_MODBUS, t, 9) == 0x4B37);
	CHECK(jl_crc(JL_CRC_16_CCITT, t, 9) == 0x29B1);
	CHECK(jl_crc(JL_CRC_SUM8, t, 9) == 0xDD);
	CHECK(jl_crc(JL_CRC_XOR8, t, 9) == 0x31);
}

/* The bytes as Swiwin's own program reads them, written again by hand here. */
static void test_swiwin(void)
{
	static side ecu, box;
	jl_proto e, b;
	jl_proto_io ie = io(&ecu), ib = io(&box);
	uint32_t t, k;
	bool seen[16] = { false };

	memset(&ecu, 0, sizeof ecu); memset(&box, 0, sizeof box);
	CHECK(jl_protocol_error(&jl_swiwin) == 0);
	CHECK(jl_proto_init(&e, &jl_swiwin, &ie, true));
	CHECK(jl_proto_init(&b, &jl_swiwin, &ib, false));
	ecu.s[JL_S_RPM] = 98760; ecu.s[JL_S_EGT] = 612; ecu.s[JL_S_PHASE] = JL_P_RUN; ecu.s[JL_S_FAULT] = -1;
	ecu.s[JL_S_V_BATTERY] = 11.4f; ecu.s[JL_S_V_PUMP] = 6.2f; ecu.s[JL_S_THROTTLE] = 73; ecu.s[JL_S_P_AMBIENT] = 98.4f;
	ecu.s[JL_S_I_SUPPLY] = 12.3f; ecu.s[JL_S_THRUST] = 187; ecu.s[JL_S_FUEL_FLOW] = 640; ecu.s[JL_S_FUEL_USED] = 12300;
	ecu.s[JL_S_ERPM_MAX] = 125000; ecu.s[JL_S_CMD_SWITCH] = JL_SWITCH_START;
	for (t = 0; t < 1000; t += 10)
		jl_proto_step(&e, t);
	CHECK(ecu.n % 7 == 0 && ecu.n > 300);
	for (k = 0; k + 7 <= ecu.n; k += 7) {
		const uint8_t *B = ecu.bytes + k;
		int id = B[0] & 0x0F;
		CHECK((B[0] & 0xF0) == 0xF0);
		CHECK((B[1] | B[2] << 8) == 9876);
		CHECK(jl_crc(JL_CRC_8_MAXIM, B, 6) == B[6]);
		seen[id] = true;
		if (id == 1) {
			CHECK((B[3] & 0x1F) == 11);
			CHECK((((B[3] & 0xE0) >> 5) | ((B[4] & 3) << 3)) == 0);
			CHECK((((B[4] & 0x1C) << 6) | B[5]) - 50 == 612);
			CHECK((B[4] & 0x60) >> 5 == 2);
		} else if (id == 2) {
			CHECK(B[4] == 114 && B[5] == 62);
		} else if (id == 3) {
			CHECK(B[3] == 73 && ((B[5] << 8 | B[4]) * 2) == 98400);
		} else if (id == 4) {
			CHECK(((B[4] << 8 | B[3]) & 0x1FF) == 123);
			CHECK(((B[5] | ((B[4] & 0xFE) << 7)) & 0x7FFF) == 191);
		} else if (id == 6) {
			CHECK(B[3] == 125);
		} else if (id == 7) {
			CHECK(((B[3] | B[4] << 8) & 0x3FF) == 64);
			CHECK((((B[4] >> 2) | (B[5] << 6)) & 0x3FFF) == 123);
		}
	}
	CHECK(seen[1] && seen[2] && seen[3] && seen[4] && seen[6] && seen[7]);

	/* the other side reads all of it, also with rubbish in between */
	jl_proto_serial(&b, (const uint8_t *)"\xF1\x00\xFF\x13", 4);
	for (k = 0; k < ecu.n; k += 5)
		jl_proto_serial(&b, ecu.bytes + k, ecu.n - k < 5 ? ecu.n - k : 5);
	NEAR(box.s[JL_S_RPM], 98760, 0); NEAR(box.s[JL_S_EGT], 612, 0.1); NEAR(box.s[JL_S_PHASE], JL_P_RUN, 0);
	NEAR(box.s[JL_S_FAULT], -1, 0); NEAR(box.s[JL_S_THRUST], 187, 1); NEAR(box.s[JL_S_FUEL_USED], 12300, 0.1);
	CHECK(b.skipped_bytes <= 8);

	/* commands: control box -> ECU */
	jl_proto_step(&b, 90000);
	for (k = 0; k <= 1000; k += 125) {
		box.n = 0; box.frames = 0;
		box.s[JL_S_CMD_SWITCH] = JL_SWITCH_READY; box.s[JL_S_CMD_THROTTLE] = (float)k * 0.1f;
		jl_proto_step(&b, 100000 + k * 10);
		CHECK(box.n == 4);
		CHECK(box.bytes[0] == 0xFF && box.bytes[1] == ((1 << 4) | (2 << 2) | (k >> 8 & 3)) && box.bytes[2] == (k & 0xFF));
		CHECK(box.bytes[3] == jl_crc(JL_CRC_8_MAXIM, box.bytes + 1, 2));
		jl_proto_serial(&e, box.bytes, 4);
		NEAR(ecu.s[JL_S_CMD_THROTTLE], k * 0.1, 0.051);
		CHECK(ecu.s[JL_S_CMD_SWITCH] == JL_SWITCH_READY);
		box.bytes[2] ^= 1;
		ecu.s[JL_S_CMD_THROTTLE] = -5;
		jl_proto_serial(&e, box.bytes, 4);
		CHECK(ecu.s[JL_S_CMD_THROTTLE] == -5);           /* a wrong check value changes nothing */
	}
}

static void test_tables(void)
{
	/* every kind of field, there and back with random values */
	static const jl_field f[] = {
		{ 0, 0, 0, 8, 0, JL_F_CONST, 0, 0x55, 0 }, { 1, 1, 0, 32, 0, JL_F_FLOAT | JL_F_BE, 0, 1, 0 },
		{ 2, 5, 3, 12, 0, JL_F_SIGNED, 0, 0.5f, 10 }, { 3, 7, 0, 24, 0, JL_F_BE, 0, 2, -100 },
		{ 4, 10, 0, 32, 0, JL_F_FLOAT, 0, 1, 0 }, { 5, 14, 0, 4, 0, JL_F_MORE, 0, 1, 0 }, { 5, 15, 4, 4, 4, JL_F_SIGNED, 0, 1, 0 },
		{ 6, 16, 0, 32, 0, JL_F_SIGNED | JL_F_BE, 0, 1, 0 }
	};
	static jl_message m[1] = { { 0, 10, 0, 8, JL_M_FROM_ECU, 22, JL_CRC_16_MODBUS, 0 } };
	static jl_protocol p = { "t", false, 1, 115200, m, f, 0, 1, 8, 0 };
	static side a, b;
	static jl_user_protocol u;
	static uint8_t blob[4096];
	jl_proto x, y;
	jl_proto_io ia = io(&a), ib = io(&b);
	uint32_t n, len;
	int k;

	for (k = JL_CRC_16_MODBUS; k <= JL_CRC_16_CCITT; k++) {
		m[0].crc = (uint8_t)k;
		CHECK(jl_protocol_error(&p) == 0);
		CHECK(jl_proto_init(&x, &p, &ia, true) && jl_proto_init(&y, &p, &ib, false));
		srand(4);
		for (n = 0; n < 20000; n++) {
			a.s[1] = (float)rand() / 1000.0f - 1e5f; a.s[2] = 10 + 0.5f * (float)(rand() % 4096 - 2048);
			a.s[3] = -100 + 2 * (float)(rand() % 0x7FFFFF); a.s[4] = 1.0f / (float)(rand() % 1000 + 1);
			a.s[5] = (float)(rand() % 16); a.s[6] = (float)(rand() % 2000000 - 1000000);
			a.n = 0; a.frames = 0;
			jl_proto_step(&x, n * 10);
			CHECK(a.n == 22);
			jl_proto_serial(&y, a.bytes, a.n);
			CHECK(memcmp(&a.s[1], &b.s[1], 6 * sizeof(float)) == 0);
		}
		CHECK(y.received == 20000 && y.skipped_bytes == 0);
	}
	/* limits instead of overflow, and no number instead of rubbish */
	a.s[2] = 1e9f; a.s[3] = -1e9f; a.s[5] = -1e9f; a.s[6] = 1e20f; a.s[1] = 0; a.s[4] = 0;
	a.n = 0; a.frames = 0; jl_proto_step(&x, 1000000); jl_proto_serial(&y, a.bytes, a.n);
	NEAR(b.s[2], 10 + 0.5 * 2047, 0); NEAR(b.s[3], -100, 0); NEAR(b.s[5], 0, 0); CHECK(b.s[6] > 2.1e9f);
	b.s[4] = 7;
	a.s[4] = NAN; a.s[2] = NAN;
	a.n = 0; a.frames = 0; jl_proto_step(&x, 1000010); jl_proto_serial(&y, a.bytes, a.n);
	CHECK(b.s[4] == 7 && b.s[2] == 10);

	/* stored and loaded again: the same table */
	{
		const jl_protocol *all[3] = { &jl_swiwin, &jl_turbine_can, &p };
		for (k = 0; k < 3; k++) {
			uint32_t cut;
			len = jl_protocol_store(all[k], blob, sizeof blob);
			CHECK(len > 100);
			CHECK(jl_user_protocol_load(&u, blob, len) == 0);
			CHECK(u.def.message_count == all[k]->message_count && !memcmp(u.messages, all[k]->messages,
				sizeof(jl_message) * all[k]->message_count));
			CHECK(!memcmp(u.fields, all[k]->fields, sizeof(jl_field) * all[k]->field_count));
			CHECK(!strcmp(u.name, all[k]->name));
			for (cut = 0; cut < len; cut++)
				CHECK(jl_user_protocol_load(&u, blob, cut) != 0);
			CHECK(jl_protocol_store(all[k], blob, len - 1) == 0);
			/* damaged descriptions are refused, or are at least harmless */
			for (n = 0; n < 20000; n++) {
				static uint8_t bad[4096];
				uint8_t junk[64];
				int j;
				memcpy(bad, blob, len);
				bad[4 + (uint32_t)rand() % (len - 4)] = (uint8_t)rand();
				if (jl_user_protocol_load(&u, bad, len))
					continue;
				CHECK(jl_proto_init(&y, &u.def, &ib, rand() & 1));
				b.n = 0; b.frames = 0;
				for (j = 0; j < 64; j++) junk[j] = (uint8_t)(rand() & 3 ? rand() : u.def.can ? 0 : (int)blob[90 + j]);
				jl_proto_step(&y, 0); jl_proto_step(&y, 70000);
				if (u.def.can) for (j = 0; j < 6; j++) jl_proto_can(&y, u.messages[j % u.def.message_count].id, false, junk + 8 * j, 8);
				else jl_proto_serial(&y, junk, 64);
			}
		}
	}
}

static void test_can(void)
{
	static side a, b;
	jl_proto x, y;
	jl_proto_io ia = io(&a), ib = io(&b);
	uint32_t t;
	int k;

	CHECK(jl_protocol_error(&jl_turbine_can) == 0);
	CHECK(jl_proto_init(&x, &jl_turbine_can, &ia, true) && jl_proto_init(&y, &jl_turbine_can, &ib, false));
	a.s[JL_S_RPM] = 123456; a.s[JL_S_EGT] = -12.3f; a.s[JL_S_FAULT] = -1; a.s[JL_S_THROTTLE] = 44.5f; a.s[JL_S_V_BATTERY] = 27.93f;
	a.s[JL_S_T_BOARD] = -20; a.s[JL_S_TOTAL_HOURS] = 12.345f; a.s[JL_S_I_SUPPLY] = -3.4f;
	for (t = 0; t <= 200; t++)
		jl_proto_step(&x, t);
	for (k = 0; k < a.frames; k++)
		CHECK(jl_proto_can(&y, a.frame[k].id, false, a.frame[k].d, a.frame[k].len));
	NEAR(b.s[JL_S_RPM], 123456, 0); NEAR(b.s[JL_S_EGT], -12.3, 0.01); NEAR(b.s[JL_S_FAULT], -1, 0); NEAR(b.s[JL_S_THROTTLE], 44.5, 0.01);
	NEAR(b.s[JL_S_V_BATTERY], 27.93, 0.001); NEAR(b.s[JL_S_T_BOARD], -20, 0); NEAR(b.s[JL_S_TOTAL_HOURS], 12.345, 1e-4);
	NEAR(b.s[JL_S_I_SUPPLY], -3.4, 0.001);
	CHECK(!jl_proto_can(&y, 0x3A0, true, a.frame[0].d, 8));      /* other kind of identifier */
	CHECK(!jl_proto_can(&y, 0x3A0, false, a.frame[0].d, 7));
	CHECK(!jl_proto_can(&x, 0x3A0, false, a.frame[0].d, 8));     /* own messages are not commands */
	/* rate, and a blocked line does not starve any message */
	a.frames = 0; a.n = 0;
	for (t = 1000; t < 2000; t++) {
		a.full = t % 40 != 0;
		jl_proto_step(&x, t);
	}
	{
		int count[4] = { 0 };
		for (k = 0; k < a.frames; k++) count[a.frame[k].id - 0x3A0]++;
		CHECK(count[0] > 2 && count[1] > 2 && count[2] > 2 && count[3] > 2);
	}
}

static void test_canaerospace(void)
{
	static side s;
	jl_canas c;
	jl_proto_io i = io(&s);
	uint32_t t;
	int k;
	uint8_t q[8] = { 0, 0, 0, 43, 0, 0, 0, 0 };

	memset(&s, 0, sizeof s);
	s.s[JL_S_FAULT] = -1; s.s[JL_S_RPM] = 54321; s.s[JL_S_EGT] = 650; s.s[JL_S_V_BATTERY] = 27.5f; s.s[JL_S_T_INLET] = -5.5f;
	jl_canas_init(&c, &jl_tj100, &i, 16, 200);
	CHECK(jl_tj100.baud == 50000);
	CHECK(jl_canas_rx(&c, 128, q, 4));
	CHECK(s.frames == 1 && s.frame[0].id == 129 && s.frame[0].len == 8);
	CHECK(s.frame[0].d[1] == 4 && s.frame[0].d[3] == 43 && (s.frame[0].d[4] << 24 | s.frame[0].d[5] << 16 | s.frame[0].d[6] << 8 | s.frame[0].d[7]) == 54321);
	q[3] = 31;
	CHECK(jl_canas_rx(&c, 2000, q, 4) && s.frame[1].id == 2001);
	CHECK(s.frame[1].d[4] == 0x41 && s.frame[1].d[5] == 0xDC && s.frame[1].d[6] == 0 && s.frame[1].d[7] == 0);   /* 27.5 */
	CHECK(!jl_canas_rx(&c, 129, q, 4) && !jl_canas_rx(&c, 300, q, 4));
	q[0] = 9; CHECK(!jl_canas_rx(&c, 128, q, 4)); q[0] = 0;      /* for another node */
	q[3] = 99; CHECK(!jl_canas_rx(&c, 128, q, 4));               /* no such register */

	/* throttle 62.5 %, start; a measured value cannot be written */
	{
		uint8_t w[8] = { 16, 2, 103, 100, 0x42, 0x7A, 0, 0 }, st[5] = { 16, 11, 103, 60, 1 }, bad[8] = { 16, 4, 103, 43, 0, 0, 0, 1 };
		uint8_t nan_[8] = { 16, 2, 103, 100, 0x7F, 0xC0, 0, 0 };
		CHECK(jl_canas_rx(&c, 130, w, 8)); NEAR(s.s[JL_S_CMD_THROTTLE], 62.5, 0);
		CHECK(jl_canas_rx(&c, 130, st, 5)); NEAR(s.s[JL_S_CMD_START], 1, 0);
		s.frames = 0;                            /* not written, but answered with the real value */
		CHECK(jl_canas_rx(&c, 130, bad, 8) && s.s[JL_S_RPM] == 54321 && s.frame[0].id == 131 && s.frame[0].d[6] == (54321 >> 8 & 255));
		st[2] = 100; s.s[JL_S_CMD_START] = 0; CHECK(jl_canas_rx(&c, 130, st, 5) && s.s[JL_S_CMD_START] == 0);   /* only service 103 writes */
		CHECK(!jl_canas_rx(&c, 130, nan_, 8) && s.s[JL_S_CMD_THROTTLE] == 62.5f);
		CHECK(!jl_canas_rx(&c, 130, w, 7));
	}
	/* fixed numbers and the clock, as in the V6.1 program */
	{
		uint8_t year[5] = { 16, 10, 103, 10, 26 }, date[5] = { 12, 31, 23, 59, 59 };
		s.frames = 0; q[3] = 1; CHECK(jl_canas_rx(&c, 128, q, 4) && s.frame[0].d[1] == 3 && s.frame[0].len == 8);
		CHECK(((uint32_t)s.frame[0].d[4] << 24 | s.frame[0].d[5] << 16 | s.frame[0].d[6] << 8 | s.frame[0].d[7]) == 641013211u);
		jl_canas_step(&c, 100000);
		CHECK(jl_canas_rx(&c, 2000, year, 5));
		for (k = 0; k < 5; k++) { year[3] = (uint8_t)(11 + k); year[4] = date[k]; CHECK(jl_canas_rx(&c, 2000, year, 5)); }
		jl_canas_step(&c, 101000); s.frames = 0;
		for (k = 0; k < 6; k++) { q[3] = (uint8_t)(10 + k); CHECK(jl_canas_rx(&c, 128, q, 4)); CHECK(s.frame[k].d[1] == 10 && s.frame[k].len == 5 && s.frame[k].d[4] == (k == 0 ? 27 : k < 3 ? 1 : 0)); }
		s.s[JL_S_TOTAL_HOURS] = 2; s.frames = 0; q[3] = 54; CHECK(jl_canas_rx(&c, 128, q, 4) && s.frame[0].d[6] == (7200 >> 8) && s.frame[0].d[7] == (7200 & 255));
	}
	s.s[JL_S_IO_OUT] = 0x105;
	s.frames = 0; s.n = 0;
	jl_canas_init(&c, &jl_tj100, &i, 16, 200);
	for (t = 0; t < 1000; t++)
		jl_canas_step(&c, t);
	{
		bool egt = false, speed = false;
		for (k = 0; k < s.frames; k++) {
			CHECK(s.frame[k].id >= 200 && s.frame[k].id < 217);
			if (s.frame[k].id == 201) egt = (s.frame[k].d[4] << 8 | s.frame[k].d[5]) == 650 && s.frame[k].d[1] == 6;
			/* the length of every message, one more each time in byte 3; volts x 10, FLOAT with 16 bits */
			{ static const uint8_t len[17] = { 2, 2, 2, 4, 4, 4, 4, 2, 2, 1, 1, 2, 2, 2, 4, 2, 2 }; CHECK(s.frame[k].len == 4 + len[s.frame[k].id - 200]); }
			CHECK(s.frame[k].d[0] == 16 && s.frame[k].d[2] == 0 && s.frame[k].d[3] == (k & 255));
			if (s.frame[k].id == 208) CHECK(s.frame[k].d[1] == 2 && (s.frame[k].d[4] << 8 | s.frame[k].d[5]) == 275);
			if (s.frame[k].id == 200) CHECK(s.frame[k].d[1] == 2 && (int16_t)(s.frame[k].d[4] << 8 | s.frame[k].d[5]) <= -5);
			if (s.frame[k].id == 210) CHECK(s.frame[k].d[4] == 5);
			if (s.frame[k].id == 203) speed = s.frame[k].d[7] == (54321 & 255);
		}
		CHECK(egt && speed);
		CHECK(s.frames > 50 && s.frames < 90);
	}
	s.frames = 0; s.s[JL_S_FAULT] = 22;
	jl_canas_step(&c, 1001); jl_canas_step(&c, 1002);
	CHECK(s.frame[0].id == 1 && s.frame[0].d[1] == 7 && s.frame[0].d[5] == 22);
	for (k = 1; k < s.frames; k++) CHECK(s.frame[k].id != 1);
}

static void test_link(void)
{
	static uint8_t line[200000];
	uint8_t data[JL_LINK_MAX], out[JL_LINK_MAX + JL_LINK_EXTRA];
	static jl_link l;
	uint32_t n = 0, k, sent = 0, got = 0;

	srand(1);
	for (k = 0; k < 500; k++) {          /* frames of all sizes, some damaged, rubbish in between */
		uint32_t len = (uint32_t)rand() % 200, j;
		if (k == 7) len = JL_LINK_MAX;
		for (j = 0; j < len; j++) data[j] = (uint8_t)rand();
		if (len > 20) { data[4] = 0xA5; data[5] = 0x5A; }
		len = jl_link_build(out, 7, (uint8_t)k, data, len);
		if (rand() % 10 == 0) out[(uint32_t)rand() % len] ^= 0x10; else sent++;
		memcpy(line + n, out, len); n += len;
		for (j = (uint32_t)rand() % 3; j; j--) line[n++] = rand() & 1 ? 0xA5 : 0x5A;
	}
	for (k = 0; k < n; k++)
		if (jl_link_byte(&l, line[k])) {
			CHECK(jl_link_type(&l) == 7 && jl_link_len(&l) <= JL_LINK_MAX);
			got++;
		}
	for (k = 0; k < 1100; k++) got += jl_link_byte(&l, 0);
	CHECK(got == sent);                  /* none of the good ones is lost */
	CHECK(jl_link_build(out, 0, 0, data, JL_LINK_MAX + 1) == 0);
	for (k = 0; k < 2000000; k++)
		if (jl_link_byte(&l, (uint8_t)rand())) CHECK(jl_link_len(&l) <= JL_LINK_MAX);
}

int main(int argc, char **argv)
{
	if (argc > 1 && !strcmp(argv[1], "mavlink")) {       /* for tests/check_mavlink.py */
		static side s;
		jl_proto_io i = io(&s);
		jl_mavlink m = { 42, 7, 9 };
		uint8_t out[JL_EFI_STATUS_LEN];
		uint32_t n, k;
		for (k = 0; k < JL_S_COUNT; k++) s.s[k] = (float)k + 0.5f;
		s.s[JL_S_FAULT] = -1;
		n = jl_efi_status(&m, &i, out);
		for (k = 0; k < n; k++) printf("%02x", out[k]);
		printf(" %d %d %d\n", JL_S_RPM, JL_S_EGT, JL_S_P_FUEL);
		return 0;
	}
	test_crc();
	test_swiwin();
	test_tables();
	test_can();
	test_canaerospace();
	test_link();
	printf("comm: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
