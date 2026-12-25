/*
 * A permanent magnet generator on the starter bridge, simulated edge by edge: three phases with
 * inductance, six MOSFETs with their body diodes, the capacitors of the 100 V side and a converter
 * that takes constant power. The switching times come from the control under test.
 */
#ifndef GEN_SIM_H
#define GEN_SIM_H

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

typedef struct { double on, off; } gs_pulse;         /* parts of the period. on >= off: none */

typedef struct {
	/* parts */
	double volt_s;                  /* top of a phase voltage per electrical rad/s */
	double third;                   /* part of the third harmonic of the voltage. 5th: a third of it */
	double r, l, r_on, v_diode, r_diode, c, dead, delay;
	double power, amps;             /* load: constant power, constant current */
	double noise, offset[3], skew;  /* A; skew: sample later than planned, s */

	/* state */
	double f, turn, i[3], v_bus;    /* electrical Hz, angle in turns */
	double v[3];
	bool was[6];
	double since[6];                /* since the gate signal went low */

	/* what happened */
	double t, e_diode, e_fet, e_wire, q_bus, worst_back, i_top, v_top, both;
	unsigned seed;
} gen_sim;

static inline void gs_init(gen_sim *s)
{
	static const gen_sim none;
	*s = none;
	s->volt_s = 78.0 / sqrt(3.0) / (2000.0 * 6.283185307);       /* 78 V between two phases at 2 kHz */
	s->r = 0.02; s->l = 30e-6;
	s->r_on = 0.0085; s->v_diode = 0.6; s->r_diode = 0.004;      /* IPF067N20NM6, hot */
	s->c = 470e-6; s->dead = 0.3e-6; s->delay = 0.15e-6;
	s->f = 2000; s->v_bus = 70; s->seed = 1;
}

static inline void gs_clear(gen_sim *s)
{
	s->t = s->e_diode = s->e_fet = s->e_wire = s->q_bus = s->worst_back = s->i_top = s->v_top = s->both = 0;
}

static inline double gs_rnd(gen_sim *s)              /* -1..1 */
{
	s->seed = s->seed * 1103515245u + 12345u;
	return (double)(s->seed >> 8 & 0xFFFFu) / 32768.0 - 1.0;
}

