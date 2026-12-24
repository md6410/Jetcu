/* The rules of the station: who may do what. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bridge.h"

static int checks, failures;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)

static uint8_t got[4096];
static uint32_t got_n;
static int calls;
static void to_ecu(void *c, const uint8_t *d, uint32_t n) { (void)c; memcpy(got, d, n); got_n = n; calls++; }

static bridge b;
static bool pass(int client, uint8_t type, const uint8_t *d, uint32_t n)
{
	uint8_t f[JL_LINK_MAX + JL_LINK_EXTRA];
	calls = 0;
	bridge_data(&b, client, f, jl_link_build(f, type, 7, d, n));
	return calls == 1;
}

int main(void)
{
	static const uint8_t start[5] = { 2, 0, 0, 0x80, 0x3F }, stop[5] = { 1, 0, 0, 0x80, 0x3F }, set[6] = { 1 };
	static const uint8_t reading[] = { 0x81, 0x82, 0x84, 0x85, 0x89 }, writing[] = { 0x83, 0x87, 0x88, 0x8A };
	unsigned i;
	int k;

	/* factory password: look and STOP only */
	bridge_init(&b, true, to_ecu, 0);
	CHECK(!pass(0, 0x81, 0, 0));                 /* not connected */
	bridge_open(&b, 0);
	CHECK(b.holder == -1 && !bridge_take(&b, 0));
	for (i = 0; i < sizeof reading; i++) CHECK(pass(0, reading[i], set, 4));
	for (i = 0; i < sizeof writing; i++) CHECK(!pass(0, writing[i], set, 6));
	CHECK(!pass(0, 0x86, start, 5));
	CHECK(pass(0, 0x86, stop, 5) && got[6] == 1 && got[10] == 0 && got_n == 13);

	/* two pages */
	bridge_init(&b, false, to_ecu, 0);
	bridge_open(&b, 0); bridge_open(&b, 1);
	CHECK(b.holder == 0 && pass(0, 0x86, start, 5) && pass(0, 0x83, set, 6));
	for (i = 0; i < sizeof writing; i++) CHECK(!pass(1, writing[i], set, 6) && pass(0, writing[i], set, 6));
	CHECK(!pass(1, 0x86, start, 5) && pass(1, 0x86, stop, 5) && !pass(1, 0x99, set, 6));
	CHECK(bridge_take(&b, 1) && pass(1, 0x86, start, 5) && !pass(0, 0x86, start, 5));
	bridge_close(&b, 1);
	CHECK(b.holder == -1 && !pass(0, 0x86, start, 5) && bridge_take(&b, 0) && !bridge_take(&b, 1));
	bridge_close(&b, 0); bridge_open(&b, 2); CHECK(b.holder == 2);
	bridge_open(&b, 9); bridge_close(&b, -1); bridge_data(&b, 9, start, 5); CHECK(!bridge_take(&b, 9));

	/* rubbish and a frame in pieces */
	srand(1); calls = 0;
	for (k = 0; k < 200000; k++) { uint8_t x = (uint8_t)rand(); bridge_data(&b, 2, &x, 1); }
	{ uint8_t f[64]; uint32_t n = jl_link_build(f, 0x86, 1, start, 5), m; for (k = 0; k < 600; k++) { uint8_t z = 0; bridge_data(&b, 2, &z, 1); } calls = 0; for (m = 0; m < n; m++) bridge_data(&b, 2, f + m, 1); CHECK(calls == 1 && memcmp(got, f, n) == 0); }

	/* the speed of the CAN bus comes with the state of the ECU */
	{
		static const uint8_t good[] = { 0, 'n', 'o', 0, 0xF4, 1 }, cut[] = { 0, 'n', 'o', 0, 9 }, bare[] = { 0, 'n' };
		static const struct { const uint8_t *d; uint32_t n, kbit; uint8_t type; } t[] = { { good, 6, 0, 3 }, { good, 6, 500, 13 },
			{ cut, 5, 500, 13 }, { bare, 2, 500, 13 }, { good, 0, 500, 13 }, { good + 3, 3, 500, 13 } };
		b.can_kbit = 0;
		for (i = 0; i < sizeof t / sizeof t[0]; i++) {
			uint8_t f[64]; uint32_t m, n = jl_link_build(f, t[i].type, 0, t[i].d, t[i].n);
			static jl_link l;
			for (m = 0; m < n; m++) if (jl_link_byte(&l, f[m])) bridge_from_ecu(&b, &l);
			CHECK(b.can_kbit == t[i].kbit && !b.running);
		}
		for (i = 0; i < 3; i++) {                /* and whether the engine runs, see restart_allowed() */
			static const uint8_t flags[3] = { 64 | 15, 191, 64 };
			uint8_t d[4] = { flags[i], 0, 0xF4, 1 }, f[64]; uint32_t m, n = jl_link_build(f, 13, 0, d, 4);
			static jl_link l;
			for (m = 0; m < n; m++) if (jl_link_byte(&l, f[m])) bridge_from_ecu(&b, &l);
			CHECK(b.running == (i != 1) && b.can_kbit == 500);
		}
	}

	CHECK(bridge_origin_ok("192.168.4.1", "http://192.168.4.1"));
	CHECK(!bridge_origin_ok("192.168.4.1", "http://evil.example") && !bridge_origin_ok("evil.example", "http://evil.example"));
	CHECK(!bridge_origin_ok("192.168.4.1", 0) && !bridge_origin_ok(0, "http://192.168.4.1") && !bridge_origin_ok("192.168.4.1", "http://192.168.4.1.evil.example"));
	CHECK(!bridge_wifi_error("Jet", "long enough 1", "factory pass") && bridge_wifi_error("", "long enough 1", "x") && bridge_wifi_error("Jet", "short", "x"));
	CHECK(bridge_wifi_error("Jet", "factory pass", "factory pass") && bridge_wifi_error("Jet", "bad\nletters here", "x"));
	printf("station bridge: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
