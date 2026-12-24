/*
 * The two-phase converter of board V7, simulated edge by edge: MOSFETs with body diodes and dead
 * time, inductors that saturate, both capacitor banks, a generator with a rectifier, a battery that
 * can be disconnected, a starter, the comparators of the board and the times of sampling, calculation
 * and loading of new values as in the RT1064. One step is a 200th of a PWM period (62.5 ns).
 */
#ifndef BUCK_SIM_H
#define BUCK_SIM_H

#include <math.h>
#include <string.h>
#include "power/jl_buck.h"

#define BS_STEPS 200

typedef struct buck_sim buck_sim;
struct buck_sim {
	/* parts */
	double l[2], i_sat, r_on, r_l, v_diode, dead, c_in, c_out, esr_out;
	double v_gen, r_gen, l_gen, i_gen;           /* rectified open voltage, behind resistance and inductance */
	bool shorted_gen;
	double v_bat, r_bat, l_bat, i_bat;
	bool battery, high_shorted;
	double load, load_r, starter;                /* A at the output, ohm at the output (0: none), A at the input */
	double gain[2], offset[2], v_in_gain, v_out_gain;

	/* state */
	double i[2], c_v, v_in, v_out, t;
	int n[2];                                    /* place in the PWM period */
	jl_buck_leg leg[2];
	double high[2], low[2];
	bool from_before[2], reverse_ok, cut_all[2], cut_low[2], latched_v, latched_gate, saw_i, saw_rev, off;
	double over_t[2], under_t[2], ov_t;
	int slot;
	jl_buck_sample s;
	jl_buck_output next, now_o;
	bool fresh[2];

	/* results */
	double e_in, e_out, e_loss, v_in_max, v_out_max, v_out_min, i_max, i_min, e_back, boot[2], boot_min, both;
	long periods;

	/* In place of the functions below: the registers of a port, see test_port.c */
	void (*gates)(buck_sim *s, int k, bool *a, bool *b);
	void (*control)(buck_sim *s);
};

static inline jl_buck_board bs_board(void)
{
	jl_buck_board b;
	b.phases = 2; b.dt = 25e-6f; b.pwm_dt = 12.5e-6f; b.delay = 12.5e-6f; b.dead = 0.3e-6f; b.min_on = 0.25e-6f;
	b.l = 22e-6f; b.c_out = 2.1e-3f; b.i_peak = 29.0f; b.refresh = 2e-6f; b.refresh_every = 1e-3f; b.charge_s = 0.8e-3f;
	return b;
}

static inline jl_buck_config bs_config(void)
{
	jl_buck_config c;
	c.v_out = 28.0f; c.i_max = 40.0f; c.i_pass_max = 50.0f; c.v_in_min = 40.0f; c.v_in_max = 105.0f; c.v_out_max = 30.0f;
	c.v_out_min = 14.0f; c.soft_s = 0.02f;
	return c;
}

static inline void bs_clear(buck_sim *s)
{
	s->e_in = s->e_out = s->e_loss = s->e_back = s->both = 0.0;
	s->v_in_max = s->v_out_max = 0.0;
	s->v_out_min = 1e9;
	s->i_max = -1e9;
	s->i_min = 1e9;
	s->boot_min = 1e9;
	s->periods = 0;
}

static inline void bs_init(buck_sim *s)
{
	memset(s, 0, sizeof *s);
	s->l[0] = s->l[1] = 22e-6;
	s->i_sat = 40.0;
	s->r_on = 10e-3; s->r_l = 4e-3; s->v_diode = 0.8; s->dead = 0.3e-6;
	s->c_in = 470e-6; s->c_out = 2.1e-3; s->esr_out = 4e-3;
	s->v_gen = 0.0; s->r_gen = 0.4; s->l_gen = 60e-6;
	s->v_bat = 25.6; s->r_bat = 0.025; s->l_bat = 2e-6; s->battery = true;
	s->gain[0] = s->gain[1] = s->v_in_gain = s->v_out_gain = 1.0;
	s->v_in = s->v_bat - 0.8;
	s->c_v = s->v_out = s->v_bat;
	s->n[1] = BS_STEPS / 2;
	s->boot[0] = s->boot[1] = 0.0;
	bs_clear(s);
}

static inline float bs_adc(double v, double full, double low)        /* 12 bit from low to low + full */
{
	double c = floor((v - low) / full * 4096.0 + 0.5);
	return (float)((c < 0.0 ? 0.0 : (c > 4095.0 ? 4095.0 : c)) / 4096.0 * full + low);
}

