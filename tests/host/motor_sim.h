/*
 * A motor and its inverter, simulated edge by edge: three legs with dead time and
 * body diodes, a permanent magnet motor with saliency, a load, and current
 * sensors with offset, noise and 12 bits: three shunts or one in the ground line. The time step is half a
 * microsecond, so current ripple and dead time look as they do on the bench.
 */
#ifndef MOTOR_SIM_H
#define MOTOR_SIM_H

#include <math.h>
#include <string.h>
#include "motor/jl_motor.h"

typedef struct {
	/* motor */
	double r, ld, lq, flux, j, pp;
	double load0, load1, load2;     /* torque = load0 + load1 w + load2 w^2 */
	/* inverter */
	double vbus, rbus, dead, pwm_dt;
	double offset[3], noise, sense_max, gain[3];
	bool open_phase[3], ground_leak, locked;

	/* state */
	double i[3], theta, w;          /* electrical angle, mechanical rad/s */
	jl_leg leg[3];
	double duty[3], shift[3], commutate_in;
	jl_leg next[3], next2[3];
	double v_sample[3], i_sample[3], i_high[3], vf[3];
	double e_in, e_out, e_switch;   /* energy from the supply and to the shaft */
	long switches;
	double pos[2], dc[2], hv_pos[3];/* one shunt: when it is sampled (0 to 1), and what it shows */
	double mean[3];                 /* phase currents, mean of the last control period */
	long bad_samples;               /* taken while a leg was switching or had just done it */
	unsigned seed;
} motor_sim;

static inline void ms_init(motor_sim *s)
{
	static const motor_sim empty;
	*s = empty;
	s->sense_max = 82.5;
	s->seed = 1;
	s->gain[0] = s->gain[1] = s->gain[2] = 1.0;
	s->commutate_in = -1.0;
}

static inline double ms_noise(motor_sim *s)
{
	s->seed = s->seed * 1103515245u + 12345u;
	return ((double)((s->seed >> 8) & 0xFFFFu) / 32768.0 - 1.0);
}

static inline double ms_rpm(const motor_sim *s) { return s->w * 60.0 / 6.283185307; }

/* Length of the overlap of two intervals */
static inline double ms_over(double a, double b, double c, double d)
{
	double lo = a > c ? a : c, hi = b < d ? b : d;
	return hi > lo ? hi - lo : 0.0;
}

/* One small step from p0 to p1, in parts of the PWM period with the low sides on
 * at 0. The switching edges are placed exactly, not on the grid of the steps. */
