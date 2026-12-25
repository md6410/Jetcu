/*
 * Six-step (ESC) drive: two phases conduct, the voltage of the third shows when
 * its back-EMF crosses zero, and the next step follows a set time later. That
 * switch-over is made by a hardware timer, so its timing does not depend on when
 * this code runs.
 */
#include "jl_motor.h"

static const uint8_t HI[6] = { 0, 0, 1, 1, 2, 2 }, LO[6] = { 1, 2, 2, 0, 0, 1 }, FL[6] = { 2, 1, 0, 2, 1, 0 };

static void legs(jl_leg leg[3], int sector)
{
	leg[HI[sector]] = JL_LEG_PWM;
	leg[LO[sector]] = JL_LEG_LOW;
	leg[FL[sector]] = JL_LEG_OFF;
}

void jl_sixstep_start(jl_motor *m)
{
	m->sector = 0;
	m->duty = 0.0f;
	m->zc_t = 0.0f;                  /* time since the last switch-over */
	m->zc_interval = 60.0f / (6.0f * m->cfg.pole_pairs * m->cfg.open_rpm);
	m->commutate_t = -1.0f;
	m->zc_count = m->zc_missed = 0;
	m->zc_seen = false;
	m->omega = 0.0f;
	m->speed_i = m->xq_i = 0.0f;
	m->acc[0] = m->acc[1] = 0.0f;
}

static void advance(jl_motor *m, float overshoot)
{
	m->sector = (m->sector + 1) % 6;
	m->zc_t = overshoot;
	m->commutate_t = -1.0f;
	m->zc_seen = false;
	m->acc[0] = m->acc[1] = 0.0f;
	m->n = 1;
}

/* Back-EMF of the free phase, 1.5 times, positive after the crossing. */
static float free_phase(const jl_motor *m, const jl_motor_sample *s)
{
	float d = s->v[FL[m->sector]] - 0.5f * m->vbus;
	return m->sector % 2 == 0 ? -d : d;      /* in every second step it is falling */
}

/* Time since the zero crossing, or < 0 if there is none (yet). */
static float zero_crossing(jl_motor *m, const jl_motor_sample *s, float blank)
{
	float d = free_phase(m, s), back = -1.0f, before = m->acc[0];

	if (m->zc_t > blank && !m->zc_seen) {
		if (d > 0.0f) {
			back = before < 0.0f ? m->board.dt * d / (d - before) : 0.0f;
			m->zc_seen = true;
		}
	}
	m->acc[0] = m->zc_t > blank ? d : 0.0f;
	return back;
}

/* Speed -> current -> duty. The back-EMF and the resistance give the duty at once,
 * an integrator removes what they leave. Works without motor data too, softer. */
static float want_duty(jl_motor *m, float i, float dt)
{
	const jl_motor_config *c = &m->cfg;
	float limit = c->i_max * m->i_limit_scale, r2 = 2.0f * (c->r > 0.0f ? c->r : 0.05f * m->vbus / c->i_max);
	float emf = 0.955f * JL_SQRT3 * c->flux * m->omega, i_ref, base, d;

	if (c->ibus_max > 0.0f)
		limit = jl_min(limit, c->ibus_max / jl_max(m->duty, 0.05f));
	if (m->ctrl == JL_CTRL_DUTY) {
		float step = c->accel / c->rpm_max * dt, most = jl_sixstep_rpm_max(c, &m->board);
		d = jl_clamp(jl_ramp(m->duty, m->rpm > most ? 0.0f : m->target, step), 0.0f, c->duty_max);
		if (i < limit && i > -c->i_brake) {
			m->xq_i = d - (emf + r2 * i) / m->vbus;
			return d;
		}
		i_ref = i >= limit ? limit : -c->i_brake;
	} else if (m->ctrl == JL_CTRL_CURRENT) {
		i_ref = jl_clamp(m->target, -c->i_brake, limit);
	} else {
		float target = jl_clamp(m->target, c->open_rpm, jl_sixstep_rpm_max(c, &m->board)), error, p;
		m->speed_ref = jl_ramp(m->speed_ref, target, (target > m->speed_ref ? c->accel : c->decel) * dt);
		error = m->speed_ref - m->rpm;
		p = m->kp_speed * error;
		i_ref = jl_clamp(p + m->speed_i, -c->i_brake, limit);
		if (i_ref == p + m->speed_i || (error > 0.0f) == (i_ref < 0.0f))
			m->speed_i += m->ki_speed * error * dt;
		m->speed_i = jl_clamp(m->speed_i, -c->i_brake, limit);
		if (i_ref >= limit && error > 0.05f * c->rpm_max)
			m->speed_ref = m->rpm + 0.05f * c->rpm_max;
	}
	base = (emf + r2 * i_ref) / m->vbus + m->xq_i;
	d = jl_clamp(base, 0.0f, c->duty_max);
	m->xq_i += JL_TWO_PI * 150.0f * r2 / m->vbus * (i_ref - i) * dt + 0.1f * (d - base);
	return d;
}