/* Which gates are on at this place of the period, as the port programs the PWM unit */
static inline void bs_gates(const buck_sim *s, int k, bool *a, bool *b)
{
	double u = (s->n[k] + 0.5) / BS_STEPS, d = s->dead / 12.5e-6, h = 0.5 * s->high[k], low = s->low[k];

	*a = *b = false;
	switch (s->leg[k]) {
	case JL_BUCK_LEG_PWM:
		*a = h > 0.0 && fabs(u - 0.5) < h;
		if (low < 0.0)
			*b = (u < 0.5 - h - d && s->from_before[k]) || u > 0.5 + h + d;
		else if (s->from_before[k])
			*b = u < 0.5 - h - d && h > 0.0;
		else
			*b = u > 0.5 + h + d && u < 0.5 + h + d + low;
		break;
	case JL_BUCK_LEG_LOW:
		*b = u > 0.5 && u < 0.5 + low;
		break;
	case JL_BUCK_LEG_ON:
		*a = low <= 0.0 || fabs(u - 0.5) > 0.5 * low + d;
		*b = low > 0.0 && fabs(u - 0.5) < 0.5 * low;
		break;
	default:
		break;
	}
}

static inline void bs_tick(buck_sim *s, double dt)
{
	double into = 0.0, from = 0.0, il, bat = 0.0, load;
	int k;

	for (k = 0; k < 2; k++) {
		double v, was = s->i[k], q = was * was / (s->i_sat * s->i_sat), l = fmax(s->l[k] / (1.0 + q * q), 0.2 * s->l[k]);
		bool a, b;

		if (s->n[k] == 0) {                  /* new values, and the end of a cycle by cycle limit */
			bool rest = s->leg[k] == JL_BUCK_LEG_PWM && s->low[k] < 0.0 && !s->off;
			if (s->fresh[k]) {
				s->leg[k] = s->next.leg[k];
				s->high[k] = s->next.high[k];
				s->low[k] = s->next.low[k];
				s->fresh[k] = false;
			}
			s->from_before[k] = rest;
			s->cut_all[k] = s->cut_low[k] = false;
			s->periods++;
		}
		if (s->gates)
			s->gates(s, k, &a, &b);
		else
			bs_gates(s, k, &a, &b);
		if (a && b)
			s->both += dt;
		if ((s->off && !s->gates) || s->cut_all[k] || s->latched_v || s->latched_gate || s->boot[k] < 8.0)
			a = false;
		if ((s->off && !s->gates) || s->cut_all[k] || s->cut_low[k] || s->latched_v || s->latched_gate)
			b = false;
		if (s->high_shorted && k == 0)
			a = true;
		if (a)
			v = s->v_in - was * s->r_on;
		else if (b)
			v = -was * s->r_on;
		else
			v = was > 1e-6 ? -s->v_diode : (was < -1e-6 ? s->v_in + s->v_diode :
				(s->v_out > s->v_in + s->v_diode ? s->v_in + s->v_diode : s->v_out));
		s->i[k] = was + (v - s->v_out - was * s->r_l) / l * dt;
		if (!a && !b && was * s->i[k] < 0.0)
			s->i[k] = 0.0;               /* a diode does not conduct backward */
		il = 0.5 * (was + s->i[k]);
		into += il;
		if (a || (!b && was < 0.0) || (!b && was == 0.0 && il < 0.0)) {
			from += il;
			if (il < 0.0)
				s->e_back -= il * s->v_in * dt;
		}
		s->e_loss += (a || b ? il * il * s->r_on : fabs(il) * s->v_diode) * dt + il * il * s->r_l * dt;
		/* bootstrap: 10 uF, charged through 2.2 ohm and a diode while the node is low, 1.5 mA for the driver */
		s->boot[k] += (v < 0.5 && s->boot[k] < 11.2 ? (11.2 - s->boot[k]) / 2.2 / 10e-6 * dt : 0.0) - (s->boot[k] > 0.0 ? 150.0 * dt : 0.0);
		if (s->leg[k] == JL_BUCK_LEG_ON || (s->leg[k] == JL_BUCK_LEG_PWM && s->high[k] > 0.0))
			s->boot_min = fmin(s->boot_min, s->boot[k]);
		/* comparators with their filter */
		s->over_t[k] = s->i[k] > 29.0 ? s->over_t[k] + dt : 0.0;
		s->under_t[k] = s->i[k] < -5.0 ? s->under_t[k] + dt : 0.0;
		if (s->over_t[k] > 1.2e-6)
			s->cut_all[k] = s->saw_i = true;
		if (s->under_t[k] > 1.2e-6 && !s->reverse_ok)
			s->cut_low[k] = s->saw_rev = true;
		s->i_max = fmax(s->i_max, s->i[k]);
		s->i_min = fmin(s->i_min, s->i[k]);
		if (++s->n[k] >= BS_STEPS)
			s->n[k] = 0;
	}
	/* generator: current only one way, and none into the bus while it is shorted */
	{
		double v = s->shorted_gen ? -0.1 : s->v_in + 1.6;
		s->i_gen += (s->v_gen - s->i_gen * s->r_gen - v) / s->l_gen * dt;
		if (s->i_gen < 0.0)
			s->i_gen = 0.0;
		s->v_in += ((s->shorted_gen ? 0.0 : s->i_gen) - from - (s->v_in > 5.0 ? s->starter : 0.0)) / s->c_in * dt;
	}
	if (s->battery) {
		s->i_bat += (s->v_out - s->v_bat - s->i_bat * s->r_bat) / s->l_bat * dt;
		bat = s->i_bat;
	} else {
		s->i_bat = 0.0;
	}
	load = (s->v_out > 8.0 ? s->load : 0.0) + (s->load_r > 0.0 ? s->v_out / s->load_r : 0.0);
	s->c_v += (into - bat - load) / s->c_out * dt;
	if (s->c_v < 0.0)
		s->c_v = 0.0;
	s->v_out = s->c_v + (into - bat - load) * s->esr_out;
	s->e_in += from * s->v_in * dt;
	s->e_out += into * s->v_out * dt;
	s->v_in_max = fmax(s->v_in_max, s->v_in);
	s->v_out_max = fmax(s->v_out_max, s->v_out);
	s->v_out_min = fmin(s->v_out_min, s->v_out);
	s->ov_t = s->v_out > 33.0 || s->v_in > 110.0 ? s->ov_t + dt : 0.0;
	if (s->ov_t > 1.2e-6)
		s->latched_v = true;
	if (s->v_out < 12.5)
		s->latched_gate = true;
	s->t += dt;
}

