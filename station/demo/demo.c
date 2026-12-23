/*
 * The ECU program with the simulated engine, for the browser (WebAssembly).
 * The page talks to it with the same messages as to the real ECU.
 */
#include "ecu_app.h"
#include "sim/ecu_sim.h"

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
static bool to_can(void *c, uint32_t id, bool e, const uint8_t *p, uint8_t n) { (void)c; (void)id; (void)e; (void)p; (void)n; return true; }
static bool to_serial(void *c, const uint8_t *p, uint32_t n) { (void)c; (void)p; (void)n; return true; }
static bool er(void *c, uint32_t at, uint8_t *p, uint32_t n) { (void)c; if (at + n > sizeof eeprom) return false; memcpy(p, eeprom + at, n); return true; }
static bool ew(void *c, uint32_t at, const uint8_t *p, uint32_t n) { (void)c; if (at + n > sizeof eeprom) return false; memcpy(eeprom + at, p, n); return true; }

EXPORT(input) uint8_t *input(void) { return in; }
EXPORT(output) uint8_t *output(void) { return out; }
EXPORT(memory_chip) uint8_t *memory_chip(void) { return eeprom; }      /* 32 KB, kept by the page */

EXPORT(taken) uint32_t taken(void) { uint32_t n = out_len; out_len = 0; return n; }

EXPORT(boot) void boot(int clean)
{
	static ecu_io io;
	uint32_t i;
	io.can = to_can; io.serial = to_serial; io.station = to_station; io.store.read = er; io.store.write = ew;
	if (clean) {
		for (i = 0; i < sizeof eeprom; i++) eeprom[i] = 255;
		ecu_sim_init(&sim);
	}
	now += 1000;
	ecu_init(&app, &io);
	if (clean) {                             /* the demo can start at once */
		(void)ecu_set(&app, "engine.confirmed", 1.0f);
		(void)ecu_set(&app, "engine.thrust_max", 100.0f);
		app.unsaved = false;
	}
}

EXPORT(feed) void feed(uint32_t n) { ecu_station_rx(&app, in, n); }

EXPORT(run) void run(uint32_t steps)         /* of 10 ms */
{
	while (steps--) {
		float g[80][3];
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
