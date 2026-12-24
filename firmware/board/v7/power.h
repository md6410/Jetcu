/*
 * The order in which board V7 gets its power: capacitors through the precharge resistors,
 * main switch, gate drivers. Only logic, no hardware access.
 */
#ifndef POWER_H
#define POWER_H

#include "jetcu_core.h"

typedef enum { POWER_CHARGE = 0, POWER_CLOSE, POWER_GATE, POWER_READY, POWER_PAUSE, POWER_FAILED } power_state;

typedef struct {
	jc_signal battery, bus, gate;    /* V: at the terminals, behind the switch, 12 V of the drivers */
	bool gate_good;                  /* PG_12V */
} power_in;

typedef struct {
	power_state state;
	float t, t_ok, t_bad, last_bus, slow_t;
	int tries;
	bool steady;
	const char *error;               /* 0: nothing wrong so far */
	bool precharge, main_switch, gate_12v;     /* outputs */
} power;

/* Call every 10 ms or so. True: the motors may run */
bool power_step(power *p, const power_in *in, float dt);

#endif
