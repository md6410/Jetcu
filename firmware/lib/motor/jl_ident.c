/*
 * Measures the motor with its own inverter: resistance, inductance in both axes,
 * flux and inertia. The rotor is pulled to a known angle first, so that ld and lq
 * can be told apart, and is then turned without knowing anything about it.
 */
#include "jl_motor.h"

enum { ID_RISE1, ID_HOLD1, ID_RISE2, ID_HOLD2, ID_LD, ID_LQ, ID_SPIN, ID_FLUX, ID_CHECK_FLUX, ID_UP, ID_DOWN };

static void next(jl_motor *m, int step)
{
	int k;
	m->id_step = step;
	m->t = 0.0f;
	m->n = 1;
	for (k = 3; k < 8; k++)
		m->id_a[k] = 0.0f;
}

static void failed(jl_motor *m) { jl_motor_trip(m, JL_MF_IDENT); }

static void spin(jl_motor *m, float ia, float ib, float *va, float *vb)
{
	/* Current of fixed size in a turning frame, by an integrating controller */
	const jl_motor_config *c = &m->cfg;
	float s, co, id, iq, dt = m->board.dt, l = 0.5f * (c->ld + c->lq), top = c->ident_rpm / m->pp_rpm;
	float w = JL_TWO_PI * 0.02f / dt;

	m->open_omega = jl_min(m->open_omega + c->open_accel / m->pp_rpm * dt, top);
	m->open_theta = jl_wrap(m->open_theta + m->open_omega * dt);
	jl_sincos(m->open_theta, &s, &co);
	id = ia * co + ib * s;
	iq = ib * co - ia * s;
	m->id = id;
	m->iq = iq;
	m->xd_i += w * c->r * dt * (c->ident_i - id);
	m->xq_i += w * c->r * dt * -iq;
	id = m->xd_i + w * l * (c->ident_i - id);
	iq = m->xq_i - w * l * iq;
	m->vd = id;
	m->vq = iq;
	jl_sincos(m->open_theta + 1.5f * m->open_omega * dt, &s, &co);
	*va = id * co - iq * s;
	*vb = id * s + iq * co;
}

void jl_ident_step(jl_motor *m, float ia, float ib, float *va, float *vb)
{
	jl_motor_config *c = &m->cfg;
	float dt = m->board.dt, *a = m->id_a, target = c->ident_i, vmax = 0.5f * m->vbus;
	float most = m->board.one_shunt ? 0.15f * m->vbus : 0.46f * m->vbus;

	*va = *vb = 0.0f;
	/* One shunt: as long as the rotor stands, the ripple at the samples is always the same */
	m->os_still = m->id_step < ID_SPIN;
	switch (m->id_step) {
	case ID_RISE1:                    /* voltage up until the current is there */
	case ID_RISE2:
		if (m->id_step == ID_RISE1)
			target *= 0.5f;
		if (m->id_v <= 0.0f)
			m->id_v = 1.0e-3f;
		m->id_v *= 1.0f + 8.0f * dt;
		if (m->id_v > vmax) {
			failed(m);
			return;
		}
		*va = m->id_v;
		if (ia >= target)
			next(m, m->id_step + 1);
		break;

	case ID_HOLD1:
	case ID_HOLD2:
		*va = m->id_v;
		if (m->t > 0.15f) {
			a[3] += ia;
			a[4] += 1.0f;
		}
		if (m->t < 0.3f)
			break;
		if (m->id_step == ID_HOLD1) {
			a[0] = a[3] / a[4];
			a[1] = m->id_v;
			next(m, ID_RISE2);
			break;
		}
		/* The difference of two points, so that the dead time drops out */
		a[2] = a[3] / a[4];
		if (!(a[2] - a[0] > 0.2f * c->ident_i)) {
			failed(m);
			return;
		}
		c->r = (m->id_v - a[1]) / (a[2] - a[0]);
		a[2] = 0.05f * m->vbus;       /* first try for the injected voltage */
		next(m, ID_LD);
		break;

	case ID_LD:
	case ID_LQ: {
		/* A square wave on top of the holding current, and its current steps */
		float x = m->id_step == ID_LD ? ia : ib, step = x - a[5];
		uint32_t phase = m->n % 8u;
		float now = phase < 4u ? a[2] : -a[2];
		*va = m->id_v;
		if (m->id_step == ID_LD)
			*va += now;
		else
			*vb = now;
		a[5] = x;
		/* The voltage acts two calls after it was calculated */
		if (m->t > 0.02f) {
			bool up = phase >= 2u && phase <= 5u;
			a[3] += up ? step : -step;
			a[4] += 1.0f;
		}
		if (m->t > 0.04f && a[4] > 60.0f && a[6] == 0.0f) {
			float size = a[3] / a[4] * 4.0f;
			/* Wanted: a peak to peak current of a third of the holding current */
			if (size < 0.25f * c->ident_i && a[2] < 0.97f * most) {
				a[2] = jl_min(a[2] * jl_clamp(0.33f * c->ident_i / jl_max(size, 1.0e-3f), 1.1f, 4.0f), most);
				next(m, m->id_step);
				a[5] = x;
				break;
			}
			a[6] = 1.0f;
		}
		if (m->t < 0.2f)
			break;
		a[3] /= a[4];
		if (!(a[3] > 0.0f)) {
			failed(m);
			return;
		}
		a[3] = a[2] * dt / a[3];
		if (m->id_step == ID_LD) {
			c->ld = a[3];
			a[2] = 0.05f * m->vbus;
			next(m, ID_LQ);
		} else {
			c->lq = a[3];
			m->open_theta = m->open_omega = 0.0f;
			m->xd_i = m->id_v;
			m->xq_i = 0.0f;
			next(m, ID_SPIN);
		}
		break;
	}

	case ID_SPIN:
		spin(m, ia, ib, va, vb);
		if (m->t > c->ident_rpm / c->open_accel + 0.3f)
			next(m, ID_FLUX);
		break;

	case ID_FLUX: {
		/* Behind R and L only the back-EMF is left, whatever the load angle is */
		float l = 0.5f * (c->ld + c->lq), w = m->open_omega;
		spin(m, ia, ib, va, vb);
		a[3] += m->vd - c->r * m->id + w * l * m->iq;
		a[4] += m->vq - c->r * m->iq - w * l * m->id;
		a[5] += 1.0f;
		if (m->t < 0.3f)
			break;
		a[3] /= a[5];
		a[4] /= a[5];
		c->flux = jl_sqrt(a[3] * a[3] + a[4] * a[4]) / w;
		if (!(c->flux * w > 0.01f * m->vbus)) {
			failed(m);                /* it does not turn, or far too slowly */
			return;
		}
		jl_motor_derive(m);
		{
			/* The rotor stands where its back-EMF says, 90 degrees behind it */
			float th = jl_wrap(m->open_theta + jl_atan2(a[4], a[3]) - 0.5f * JL_PI), s, co;
			jl_sincos(th, &s, &co);
			m->theta = th;
			m->omega = w;
			m->xa = c->flux * co + c->lq * ia;
			m->xb = c->flux * s + c->lq * ib;
			m->flux_mag = c->flux;
			m->slow_rpm = w * m->pp_rpm;
			m->id_ref = c->ident_i;
			m->iq_ref = 0.0f;
		}
		next(m, ID_CHECK_FLUX);
		m->state = JL_MOTOR_OPEN;     /* continue in the normal way at this speed */
		m->t = m->t_ok = m->t_bad = 0.0f;
		m->ctrl = JL_CTRL_SPEED;
		m->target = c->ident_rpm;
		break;
	}
	default:
		failed(m);
		break;
	}
}

