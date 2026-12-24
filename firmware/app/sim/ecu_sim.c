#include "ecu_sim.h"

static float rnd(ecu_sim *s)
{
	s->random = s->random * 1664525u + 1013904223u;
	return (float)(s->random >> 16) / 32768.0f - 1.0f;
}

void ecu_sim_init(ecu_sim *s)
{
	static const ecu_sim empty;
	*s = empty;
	s->air_pa = 101325.0f;
	s->air_c = 15.0f;
	s->imbalance = 1.0f;
	s->bearing = 0.15f;
	s->rc_us = 1100.0f;
	s->battery = 27.6f;
	s->egt = 15.0f;
	s->metal = 25.0f;
	s->random = 1;
}

static jc_signal sig(float v, bool ok) { jc_signal x; x.value = v; x.valid = ok; return x; }

void ecu_sim_step(ecu_sim *s, const ecu_settings *p, const ecu_drive *d, float dt, ecu_measure *m)
{
	static const ecu_measure nothing;
	float air = s->air_pa / 101325.0f, theta = jl_sqrt((s->air_c + 273.15f) / 288.15f), fuel, need, target, dn, pull = 0.0f, amps;
	float n = s->n;

	/* pump and separator follow with a delay */
	jl_lp(&s->pump, s->pump_dead ? 0.0f : d->motor_rpm[1], jl_lp_k(dt, 0.04f));
	jl_lp(&s->separator, d->motor_rpm[2], jl_lp_k(dt, 0.4f));
	fuel = d->fuel_valve ? s->pump / p->pump_rpm_max / (air * theta) : 0.0f;

	need = 0.04f + 0.76f * (n / theta) * (n / theta) + s->load;
	if (n < 0.2f)
		need += 0.12f * (1.0f - n / 0.2f);
	if (n < 0.02f)
		need *= n / 0.02f;

	if (fuel < 0.02f || s->flame_out) {
		s->lit = false;
		s->heat_s = 0.0f;
	} else if (!s->lit && d->igniter && !s->no_light && n > 0.03f) {
		s->heat_s += dt;
		s->lit = s->heat_s > 1.0f;
	}
	dn = (s->lit ? fuel : 0.0f) - need;
	if (d->motor_rpm[0] > 0.0f && !s->starter_dead) {
		pull = jl_clamp(5.0f * (d->motor_rpm[0] / p->engine.max_rpm - n) + need, 0.0f, 0.25f);
		dn += pull;
	}
	s->n = jl_max(n + dn * dt, 0.0f);
	n = s->n;

	target = s->air_c + (s->lit ? 860.0f * fuel / (0.15f + 0.85f * n) : 0.0f);
	s->egt += (target - s->egt) * dt * (s->lit ? 1.5f : 0.02f + 3.0f * n);
	amps = 0.4f + 30.0f * pull + 14.0f * s->pump / p->pump_rpm_max * s->pump / p->pump_rpm_max + (d->igniter ? 4.0f : 0.0f) +
		(s->separator > 100.0f ? 2.0f : 0.0f);
	s->metal += (25.0f + 1.1f * amps + (d->converter ? 20.0f : 0.0f) - s->metal) * dt * 0.03f;

	*m = nothing;
	m->rpm = sig(s->rpm_lost ? 0.0f : n * p->engine.max_rpm, !s->rpm_lost);
	m->egt = sig(s->egt + 0.6f * rnd(s), !s->egt_lost);
	m->generator_v = sig(s->generator_dead ? 0.0f : 80.0f * n, true);
	m->battery_v = sig(d->converter && !s->generator_dead ? p->out_v : s->battery - 0.03f * amps, true);
	m->supply_i = sig(amps, true);
	m->converter_i = sig(d->converter && !s->generator_dead ? amps : 0.0f, true);
	m->r_inlet = sig(p->rtd_r0 * (1.0f + s->air_c * (p->rtd_a + p->rtd_b * s->air_c)), !s->inlet_lost);
	m->air_pa = sig(s->air_pa + 4.0f * rnd(s), true);
	m->air_c = sig(s->air_c + 12.0f, true);
	m->t_board = sig(s->metal, true);
	m->t_converter = sig(s->metal + (d->converter ? 18.0f : 0.0f), true);
	m->t_motor[0] = sig(s->metal + 60.0f * pull, true);
	m->t_motor[1] = sig(s->metal + 5.0f, true);
	m->t_motor[2] = sig(s->metal + 2.0f, true);
	m->fuel_p_v = sig(p->fuel_p_zero_v + s->pump / p->pump_rpm_max * 1.6f, true);
	m->rc_us = sig(s->rc_us, true);
	m->throttle_v = sig(s->knob_v, true);
	m->io_in = s->closed ? ECU_IN_SWITCH : 0;
	m->oil_pressure = s->separator > 0.5f * p->engine.separator_rpm && p->engine.separator_rpm > 0.0f && !s->oil_dead;
	m->motor_rpm[0] = d->motor_rpm[0] > 0.0f && !s->starter_dead ? n * p->engine.max_rpm : 0.0f;
	m->motor_rpm[1] = s->pump;
	m->motor_rpm[2] = s->separator;
	m->motor_i[0] = 110.0f * pull;
	m->motor_i[1] = 9.0f * s->pump / p->pump_rpm_max;
	m->motor_i[2] = s->separator > 100.0f ? 1.5f : 0.0f;
	m->pump_v = 12.0f * s->pump / p->pump_rpm_max;
	m->motor_fault[0] = s->starter_dead && d->motor_rpm[0] > 0.0f;
	m->motor_fault[1] = s->pump_dead && d->motor_rpm[1] > 0.0f;

	s->ident_s = d->identify ? s->ident_s + dt : 0.0f;
	if (d->identify) {
		m->ident = s->ident_s > 4.0f ? ECU_IDENT_DONE : ECU_IDENT_BUSY;
		m->ident_r = 0.0412f; m->ident_ld = 24.1e-6f; m->ident_lq = 25.3e-6f; m->ident_flux = 0.00134f; m->ident_j = 3.1e-6f;
	}
}

float ecu_sim_vibration(const ecu_sim *s, const ecu_settings *p, float rpm)
{
	float x = rpm / p->engine.max_rpm, a = (x - 0.52f) / 0.018f, b = (x - 0.81f) / 0.022f;
	return s->imbalance * (0.6f + 1.4f * x + 9.0f / (1.0f + a * a) + 5.0f / (1.0f + b * b));
}

void ecu_sim_acceleration(ecu_sim *s, const ecu_settings *p, float (*g)[3], int n)
{
	float rpm = s->n * p->engine.max_rpm, w = JL_TWO_PI * rpm / 60.0f, high = s->bearing * (0.1f + s->n);
	float a = ecu_sim_vibration(s, p, rpm) * w / 9806.65f * 1.4142f, sn, cs, sh, ch;
	int i;

	if (rpm < 200.0f)
		a = 0.0f;
	for (i = 0; i < n; i++) {
		s->phase += w / 8000.0f;
		if (s->phase > 4.0f * JL_PI)
			s->phase -= 4.0f * JL_PI;
		jl_sincos(jl_wrap(s->phase), &sn, &cs);
		jl_sincos(jl_wrap(0.5f * s->phase), &sh, &ch);
		g[i][0] = jl_clamp(0.7f * a * cs + high * rnd(s), -16.0f, 16.0f);
		g[i][1] = jl_clamp(0.71f * a * sn + s->rub * sh + high * rnd(s), -16.0f, 16.0f);
		g[i][2] = jl_clamp(1.0f + 0.15f * a * cs + high * rnd(s), -16.0f, 16.0f);
	}
}