static inline void gs_tick(gen_sim *s, double dt, const bool gate[6])
{
	double e[3], n = 0, w = 6.283185307 * s->f, bus = 0;
	bool open[3];
	int k, joined = 0;

	for (k = 0; k < 6; k++) {
		if (gate[k] && !s->was[k])
			s->since[k] = 0;
		s->since[k] = gate[k] == s->was[k] ? s->since[k] + dt : 0;
		s->was[k] = gate[k];
	}
	s->turn += s->f * dt;
	s->turn -= floor(s->turn);
	for (k = 0; k < 3; k++) {
		double a = 6.283185307 * (s->turn - k / 3.0);
		bool low = gate[k] ? s->since[k] >= s->delay : s->since[k] < s->delay && s->t > 1e-6;
		bool high = gate[k + 3] ? s->since[k + 3] >= s->delay : s->since[k + 3] < s->delay && s->t > 1e-6;

		e[k] = w * s->volt_s * (sin(a) + s->third * sin(3 * a) - s->third / 3 * sin(5 * a));
		open[k] = false;
		if (low && high)
			s->both += dt;
		if (low) {
			s->v[k] = -s->r_on * s->i[k];
			s->e_fet += s->r_on * s->i[k] * s->i[k] * dt;
			s->worst_back = fmax(s->worst_back, -s->i[k]);
		} else if (high) {
			s->v[k] = s->v_bus - s->r_on * s->i[k];
			s->e_fet += s->r_on * s->i[k] * s->i[k] * dt;
			s->worst_back = fmax(s->worst_back, s->i[k]);
			bus -= s->i[k];
		} else if (s->i[k] > 0) {
			s->v[k] = -s->v_diode - s->r_diode * s->i[k];
			s->e_diode -= s->v[k] * s->i[k] * dt;
		} else if (s->i[k] < 0) {
			s->v[k] = s->v_bus + s->v_diode - s->r_diode * s->i[k];
			s->e_diode -= (s->v[k] - s->v_bus) * s->i[k] * dt;
			bus -= s->i[k];
		} else {
			open[k] = true;
		}
		if (!open[k]) {
			n += s->v[k] - e[k];
			joined++;
		}
	}
	/* A phase without current joins in as soon as its diode sees the voltage. i: into the generator */
	if (joined < 2) {
		int hi = 0, lo = 0;
		for (k = 1; k < 3; k++) {
			hi = e[k] > e[hi] ? k : hi;
			lo = e[k] < e[lo] ? k : lo;
		}
		n = joined ? n : -(e[hi] + e[lo]) / 2 + s->v_bus / 2;
		for (k = 0; k < 3; k++)
			if (open[k])
				s->v[k] = e[k] + n;
		if (!joined && e[hi] - e[lo] > s->v_bus + 2 * s->v_diode) {
			s->i[hi] = -1e-6;
			s->i[lo] = 1e-6;
		} else if (joined == 1) {
			for (k = 0; k < 3; k++) {
				if (!open[k])
					s->i[k] = 0;
				else if (s->v[k] > s->v_bus + s->v_diode)
					s->i[k] = -1e-6;
				else if (s->v[k] < -s->v_diode)
					s->i[k] = 1e-6;
			}
		}
	} else {
		double old[3], sum = 0;
		n /= joined;
		for (k = 0; k < 3; k++) {
			old[k] = s->i[k];
			if (open[k]) {
				s->v[k] = e[k] + n;
				if (s->v[k] > s->v_bus + s->v_diode)
					s->i[k] = -1e-6;
				else if (s->v[k] < -s->v_diode)
					s->i[k] = 1e-6;
				continue;
			}
			s->i[k] += (s->v[k] - e[k] - n - s->r * s->i[k]) / s->l * dt;
			s->e_wire += s->r * s->i[k] * s->i[k] * dt;
			if (old[k] * s->i[k] < 0 && !gate[k] && !gate[k + 3] && s->since[k] > s->delay && s->since[k + 3] > s->delay)
				s->i[k] = 0;                 /* a diode does not conduct backward */
			s->i_top = fmax(s->i_top, fabs(s->i[k]));
		}
		for (k = 0; k < 3; k++)
			sum += s->i[k];
		for (k = 0, joined = 0; k < 3; k++)
			joined += s->i[k] != 0;
		for (k = 0; k < 3 && joined; k++)
			if (s->i[k] != 0)
				s->i[k] -= sum / joined;
	}
	s->v_bus += (bus - (s->v_bus > 10 ? s->power / s->v_bus : 0) - s->amps) / s->c * dt;
	s->v_bus = fmax(s->v_bus, 1);
	s->q_bus += bus * dt;
	s->v_top = fmax(s->v_top, s->v_bus);
	s->t += dt;
}

/* One control period, and the measurement at its end: current of the low side shunts, phase voltages.
 * cut: from this time on everything is off, s */
static inline void gs_period(gen_sim *s, double dt, const gs_pulse low[3], const gs_pulse high[3], double cut, float shunt[3], float volt[3])
{
	const int steps = (int)(dt / 0.2e-6 + 0.5);
	bool gate[6];
	int n, k;

	for (n = 0; n < steps; n++) {
		double at = (n + 0.5) / steps;
		for (k = 0; k < 3; k++) {
			gate[k] = low && at * dt < cut && at >= low[k].on && at < low[k].off;
			gate[k + 3] = high && at * dt < cut && at >= high[k].on && at < high[k].off;
		}
		gs_tick(s, dt / steps, gate);
		if (n == steps - 1 || (double)(steps - 1 - n) * dt / steps >= s->skew)
			for (k = 0; k < 3; k++) {
				double x = s->v[k] < 0.5 * s->v_bus ? s->i[k] : 0;
				shunt[k] = (float)(floor((x + s->offset[k] + s->noise * gs_rnd(s)) / 0.0403 + 0.5) * 0.0403);
				volt[k] = (float)fmax(s->v[k], 0);
			}
	}
}

#endif
