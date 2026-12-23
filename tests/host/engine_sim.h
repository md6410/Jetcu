/* A rough engine model for the tests. It has the right shape (more fuel gives more
 * speed and heat, a rotor needs help below self-sustaining speed), but it is not
 * fitted to any real engine. */
#ifndef ENGINE_SIM_H
#define ENGINE_SIM_H

#include "jetcu_core.h"

typedef struct {
	const jc_profile *p;
	float n;             /* speed, 1 = maximum */
	float egt, separator_rpm, heat_time;
	bool lit;

	/* Things that can go wrong */
	bool no_light, starter_dead, separator_dead, oil_dead, generator_dead, flame_out;
	bool pump_stuck;     /* pump ignores the command and gives full fuel */
	bool valve_stuck;    /* fuel valve does not close */
	float extra_heat;
	float air;           /* density of the air, 1 = standard */
} engine_sim;

static inline void sim_init(engine_sim *s, const jc_profile *p)
{
	static const engine_sim empty;
	*s = empty;
	s->p = p;
	s->egt = 15.0f;
	s->air = 1.0f;
}

static inline void sim_step(engine_sim *s, const jc_outputs *o, float dt)
{
	float fuel = o->fuel_valve || s->valve_stuck ? (s->pump_stuck ? 1.0f : o->fuel) : 0.0f;
	float need = 0.04f + 0.76f * s->n * s->n, target, dn;

	if (s->n < 0.2f)
		need += 0.12f * (1.0f - s->n / 0.2f);
	if (s->n < 0.02f)
		need *= s->n / 0.02f;

	need *= s->air;                  /* the load of the compressor */

	if (fuel < 0.02f * s->air || s->flame_out) {
		s->lit = false;
		s->heat_time = 0.0f;
	} else if (!s->lit && o->igniter && !s->no_light && s->n > 0.03f) {
		s->heat_time += dt;
		s->lit = s->heat_time > 1.0f;
	}

	dn = 1.0f * ((s->lit ? fuel : 0.0f) - need);
	if (o->starter_rpm > 0.0f && !s->starter_dead) {
		float pull = 5.0f * (o->starter_rpm / s->p->max_rpm - s->n) + need;
		dn += pull < 0.0f ? 0.0f : (pull > 0.25f ? 0.25f : pull);
	}
	s->n += dn * dt;
	if (s->n < 0.0f)
		s->n = 0.0f;

	target = 15.0f + (s->lit ? 900.0f * fuel / (s->air * (0.15f + 0.85f * s->n)) + s->extra_heat : 0.0f);
	/* Without flame the metal only cools with the air that flows through. */
	s->egt += (target - s->egt) * dt * (s->lit ? 1.0f : 0.02f + 3.0f * s->n);

	target = s->separator_dead ? 0.0f : o->separator_rpm;
	s->separator_rpm += (target - s->separator_rpm) * dt * 2.0f;
}

static inline void sim_read(const engine_sim *s, jc_inputs *in)
{
	in->rpm.value = s->n * s->p->max_rpm;
	in->rpm.valid = true;
	in->egt.value = s->egt;
	in->egt.valid = true;
	in->separator_rpm = s->separator_rpm;
	in->oil_pressure = s->separator_rpm > 0.5f * s->p->separator_rpm && !s->oil_dead;
	in->bus_v.value = s->generator_dead ? 0.0f : 90.0f * s->n;
	in->bus_v.valid = true;
	in->battery_v.value = 28.0f;
	in->battery_v.valid = true;
	in->air_pa.value = 101325.0f * s->air;
	in->air_c.value = 15.0f;
	in->air_pa.valid = in->air_c.valid = true;
}

#endif
