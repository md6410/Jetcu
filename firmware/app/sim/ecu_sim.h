/*
 * A simulated engine for the ECU program, for tests and for the demo of the web
 * station. It has the right shape, but is not fitted to any real engine.
 */
#ifndef ECU_SIM_H
#define ECU_SIM_H

#include "../ecu_app.h"

typedef struct {
	/* can be changed at any time */
	float air_pa, air_c, load;               /* load: extra resistance, 0 normal */
	bool no_light, flame_out, starter_dead, pump_dead, rpm_lost, egt_lost, inlet_lost, oil_dead, generator_dead;
	float imbalance;                         /* 1 = healthy */
	float rub;                               /* g at half the shaft speed */
	float bearing;                           /* g of noise */
	float rc_us;
	float knob_v;                /* throttle knob at the connector */
	bool closed;                 /* switch on pin 1 */
	float battery;                           /* V at rest */

	/* state */
	float n, egt, pump, separator, heat_s, phase;
	float metal;                             /* temperature of the electronics */
	bool lit;
	uint32_t random;
	float ident_s;
} ecu_sim;

void ecu_sim_init(ecu_sim *s);
/* Moves the engine by dt seconds and fills the measurements. */
void ecu_sim_step(ecu_sim *s, const ecu_settings *p, const ecu_drive *d, float dt, ecu_measure *m);
/* n samples of the acceleration sensor at 8 kHz */
void ecu_sim_acceleration(ecu_sim *s, const ecu_settings *p, float (*g)[3], int n);
/* What the simulated engine really vibrates at shaft speed, mm/s RMS */
float ecu_sim_vibration(const ecu_sim *s, const ecu_settings *p, float rpm);

#endif