/* start_duty at most, and no more than gives the starting current. */
static float start_duty(const jl_motor *m, float i, float dt)
{
	float d = m->duty + dt * (i < m->cfg.i_start ? 0.5f : -5.0f);
	return jl_clamp(d, 0.0f, m->cfg.start_duty);
}

void jl_sixstep_step(jl_motor *m, const jl_motor_sample *s, jl_motor_output *o)
{
	const jl_motor_config *c = &m->cfg;
	float dt = m->board.dt, i, back, delay, cut = 1.0f, limit = c->i_max * m->i_limit_scale;
	int k;

	m->zc_t += dt;
	if (m->commutate_t >= 0.0f) {
		m->commutate_t -= dt;
		if (m->commutate_t <= 0.0f)
			advance(m, -m->commutate_t);  /* the timer has done this in the meantime */
	}
	for (k = 0; k < (m->board.one_shunt ? 2 : 3); k++)
		if (jl_abs(s->i[k] - m->offset[k]) > c->i_trip) {
			jl_motor_trip(m, JL_MF_OVERCURRENT);
			return;
		}
	if (m->board.one_shunt)
		i = jl_oneshunt_sixstep_read(m, s);
	else
		i = m->offset[LO[m->sector]] - s->i[LO[m->sector]];
	jl_lp(&m->iq, i, m->k_filter);
	m->i_peak = jl_abs(i);

	if (m->state == JL_MOTOR_ALIGN) {
		m->duty = start_duty(m, i, dt);
		if (m->t >= c->align_s) {
			m->zc_interval = 60.0f / (6.0f * c->pole_pairs * 0.1f * c->open_rpm);
			m->state = JL_MOTOR_OPEN;
			m->t = 0.0f;
			advance(m, 0.0f);
			advance(m, 0.0f);         /* the rotor stands at the end of this step's pull */
		}
	} else if (m->state == JL_MOTOR_OPEN) {
		/* The area under the back-EMF after its crossing says when the rotor is 30
		 * degrees further, at any speed and with little trouble from noise. So the
		 * rotor sets the pace from the first turn. Only if it hangs, the next step comes
		 * by the clock, with more patience every time. */
		float rpm, slowest = 100.0f / (c->pole_pairs * c->open_rpm) * (1.0f + 0.5f * (float)m->zc_missed);
		float flux = c->flux > 0.0f ? c->flux : m->vbus * m->pp_rpm / (JL_SQRT3 * c->rpm_max);
		m->duty = start_duty(m, i, dt);
		if (m->zc_t > jl_max(3.0f * dt, 0.1f * m->zc_interval))
			m->acc[1] = jl_max(m->acc[1] + free_phase(m, s) * dt, 0.0f);
		if (m->acc[1] > 0.201f * flux) {
			m->zc_interval = m->zc_t;
			m->zc_count++;
			m->zc_missed = 0;
			advance(m, 0.0f);
		} else if (m->zc_t >= slowest) {
			m->zc_interval = slowest;
			m->zc_count = 0;
			m->zc_missed++;
			advance(m, 0.0f);
		}
		rpm = 10.0f / (c->pole_pairs * m->zc_interval);
		if (m->zc_count >= 12 && m->n == 1 && m->zc_t < 0.5f * dt && rpm > 0.3f * c->open_rpm) {
			m->state = JL_MOTOR_RUN;
			m->t = 0.0f;
			m->rpm = m->slow_rpm = m->speed_ref = rpm;
			m->omega = rpm / m->pp_rpm;
			m->speed_i = i;
			m->xq_i = m->duty - (0.955f * JL_SQRT3 * c->flux * m->omega + 2.0f * c->r * i) / m->vbus;
			m->zc_missed = 0;
			m->zc_last = 0.0f;
		} else if (m->t > c->open_max_s + c->open_rpm / c->open_accel) {
			jl_motor_trip(m, JL_MF_START);
			return;
		}
	} else {
		back = zero_crossing(m, s, 0.3f * m->zc_interval);
		if (back >= 0.0f) {
			/* From crossing to crossing is one interval. The sample is half a period old. */
			float now = m->t - back - 0.5f * dt, gap = now - m->zc_last;
			back += 0.5f * dt;
			if (m->zc_last > 0.0f && m->zc_missed == 0)
				m->zc_interval += 0.4f * (jl_clamp(gap, 0.6f * m->zc_interval, 1.7f * m->zc_interval) - m->zc_interval);
			m->zc_last = now;
			m->zc_missed = 0;
			delay = m->zc_interval * (0.5f - c->advance_deg / 60.0f) - back;
			m->commutate_t = jl_max(delay, 0.05f * dt);
		} else if (m->commutate_t < 0.0f && m->zc_t > 1.5f * m->zc_interval) {
			m->zc_interval *= 1.3f;
			if (++m->zc_missed > 6) {
				jl_motor_trip(m, JL_MF_STALL);
				return;
			}
			advance(m, 0.0f);
		}
		jl_lp(&m->rpm, 10.0f / (c->pole_pairs * m->zc_interval), jl_lp_k(dt, 0.001f));
		m->slow_rpm = m->rpm;
		m->omega = m->rpm / m->pp_rpm;
		m->duty = want_duty(m, i, dt);
		/* The current rises within every step, faster than the controller follows. Close to the
		 * limit take the top off, or a heavy start ends in an overcurrent trip */
		if (i > limit)
			cut = jl_max(1.0f - 2.0f * (i - limit) / c->i_max, 0.0f);
		if (m->rpm < 0.15f * c->open_rpm) {
			jl_motor_trip(m, JL_MF_STALL);
			return;
		}
		if (m->t > 2.0f) {               /* keep the clock small, so that it stays exact */
			m->tries = 0;
			m->t -= 1.0f;
			m->zc_last -= 1.0f;
		}
	}

	m->modulation = m->duty * cut;
	m->power = m->duty * m->vbus * m->iq;
	m->ibus = m->duty * m->iq;
	m->efficiency = m->power > 0.01f ? jl_clamp(1.0f - 2.0f * c->r * m->iq * m->iq / m->power, 0.0f, 1.0f) : 0.0f;

	legs(o->leg, m->sector);
	legs(o->next, (m->sector + 1) % 6);
	for (k = 0; k < 3; k++)          /* a phase that comes on next is ready already */
		o->duty[k] = o->leg[k] == JL_LEG_PWM || o->next[k] == JL_LEG_PWM ? m->modulation : 0.0f;
	o->sample_high = true;
	o->commutate_in = m->commutate_t;
	if (m->board.one_shunt)
		jl_oneshunt_sixstep(m, HI[m->sector], LO[m->sector], LO[(m->sector + 1) % 6], o);
}