/* One control period of 25 us. Phase 1 is sampled in the middle of its pulse, phase 2 six
 * microseconds later, the result is ready 3 us after that. */
static inline void bs_period(buck_sim *s, jl_buck *b)
{
	const double dt = 12.5e-6 / BS_STEPS;
	int k;

	for (k = 0; k < 2 * BS_STEPS; k++) {
		int at = s->n[0];
		if (k < BS_STEPS && at == BS_STEPS / 2)
			s->s.i[0] = bs_adc(s->i[0] * s->gain[0] + s->offset[0], 165.0, -82.5);
		if (k < BS_STEPS && at == BS_STEPS / 2 + 19)
			s->s.v_in = bs_adc(s->v_in * s->v_in_gain, 153.0, 0.0);
		if (k >= BS_STEPS && at == 0)
			s->s.i[1] = bs_adc(s->i[1] * s->gain[1] + s->offset[1], 165.0, -82.5);
		if (k >= BS_STEPS && at == 19)
			s->s.v_out = bs_adc(s->v_out * s->v_out_gain, 46.27, 0.0);
		if (k >= BS_STEPS && at == 48 && s->control) {
			s->control(s);
		} else if (k >= BS_STEPS && at == 48) {
			jl_buck_output o;
			bool closed = true;
			int j;
			s->s.trip_current = s->saw_i;
			s->s.trip_reverse = s->saw_rev;
			s->s.trip_voltage = s->latched_v;
			s->s.trip_gate = s->latched_gate;
			s->saw_i = s->saw_rev = false;
			jl_buck_step(b, &s->s, &o);
			for (j = 0; j < 2; j++)
				closed = closed && o.leg[j] == JL_BUCK_LEG_OFF;
			/* The latch goes when everything is off and the input is good again */
			if (closed && s->ov_t == 0.0)
				s->latched_v = false;
			if (closed && s->v_out > 13.0)
				s->latched_gate = false;
			s->off = closed || s->off;
			if (!closed && s->now_o.leg[0] != JL_BUCK_LEG_OFF)
				s->off = false;              /* opened one step after the values were written */
			s->now_o = o;
			s->next = o;
			s->fresh[0] = s->fresh[1] = true;
			s->reverse_ok = o.allow_reverse;
			s->shorted_gen = b->short_input;
		}
		bs_tick(s, dt);
	}
}

static inline void bs_run(buck_sim *s, jl_buck *b, double seconds)
{
	long n = (long)(seconds / 25e-6 + 0.5);
	while (n-- > 0)
		bs_period(s, b);
}

#endif
