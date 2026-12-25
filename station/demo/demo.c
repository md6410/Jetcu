/*
 * The ECU program with the simulated engine, for the browser (WebAssembly).
 * The page talks to it with the same messages as to the real ECU.
 */
#include "ecu_app.h"
#include "sim/ecu_sim.h"
#include "update/jl_update.h"

#define EXPORT(name) __attribute__((export_name(#name)))

static ecu_app app;
static ecu_sim sim;
static ecu_measure m;
static ecu_drive d;
static uint8_t in[1024], out[65536], eeprom[32768];
static uint32_t out_len, now;

void *memcpy(void *to, const void *from, unsigned long n);
void *memset(void *to, int v, unsigned long n);
__attribute__((no_builtin)) void *memcpy(void *to, const void *from, unsigned long n)
{
	char *t = to;
	const char *f = from;
	while (n--) *t++ = *f++;
	return to;
}
__attribute__((no_builtin)) void *memset(void *to, int v, unsigned long n)
{
	char *t = to;
	while (n--) *t++ = (char)v;
	return to;
}

static bool to_station(void *c, const uint8_t *p, uint32_t n)
{
	(void)c;
	if (out_len + n > sizeof out)
		return false;
	memcpy(out + out_len, p, n);
	out_len += n;
	return true;
}
#ifdef CAN_FOR_TESTS                             /* station/test/esp32: messages as Linux writes them, 16 bytes each */
static uint8_t can[400][16];
static uint32_t can_n, can_free;             /* can_free: places for the station, as on the board */
static uint32_t can_room(void *c) { (void)c; return can_free; }
static bool to_can(void *c, uint32_t id, bool e, const uint8_t *p, uint8_t n)
{
	uint8_t *f = can[can_n];
	int i;
	(void)c;
	if (can_n >= sizeof can / sizeof *can || (id == ECU_CAN_TO_STATION && !can_free))
		return false;
	if (id == ECU_CAN_TO_STATION)
		can_free--;
	memset(f, 0, 16);
	for (i = 0; i < 4; i++) f[i] = (uint8_t)((id | (e ? 0x80000000u : 0u)) >> 8 * i);
	f[4] = n;
	memcpy(f + 8, p, n);
	can_n++;
	return true;
}
EXPORT(can_output) uint8_t *can_output(void) { return can[0]; }
EXPORT(can_taken) uint32_t can_taken(void) { uint32_t n = can_n; can_n = 0; return n; }
EXPORT(can_space) void can_space(uint32_t n) { can_free = n; }
EXPORT(can_feed) void can_feed(uint32_t id, int extended, uint32_t n) { ecu_can_rx(&app, id, extended != 0, in, (uint8_t)n); }
#else
static bool to_can(void *c, uint32_t id, bool e, const uint8_t *p, uint8_t n) { (void)c; (void)id; (void)e; (void)p; (void)n; return true; }
#endif
static bool to_serial(void *c, const uint8_t *p, uint32_t n) { (void)c; (void)p; (void)n; return true; }
static bool er(void *c, uint32_t at, uint8_t *p, uint32_t n) { (void)c; if (at + n > sizeof eeprom) return false; memcpy(p, eeprom + at, n); return true; }
static bool ew(void *c, uint32_t at, const uint8_t *p, uint32_t n) { (void)c; if (at + n > sizeof eeprom) return false; memcpy(eeprom + at, p, n); return true; }

/* An update as on the board: the program in here stays the same, only its name changes. */
static uint8_t file[512 * 1024];
static char version[32] = "demo", before[32];
static uint32_t away;                        /* steps until the ECU is back after a restart */
static const char *check(void *c, const uint8_t *f, uint32_t n) { (void)c; return jl_image_error(f, n, 0x70020000u, "V7"); }
static const char *install(void *c, const uint8_t *f, uint32_t n);
static ecu_update update = { file, sizeof file, version, 0, 0, false, check, install };
static const char *install(void *c, const uint8_t *f, uint32_t n)
{
	char old;
	int i;
	(void)c; (void)n;
	for (i = 0; i < 32; i++) {
		old = version[i];
		version[i] = f ? (char)f[32 + i] : before[i];
		before[i] = old;
	}
	update.previous = before;
	update.trial = true;
	away = 200;
	return 0;
}

EXPORT(input) uint8_t *input(void) { return in; }
EXPORT(output) uint8_t *output(void) { return out; }
EXPORT(memory_chip) uint8_t *memory_chip(void) { return eeprom; }      /* 32 KB, kept by the page */

EXPORT(taken) uint32_t taken(void) { uint32_t n = out_len; out_len = 0; return n; }

EXPORT(boot) void boot(int clean)
{
	static ecu_io io;
	uint32_t i;
	io.can = to_can; io.serial = to_serial; io.station = to_station; io.store.read = er; io.store.write = ew;
#ifdef CAN_FOR_TESTS
	io.can_room = can_room;
#endif
	if (clean) {
		for (i = 0; i < sizeof eeprom; i++) eeprom[i] = 255;
		ecu_sim_init(&sim);
	}
	now += 1000;
	io.update = &update;
	io.name = "Jetcu V7";
	ecu_init(&app, &io);
	if (clean) {                             /* the demo can start at once */
		(void)ecu_set(&app, "engine.confirmed", 1.0f);
		(void)ecu_set(&app, "engine.thrust_max", 100.0f);
		app.unsaved = false;
	}
}

EXPORT(feed) void feed(uint32_t n) { if (!away) ecu_station_rx(&app, in, n); }

EXPORT(run) void run(uint32_t steps)         /* of 10 ms */
{
	while (steps--) {
		float g[80][3];
		if (away) {
			if (--away == 0) {
				now = 0;
				boot(0);
			}
			continue;
		}
		if (update.trial && now > 10000u && app.station_seen) {
			update.trial = false;
			update.result = ECU_UPDATE_DONE;
			app.send_update = true;
		}
		ecu_sim_step(&sim, &app.active, &d, 0.01f, &m);
		ecu_sim_acceleration(&sim, &app.active, g, 80);
		ecu_acceleration(&app, (const float (*)[3])g, 80, m.rpm.value);
		now += 10;
		ecu_step(&app, &m, now, &d);
	}
}

/* What the visitor changes at the simulated engine */
EXPORT(change) void change(int what, float v)
{
	switch (what) {
	case 0: sim.imbalance = v; break;
	case 1: sim.rub = v; break;
	case 2: sim.bearing = v; break;
	case 3: sim.air_pa = v; break;
	case 4: sim.air_c = v; break;
	case 5: sim.no_light = v > 0.5f; break;
	case 6: sim.flame_out = v > 0.5f; break;
	case 7: sim.rpm_lost = v > 0.5f; break;
	case 8: sim.egt_lost = v > 0.5f; break;
	case 9: sim.starter_dead = v > 0.5f; break;
	case 10: sim.pump_dead = v > 0.5f; break;
	case 11: sim.load = v; break;
	case 12: sim.rc_us = v; break;
	case 13: sim.battery = v; break;
	case 14: sim.knob_v = v; break;
	case 15: sim.closed = v > 0.5f; break;
	default: break;
	}
}
