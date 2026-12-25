/*
 * The three phase currents from one shunt in the ground line of the bridge.
 *
 * While only the phase with the largest duty is high, the shunt carries its current. While
 * only the one with the smallest duty is low, the shunt carries the current of that one.
 * Two samples in one period, and the third current follows. Where the pulses begin too close
 * together, they are moved apart: their length, and so the voltage of the motor, stays the same.
 *
 * The samples lie at the edges of the ripple, not in its middle. The pattern, the supply and the
 * inductance are known, so the ripple is calculated and taken away. What remains is the mean current,
 * the same as three shunts show in the middle of the low time, and the control is the same.
 *
 * Times here are parts of the PWM period, from -0.5 to 0.5, with 0 in the middle of the high time.
 */
#include "jl_motor.h"

#define EDGE 0.002f                  /* distance from the ends of the period, and of a sample from the next edge */

float jl_oneshunt_duty_max(const jl_motor *m)
{
	return jl_min(m->cfg.duty_max, 1.0f - m->window - 2.0f * EDGE);
}

/* How far three duties have to go up, so that both windows are long enough */
JL_FAST float jl_oneshunt_offset(const jl_motor *m, const float d[3], float hi, float lo, float offset)
{
	float mid = d[0] + d[1] + d[2] - hi - lo;
	return jl_max(offset, jl_max(m->window - mid, 2.0f * m->window - hi));
}

JL_FAST void jl_oneshunt_pattern(jl_motor *m, jl_motor_output *o)
{
	const float *w = o->duty;
	float lead = m->board.sample_time / m->board.pwm_dt, *r = m->os_rise;
	int a = 0, b = 1, c = 2, k;

	if (w[b] > w[a]) { k = a; a = b; b = k; }
	if (w[c] > w[a]) { k = a; a = c; c = k; }
	if (w[c] > w[b]) { k = b; b = c; c = k; }

	if (m->os_still) {
		/* The voltage moves only the falling edges. All duties are close to a half here */
		a = 0; b = 1; c = 2;
		r[1] = -0.25f;
		r[0] = r[1] - m->window;
		r[2] = r[1] + m->window;
	} else {
		r[b] = -0.5f * w[b];
		r[a] = jl_max(jl_min(-0.5f * w[a], r[b] - m->window), -0.5f + EDGE);
		r[b] = jl_max(r[b], r[a] + m->window);
		r[c] = jl_max(-0.5f * w[c], r[b] + m->window);
	}
	m->os_t[0] = r[b] - EDGE;
	m->os_t[1] = (w[c] > 0.0f ? r[c] : r[b] + m->window) - EDGE;
	m->os_hi = a;
	m->os_lo = c;
	for (k = 0; k < 3; k++) {
		m->os_width[k] = w[k];
		o->shift[k] = r[k] + 0.5f * w[k];
	}
	o->sample[0] = m->os_t[0] - lead;
	o->sample[1] = m->os_t[1] - lead;
}

/* What the pulse of one leg adds until t, less what its mean would */
JL_FAST static float above_mean(float rise, float width, float t)
{
	return jl_clamp(t - rise, 0.0f, width) - width * (t + 0.5f - rise - 0.5f * width);
}

/* Current of phase k at the time t of the last pattern above its mean, per volt and henry. */
JL_FAST static float ripple(const float rise[3], const float width[3], int k, float t)
{
	float all = 0.0f, one = 0.0f, h;
	int j;

	for (j = 0; j < 3; j++) {
		h = above_mean(rise[j], width[j], t);
		all += h;
		if (j == k)
			one = h;
	}
	return one - all * (1.0f / 3.0f);
}

JL_FAST static float axis(int k, float a, float b)
{
	return k == 0 ? a : -0.5f * a + (k == 1 ? 0.5f : -0.5f) * JL_SQRT3 * b;
}