static inline void ms_tick(motor_sim *s, double dt, double p0, double p1)
{
	double v[3], e[3], we = s->w * s->pp, torque, load, vb = s->vbus, dead = s->dead / s->pwm_dt;
	int k, fl = -1, state[3];

	for (k = 0; k < 3; k++) {
		double phi = s->theta - k * 2.0943951, d = s->leg[k] == JL_LEG_PWM ? s->duty[k] : 0.0;
		double up = 0.5 - 0.5 * d + s->shift[k], down = 0.5 + 0.5 * d + s->shift[k], high = 0.0, none = 0.0;
		e[k] = -we * s->flux * sin(phi);
		if (d > 0.0 && d < 1.0) {
			high = ms_over(p0, p1, up + dead, down) / (p1 - p0);
			none = (ms_over(p0, p1, up, up + dead) + ms_over(p0, p1, down, down + dead)) / (p1 - p0);
			if (up >= p0 && up < p1)
				s->switches += 2;
		} else if (d >= 1.0) {
			high = 1.0;
		}
		state[k] = s->leg[k] == JL_LEG_OFF || s->open_phase[k] ? -1 : high > 0.5;
		if (state[k] >= 0)
			v[k] = vb * high + none * (s->i[k] > 0.0 ? -0.7 : vb + 0.7);
		else
			v[k] = s->i[k] > 1e-3 ? -0.7 : (s->i[k] < -1e-3 ? vb + 0.7 : (fl = k, 0.0));
	}
	torque = 0.0;
	if (fl >= 0) {
		/* At least one phase without current: the other two form one loop */
		int n = 0, a = -1, b = -1;
		for (k = 0; k < 3; k++) {
			bool floating = state[k] == -1 && fabs(s->i[k]) <= 1e-3;
			if (floating || s->open_phase[k]) {
				n++;
				s->i[k] = 0.0;
				fl = k;
			} else if (a < 0) {
				a = k;
			} else {
				b = k;
			}
		}
		if (n == 1 && b >= 0) {
			double l = 0.5 * (s->ld + s->lq), vn, di = (v[a] - v[b] - e[a] + e[b] - 2.0 * s->r * s->i[a]) / (2.0 * l) * dt;
			vn = 0.5 * (v[a] + v[b] - e[a] - e[b]);
			v[fl] = e[fl] + vn;
			if (!s->open_phase[fl] && (v[fl] > vb + 0.7 || v[fl] < -0.7))   /* its diode conducts */
				s->i[fl] = v[fl] > vb ? -2e-3 : 2e-3;
			if ((state[a] == -1 || state[b] == -1) && s->i[a] * (s->i[a] + di) < 0.0)
				di = -s->i[a];           /* a diode does not conduct backward */
			s->i[a] += di;
			s->i[b] = -s->i[a] - s->i[fl];
		} else {
			/* The lowest phase cannot go below ground by more than its diode: that lifts all three */
			double low = fmin(e[0], fmin(e[1], e[2])), lift = low < -0.7 ? -0.7 - low : 0.0;
			for (k = 0; k < 3; k++) {
				s->i[k] = 0.0;
				v[k] = e[k] + lift;
			}
		}
		for (k = 0; k < 3; k++)
			torque += we != 0.0 ? e[k] * s->i[k] / s->w : -s->flux * s->pp * sin(s->theta - k * 2.0943951) * s->i[k];
	} else {
		double c = cos(s->theta), sn = sin(s->theta), va, vbeta, ia, ibeta, vd, vq, id, iq, was[3];
		for (k = 0; k < 3; k++)
			was[k] = s->i[k];
		va = (2.0 * v[0] - v[1] - v[2]) / 3.0;
		vbeta = (v[1] - v[2]) / 1.7320508;
		ia = s->i[0];
		ibeta = (s->i[1] - s->i[2]) / 1.7320508;
		vd = va * c + vbeta * sn;
		vq = vbeta * c - va * sn;
		id = ia * c + ibeta * sn;
		iq = ibeta * c - ia * sn;
		torque = 1.5 * s->pp * (s->flux * iq + (s->ld - s->lq) * id * iq);
		{
			double nd = id + (vd - s->r * id + we * s->lq * iq) / s->ld * dt;
			double nq = iq + (vq - s->r * iq - we * (s->ld * id + s->flux)) / s->lq * dt;
			c = cos(s->theta + we * dt);
			sn = sin(s->theta + we * dt);
			ia = nd * c - nq * sn;
			ibeta = nd * sn + nq * c;
		}
		s->i[0] = ia;
		s->i[1] = -0.5 * ia + 0.8660254 * ibeta;
		s->i[2] = -0.5 * ia - 0.8660254 * ibeta;
		for (k = 0; k < 3; k++)      /* a diode does not conduct backward */
			if (state[k] == -1 && was[k] * s->i[k] < 0.0)
				s->i[k] = 0.0;
	}
	for (k = 0; k < 3; k++) {
		s->vf[k] = v[k];
		s->e_in += (state[k] == -1 ? (v[k] > vb ? vb : 0.0) : v[k]) * s->i[k] * dt;
	}
	s->e_out += torque * s->w * dt;
	load = s->load0 + s->load1 * s->w + s->load2 * s->w * s->w;
	if (s->locked) {
		s->w = 0.0;
	} else {
		double next = s->w + (torque - (s->w > 0.0 ? load : 0.0)) / s->j * dt;
		if (s->w > 0.0 && next < 0.0 && torque > -load)
			next = 0.0;
		else if (s->w <= 0.0 && fabs(torque) < s->load0)
			next = 0.0;
		s->w = next;
	}
	s->theta += we * dt;
	if (s->theta > 6.283185307)
		s->theta -= 6.283185307;
	if (s->theta < 0.0)
		s->theta += 6.283185307;

	if (s->commutate_in >= 0.0) {
		s->commutate_in -= dt;
		if (s->commutate_in < 0.0)
			for (k = 0; k < 3; k++)
				s->leg[k] = s->next[k];
	}
}

/* Current in the shunt at the time p of the period. The current turns into the new path at the edge
 * if the diode gives way, else after the dead time. The amplifier needs until `settle` after that. */
static inline double ms_dc(motor_sim *s, double p, double settle, double hold)
{
	double sum = 0.0, dead = s->dead / s->pwm_dt;
	int k;

	for (k = 0; k < 3; k++) {
		double d = s->leg[k] == JL_LEG_PWM ? s->duty[k] : 0.0;
		double up = 0.5 - 0.5 * d + s->shift[k], down = 0.5 + 0.5 * d + s->shift[k];
		bool high = s->i[k] < 0.0 ? p > up && p < down + dead : p > up + dead && p < down;
		if (s->leg[k] == JL_LEG_OFF || s->open_phase[k]) {
			sum += s->i[k] < -0.01 ? s->i[k] : 0.0;
			continue;
		}
		if (d > 0.0 && ((p + hold > up && p - settle < up + dead) || (p + hold > down && p - settle < down + dead)))
			s->bad_samples++;
		sum += d > 0.0 && high ? s->i[k] : 0.0;
	}
	return sum;
}