/* Second half, in closed loop. Called by the slow loop. */
void jl_ident_run(jl_motor *m, float dt)
{
	jl_motor_config *c = &m->cfg;
	float *a = m->id_a, rpm = m->omega * m->pp_rpm, w = m->omega;

	if (m->ident != JL_ID_RUNNING || m->state != JL_MOTOR_RUN)
		return;
	a[7] += dt;
	switch (m->id_step) {
	case ID_CHECK_FLUX:               /* steady speed, no d current: vq = r iq + w flux */
		if (a[7] < 1.0f)
			break;
		a[3] += (m->vq - c->r * m->iq - w * c->ld * m->id) / w;
		a[4] += 1.0f;
		a[5] += m->iq;
		if (a[7] < 1.5f)
			break;
		c->flux = a[3] / a[4];
		a[0] = a[5] / a[4];           /* current that holds the speed */
		m->ctrl = JL_CTRL_CURRENT;
		a[1] = jl_max(0.5f * c->ident_i, 0.5f * a[0]);
		m->target = a[0] + a[1];
		a[2] = rpm;
		a[7] = 0.0f;
		m->id_step = ID_UP;
		break;
	case ID_UP:
	case ID_DOWN:
		if (a[7] < 0.02f) {
			a[2] = rpm;
			a[6] = a[7];
			break;
		}
		if (jl_abs(rpm - a[2]) < 0.15f * c->ident_rpm && a[7] < 3.0f)
			break;
		a[m->id_step == ID_UP ? 3 : 4] = (rpm - a[2]) / m->pp_rpm / c->pole_pairs / (a[7] - a[6]);
		if (m->id_step == ID_UP) {
			m->target = jl_max(a[0] - a[1], 0.001f);
			a[5] = a[0] + a[1] - m->target;
			a[7] = 0.0f;
			m->id_step = ID_DOWN;
			break;
		}
		/* The load drops out of the difference */
		if (a[3] - a[4] > 1.0f)
			c->j = 1.5f * c->pole_pairs * c->flux * a[5] / (a[3] - a[4]);
		jl_motor_stop(m);
		jl_motor_derive(m);
		m->ident = JL_ID_DONE;
		break;
	default:
		break;
	}
}