/* w: electrical speed at which the current turns */
JL_FAST void jl_oneshunt_read(jl_motor *m, const jl_motor_sample *s, float w, float i[3])
{
	const jl_motor_config *c = &m->cfg;
	float pwm = m->board.pwm_dt, dt = m->board.dt, l = 0.5f * (c->ld + c->lq), size = 0.0f, got[2];
	float rise[3], width[3], sn, cs, a, b, now, x = w * dt;
	int k, phase[2];

	/* Where the current is now if nothing changes: turned by one step */
	jl_sincos(x, &sn, &cs);
	a = m->os_ia * cs - m->os_ib * sn;
	b = m->os_ia * sn + m->os_ib * cs;
	phase[0] = m->os_hi;
	phase[1] = m->os_lo;
	if (!s->late) {
		if (l > 0.0f && !m->os_still) {
			/* During the dead time the current decides whether a leg is high */
			float dead = 0.5f * m->board.dead_time / pwm, soft = 1.0f / (0.02f * c->i_max + 0.05f);
			size = m->vbus * pwm / l;
			for (k = 0; k < 3; k++) {
				float sign = jl_clamp(axis(k, a, b) * soft, -1.0f, 1.0f);
				bool pulse = m->os_width[k] > dead;
				rise[k] = m->os_rise[k] + (pulse ? 0.5f * dead * (1.0f + sign) : 0.0f);
				width[k] = pulse ? m->os_width[k] - dead * sign : 0.0f;
			}
		}
		for (k = 0; k < 2; k++) {
			now = s->dc[k] - m->offset[k];
			got[k] = k ? -now : now;
			if (size > 0.0f)
				got[k] -= size * ripple(rise, width, phase[k], m->os_t[k]);
			/* back from the time of the sample to the beginning of the control period */
			x = w * (dt - pwm + (m->os_t[k] + 0.5f) * pwm);
			cs = -0.5f * x * x;
			sn = x * (1.0f - x * x * (1.0f / 6.0f));
			got[k] -= axis(phase[k], a * cs - b * sn, a * sn + b * cs);
		}
		i[phase[0]] = got[0];
		i[phase[1]] = got[1];
		i[3 - phase[0] - phase[1]] = -got[0] - got[1];
	} else {
		for (k = 0; k < 3; k++)
			i[k] = axis(k, a, b);
	}
	m->os_ia = i[0];
	m->os_ib = (i[1] - i[2]) * JL_1_SQRT3;
}

/* Six-step: the mean current through both phases that conduct */
JL_FAST float jl_oneshunt_sixstep_read(const jl_motor *m, const jl_motor_sample *s)
{
	float i = s->dc[1] - m->offset[1], l = m->cfg.ld + m->cfg.lq;

	if (l > 0.0f)
		i -= m->vbus * m->board.pwm_dt / l * (above_mean(m->os_rise[0], m->os_width[0], m->os_t[1]) -
			above_mean(m->os_rise[1], m->os_width[1], m->os_t[1]));
	return i;
}

/* Six-step: current and voltages are sampled around the middle of the period, at every duty. So a second
 * motor that is shifted by half a period can use the other converter meanwhile.
 * At a duty that is too short to measure the low leg switches too, a little later. The motor gets the
 * difference, and the window in between is as long as it has to be. */
JL_FAST void jl_oneshunt_sixstep(jl_motor *m, int hi, int lo, int next, jl_motor_output *o)
{
	float lead = m->board.sample_time / m->board.pwm_dt, scan = m->board.scan_time / m->board.pwm_dt, window = m->window + scan;
	float d = m->modulation, begin = -0.5f * d, end = 0.5f * d;
	int k;

	m->os_width[0] = d;
	m->os_width[1] = 0.0f;
	m->os_split = d < (m->os_split ? 1.15f : 1.0f) * window;
	if (m->os_split) {
		float w_hi = 0.5f + 0.5f * d, w_lo = 0.5f - 0.5f * d;
		end = jl_min(0.5f * scan, 0.5f - EDGE - w_lo);
		begin = end - window;
		m->os_width[0] = w_hi;
		m->os_width[1] = w_lo;
		m->os_rise[1] = end;
		o->leg[lo] = JL_LEG_PWM;
		for (k = 0; k < 3; k++) {
			/* a phase keeps its part, or comes from being free */
			bool low = k == lo || (k != hi && o->next[k] == JL_LEG_LOW);
			bool high = k == hi || (k != lo && o->next[k] == JL_LEG_PWM);
			o->duty[k] = low ? w_lo : (high ? w_hi : 0.0f);
			o->shift[k] = high ? begin + 0.5f * w_hi : (low ? end + 0.5f * w_lo : 0.0f);
		}
		if (next >= 0)
			o->next[next] = JL_LEG_PWM;
	}
	m->os_rise[0] = begin;
	m->os_t[0] = m->os_t[1] = jl_min(jl_max(begin + m->window, -0.5f * scan), end - scan) - EDGE;
	o->sample[0] = JL_ONESHUNT_IDLE;
	o->sample[1] = m->os_t[1] - lead;
}