/* One control period (n PWM periods), then the sample for the next one. The new
 * output takes effect one period after it was calculated, like in the hardware. */
static inline void ms_period(motor_sim *s, const jl_motor_output *o, const jl_motor_board *b, jl_motor_sample *in)
{
	int k, n = (int)(b->dt / b->pwm_dt + 0.5), p, t, ticks = 2 * (int)(b->pwm_dt / 1.0e-6 + 0.5) + 1;
	double high[3] = { 0, 0, 0 }, hv[3] = { 0, 0, 0 };

	s->dead = b->dead_time * 0.5;    /* each edge */
	s->mean[0] = s->mean[1] = s->mean[2] = 0.0;
	s->pwm_dt = b->pwm_dt;
	for (k = 0; k < 3; k++) {
		if (o->commutate_in < 0.0f || s->leg[k] != o->leg[k])
			s->leg[k] = o->leg[k];
		s->next[k] = o->next[k];
	}
	s->commutate_in = o->commutate_in;
	/* One shunt: sampled and calculated inside of a period, used from the next one on, which is this one */
	for (k = 0; k < 3 && b->one_shunt; k++) {
		s->duty[k] = o->duty[k];
		s->shift[k] = (double)o->shift[k];
		if (k < 2)
			s->pos[k] = 0.5 + (double)o->sample[k];
	}
	for (p = 0; p < n; p++)
		for (t = 0; t < ticks; t++) {
			double from = (double)t / ticks, end = (t + 1.0) / ticks;
			for (k = 0; k < 2 && b->one_shunt && p == n - 1; k++) {
				/* triggered at pos, held sample_time later: stop exactly there */
				double at = s->pos[k] + (double)(b->sample_time / b->pwm_dt);
				if (at >= from && at < end) {
					if (at > from)
						ms_tick(s, (at - from) * b->pwm_dt, from, at);
					from = at;
					s->dc[k] = ms_dc(s, at, ((double)b->window - s->dead) / s->pwm_dt - 0.0025, 0.0015);
				}
			}
			ms_tick(s, (end - from) * b->pwm_dt, from, end);
			for (k = 0; k < 3; k++)
				s->mean[k] += s->i[k] / (n * ticks);
			if (b->one_shunt && p == n - 1) {
				/* vf is the mean of a step: take the one that ends before the edge that may follow */
				double at = s->pos[1] + (double)((b->sample_time + b->scan_time) / b->pwm_dt) - 1.0 / ticks;
				if (at >= (double)t / ticks && at < end)
					memcpy(s->hv_pos, s->vf, sizeof s->hv_pos);
			}
			if (t == ticks / 2)
				for (k = 0; k < 3; k++) {
					high[k] = s->i[k];
					hv[k] = s->vf[k];
				}
		}
	for (k = 0; k < 3; k++) {
		double now = o->sample_high ? high[k] : s->i[k], a;
		if (s->ground_leak && k == 0)
			now += 6.0;
		a = now * s->gain[k] + s->offset[k] + s->noise * ms_noise(s);
		a = floor(a / (2.0 * s->sense_max) * 4096.0 + 0.5) / 4096.0 * 2.0 * s->sense_max;
		in->i[k] = (float)(a > s->sense_max ? s->sense_max : (a < -s->sense_max ? -s->sense_max : a));
		in->v[k] = (float)(o->sample_high ? hv[k] : s->vf[k]);
		if (b->one_shunt)
			in->v[k] = (float)(o->sample_high ? s->hv_pos[k] : s->vf[k]);
		s->duty[k] = o->duty[k];     /* loaded now, used in the coming period */
	}
	for (k = 0; k < 2 && b->one_shunt; k++) {
		double a = s->dc[k] + s->offset[0] + s->noise * ms_noise(s);
		a = floor(a / (2.0 * s->sense_max) * 4096.0 + 0.5) / 4096.0 * 2.0 * s->sense_max;
		in->dc[k] = (float)(a > s->sense_max ? s->sense_max : (a < -s->sense_max ? -s->sense_max : a));
		s->dc[k] = 0.0;
	}
	in->vbus = (float)s->vbus;
	in->hw_trip = false;
}

#endif
