#include "jl_buck.h"

#define VOLTAGE_HZ 900.0f            /* bandwidth of the voltage control */
#define CURRENT_GAIN 0.45f           /* part of a current error that one step corrects */
#define MARGIN 1.0f                  /* A: a low side opens before the current is smaller than this */
#define DRAIN_AMPS 4.0f
#define SAME_V 2.5f                  /* input and output may be connected when they differ by less */

const char *jl_buck_config_error(const jl_buck_config *c, const jl_buck_board *b)
{
	float ripple;

	if (b->phases < 1 || b->phases > JL_BUCK_PHASES || !(b->dt > 0.0f && b->pwm_dt > 0.0f && b->pwm_dt <= 1.001f * b->dt &&
	    b->l > 0.0f && b->c_out > 0.0f && b->i_peak > 0.0f && b->refresh > 0.0f && b->refresh < 0.4f * b->pwm_dt &&
	    b->refresh_every >= b->dt && b->charge_s > 0.0f && b->dead >= 0.0f && b->dead < 0.1f * b->pwm_dt &&
	    b->min_on >= 0.0f && b->min_on < 0.1f * b->pwm_dt && b->delay >= 0.0f && b->delay <= 2.0f * b->dt))
		return "description of the board";
	if (!(c->v_out > 0.0f && c->i_max > 0.0f && c->i_pass_max >= 0.0f && c->v_in_min > 0.0f && c->v_in_max > 0.0f &&
	    c->v_out_max > 0.0f && c->v_out_min >= 0.0f && c->soft_s >= 0.0f && c->soft_s <= 10.0f))
		return "a value is missing or negative";
	if (!(c->v_out_max >= 1.04f * c->v_out))
		return "v_out_max is too close to v_out";
	if (!(c->v_out_min <= 0.8f * c->v_out))
		return "v_out_min is too close to v_out";
	if (!(c->v_in_min >= 1.15f * c->v_out))
		return "v_in_min is too close to v_out";
	if (!(c->v_in_max >= 1.3f * c->v_in_min))
		return "v_in_max is too close to v_in_min";
	ripple = (c->v_in_max - c->v_out) * c->v_out / c->v_in_max * b->pwm_dt / b->l;
	if (!(c->i_max / (float)b->phases + 0.5f * ripple <= 0.95f * b->i_peak))
		return "i_max with the ripple is above the hardware limit";
	return 0;
}

bool jl_buck_configure(jl_buck *b, const jl_buck_config *c)
{
	const jl_buck_board *p = &b->board;
	const char *e = jl_buck_config_error(c, p);

	if (e && !b->config_error && b->state != JL_BUCK_STOPPED && b->state != JL_BUCK_FAULT)
		return false;                /* it works: keep the good ones */
	b->cfg = *c;
	b->config_error = e;
	if (e) {
		b->state = JL_BUCK_FAULT;
		b->fault = JL_BF_CONFIG;
		return false;
	}
	b->kp_v = JL_TWO_PI * VOLTAGE_HZ * p->c_out;
	b->ki_v = b->kp_v * JL_TWO_PI * VOLTAGE_HZ * 0.12f * p->dt;
	b->kp_i = CURRENT_GAIN * p->l / p->dt;
	b->ki_i = 0.12f * b->kp_i;
	b->per_l = 1.0f / p->l;
	b->d_max = 1.0f - (2.0f * p->dead + jl_max(p->min_on, 0.02f * p->pwm_dt)) / p->pwm_dt;
	b->d_min = p->min_on / p->pwm_dt;
	if (b->fault == JL_BF_CONFIG) {
		b->fault = JL_BF_NONE;
		b->state = JL_BUCK_STOPPED;
	}
	return true;
}

void jl_buck_init(jl_buck *b, const jl_buck_config *c, const jl_buck_board *board)
{
	static const jl_buck empty;

	*b = empty;
	b->board = *board;
	b->derate = 1.0f;
	(void)jl_buck_configure(b, c);
}

void jl_buck_command(jl_buck *b, jl_buck_mode m) { b->want = m; }
void jl_buck_derate(jl_buck *b, float part) { b->derate = part >= 0.0f ? jl_min(part, 1.0f) : 0.0f; }

static void enter(jl_buck *b, jl_buck_state s)
{
	int k;

	b->state = s;
	b->t = b->t_bad = b->t_low = 0.0f;
	if (s == JL_BUCK_WORKING || s == JL_BUCK_DRAINING) {
		b->sum_i = b->soft = 0.0f;
		b->v_ref = 0.0f;
	}
	if (s != JL_BUCK_WORKING && s != JL_BUCK_DRAINING)
		for (k = 0; k < JL_BUCK_PHASES; k++) {
			b->duty[k] = b->x[k] = 0.0f;
			b->slow[k] = false;
		}
}

static void fail(jl_buck *b, jl_buck_fault f)
{
	b->fault = f;
	enter(b, JL_BUCK_FAULT);
}

void jl_buck_clear(jl_buck *b)
{
	b->short_input = false;
	b->t_high = b->trip_level = b->pause_level = 0.0f;
	if (b->state != JL_BUCK_FAULT || b->config_error)
		return;
	b->fault = JL_BF_NONE;
	enter(b, JL_BUCK_STOPPED);
}

const char *jl_buck_fault_name(jl_buck_fault f)
{
	static const char *const name[] = {
		"no fault", "wrong settings", "wrong signal", "current although it is off", "too much current", "reverse current",
		"short circuit at the output", "output voltage too high", "input voltage too high"
	};
	return (unsigned)f < sizeof name / sizeof *name ? name[f] : "?";
}

/* ---------------------------------------------------------------- control */

/* Currents of all phases to i_ref each. The sample is the middle of the triangle, so with
 * continuous current it is the mean value. Returns the sum of the mean currents. */
JL_FAST static float currents(jl_buck *b, const float i[], float i_ref, float v_in, float v_out, jl_buck_output *o)
{
	const jl_buck_board *p = &b->board;
	float per_v = 1.0f / v_in, d_cont = jl_min(v_out * per_v, 1.0f), over = jl_max(v_in - v_out, 0.1f);
	float base = d_cont, sum = 0.0f;
	int k;

	/* At small currents the inductor is empty before the period ends: then this duty cycle gives i_ref */
	if (i_ref < 0.5f * over * d_cont * p->pwm_dt * b->per_l)
		base = jl_min(d_cont, jl_sqrt(2.0f * p->l * jl_max(i_ref, 0.0f) * v_out / (over * v_in * p->pwm_dt)));
	for (k = 0; k < p->phases; k++) {
		float now = i[k], d, e, up, valley, change;

		if (b->duty[k] < d_cont && !b->slow[k]) {
			now *= b->duty[k] / d_cont;    /* pulses with a pause between them */
			sum += now;
		} else {
			sum += now;
			now += (b->duty[k] * v_in - v_out) * p->delay * b->per_l;      /* until this step works */
		}
		e = i_ref - now;
		if (i_ref < 0.05f) {
			d = b->x[k] = 0.0f;
		} else {
			b->x[k] = jl_clamp(b->x[k] + b->ki_i * e, -0.1f * v_in, 0.1f * v_in);
			d = jl_clamp(base + (b->kp_i * e + b->x[k]) * per_v, 0.0f, b->d_max);
		}
		if (d < b->d_min)
			d = 0.0f;

		/* How long may the low side stay on without a reversal, also at the end of the coming step? */
		up = over * d * p->pwm_dt * b->per_l;
		change = (d * v_in - v_out) * p->dt * b->per_l;
		valley = now + jl_min(change, 0.0f) - 0.5f * up;
		o->leg[k] = JL_BUCK_LEG_PWM;
		o->high[k] = d;
		b->slow[k] = valley > MARGIN && i[k] > 0.0f;
		if (b->slow[k]) {
			o->low[k] = -1.0f;
		} else {
			float fall = 0.75f * up * p->l / jl_max(v_out, 1.0f) - 2.0f * p->dead;
			float part = jl_min(fall / p->pwm_dt, 1.0f - d - 3.0f * p->dead / p->pwm_dt);
			o->low[k] = d > 0.0f && i[k] > -MARGIN && part * p->pwm_dt > p->min_on ? part : 0.0f;
		}
		/* Without pulses for a long time the bootstrap supply runs empty */
		b->idle[k] = o->low[k] != 0.0f ? 0.0f : b->idle[k] + p->dt;
		if (b->idle[k] > 4.0f * p->refresh_every && d == 0.0f && i[k] < 0.5f && v_in > b->cfg.v_in_min) {
			o->leg[k] = JL_BUCK_LEG_LOW;
			o->low[k] = p->refresh / p->pwm_dt;
			b->idle[k] = 0.0f;
		}
		b->duty[k] = d;
	}
	return sum;
}

JL_FAST static float work(jl_buck *b, const float i[], const jl_buck_sample *s, jl_buck_output *o)
{
	const jl_buck_config *c = &b->cfg;
	const jl_buck_board *p = &b->board;
	float want, e, limit;

	b->soft = jl_min(b->soft + p->dt / jl_max(b->pauses && b->pause_level > 0.5f ? 0.002f : c->soft_s, p->dt), 1.0f);
	limit = c->i_max * jl_min(b->soft, b->derate);
	if (b->state == JL_BUCK_DRAINING) {
		limit = jl_min(limit, DRAIN_AMPS);
	} else {
		/* A generator at its limit loses voltage: ask for less instead of pulling it down */
		float low = 1.02f * c->v_in_min;
		limit = jl_min(limit, c->i_max * jl_max((s->v_in - low) / (0.15f * low), 0.0f));
	}
	b->i_limit = limit;

	if (b->v_ref <= 0.0f)
		b->v_ref = jl_min(s->v_out, c->v_out);
	b->v_ref = jl_ramp(b->v_ref, c->v_out, 500.0f * p->dt);
	e = b->v_ref - s->v_out;
	want = b->kp_v * e + b->sum_i;
	if ((want < limit || e < 0.0f) && (want > 0.0f || e > 0.0f))
		b->sum_i += b->ki_v * e;
	b->sum_i = jl_clamp(b->sum_i, 0.0f, limit);
	want = jl_clamp(want, 0.0f, limit);
	/* The battery has gone and the inductors still bring what it took: stop at once */
	if (s->v_out > c->v_out * 1.03f || s->v_out > c->v_out_max)
		want = 0.0f;
	return currents(b, i, want / (float)p->phases, jl_max(s->v_in, 1.0f), jl_max(s->v_out, 0.5f), o);
}

/* The high sides stay on. One after the other gets a short gap, in which its bootstrap supply is charged. */
JL_FAST static void pass(jl_buck *b, jl_buck_output *o)
{
	const jl_buck_board *p = &b->board;
	int k;

	b->t_refresh += p->dt;
	for (k = 0; k < p->phases; k++)
		o->leg[k] = JL_BUCK_LEG_ON;
	if (b->t_refresh * (float)p->phases >= p->refresh_every) {
		b->t_refresh = 0.0f;
		o->low[b->refresh_phase] = p->refresh / p->pwm_dt;
		if (++b->refresh_phase >= p->phases)
			b->refresh_phase = 0;
	}
	o->allow_reverse = true;
}

/* ------------------------------------------------------------- supervision */

JL_FAST static bool watch(jl_buck *b, const float i[], const jl_buck_sample *s)
{
	const jl_buck_config *c = &b->cfg;
	const jl_buck_board *p = &b->board;
	float most = 0.0f;
	int k;

	for (k = 0; k < p->phases; k++)
		most = jl_max(most, jl_abs(i[k]));

	/* Too much voltage at the input, or an output that stays high although no current is asked for:
	 * the generator has to be shorted. */
	if (s->v_in > c->v_in_max)
		b->t_high += p->dt;
	else if (s->v_out > c->v_out_max)
		b->t_high += 0.1f * p->dt;
	else
		b->t_high = 0.0f;
	if (b->t_high > 1.5f * p->dt && !b->short_input) {
		b->short_input = true;
		fail(b, s->v_in > c->v_in_max ? JL_BF_INPUT_HIGH : JL_BF_OUTPUT_HIGH);
		return false;
	}
	if (b->state == JL_BUCK_FAULT)
		return false;

	/* The hardware limits work in every PWM period. All the time means that something is broken */
	b->trip_level *= 1.0f - p->dt / 0.05f;
	if ((s->trip_current || s->trip_reverse) && b->state != JL_BUCK_STOPPED) {
		b->trips_current += s->trip_current;
		b->trips_reverse += s->trip_reverse;
		b->trip_level += p->dt / 0.005f;
		if (b->trip_level > 1.0f) {
			fail(b, s->trip_current ? JL_BF_OVERCURRENT : JL_BF_REVERSE);
			return false;
		}
	}
	b->pause_level = jl_max(b->pause_level - p->dt, 0.0f);
	if (s->trip_voltage || s->trip_gate) {
		if (b->state != JL_BUCK_PAUSE && b->state != JL_BUCK_STOPPED) {
			b->trips_voltage += s->trip_voltage;
			b->trips_gate += s->trip_gate;
			b->pauses++;
			b->pause_level += 1.0f;
			if (s->trip_voltage && b->pause_level > 8.0f) {
				fail(b, JL_BF_OUTPUT_HIGH);
				return false;
			}
			enter(b, JL_BUCK_PAUSE);
		}
		b->t = 0.0f;
	}

	if (b->state == JL_BUCK_STOPPED && b->t > 0.003f) {
		b->t_bad = most > 3.0f ? b->t_bad + p->dt : 0.0f;
		if (b->t_bad > 0.002f) {
			/* A shorted high side also pulls the generator down to the output voltage */
			b->short_input = s->v_in > s->v_out && s->v_in < s->v_out + 5.0f;
			fail(b, JL_BF_CURRENT_OFF);
			return false;
		}
	} else if (b->state == JL_BUCK_PASSING) {
		b->t_bad = most > 1.3f * c->i_pass_max / (float)p->phases + 5.0f ? b->t_bad + p->dt : 0.0f;
		if (b->t_bad > 0.0005f) {
			fail(b, JL_BF_OVERCURRENT);
			return false;
		}
	} else if (b->state == JL_BUCK_WORKING) {
		b->t_low = s->v_out < c->v_out_min ? b->t_low + p->dt : 0.0f;
		if (b->t_low > 0.002f) {
			fail(b, JL_BF_OUTPUT_SHORT);
			return false;
		}
	}
	return true;
}

JL_FAST void jl_buck_step(jl_buck *b, const jl_buck_sample *s, jl_buck_output *o)
{
	const jl_buck_board *p = &b->board;
	const jl_buck_config *c = &b->cfg;
	float i[JL_BUCK_PHASES], sum = 0.0f, all = s->v_in + s->v_out;
	int k;

	for (k = 0; k < JL_BUCK_PHASES; k++) {
		o->leg[k] = JL_BUCK_LEG_OFF;
		o->high[k] = o->low[k] = i[k] = 0.0f;
	}
	o->allow_reverse = false;
	for (k = 0; k < p->phases && k < JL_BUCK_PHASES; k++)
		all += s->i[k];
	if (b->config_error)
		return;
	if (!jl_finite(all)) {
		if (++b->bad > 1 && b->state != JL_BUCK_FAULT)
			fail(b, JL_BF_SIGNAL);
		return;
	}
	b->bad = 0;
	for (k = 0; k < p->phases; k++) {
		if (b->state == JL_BUCK_STOPPED && b->t > 0.002f && jl_abs(s->i[k]) < 2.0f)
			b->zero[k] += 0.005f * (s->i[k] - b->zero[k]);
		i[k] = s->i[k] - b->zero[k];
		sum += i[k];
	}
	b->v_in += 0.05f * (s->v_in - b->v_in);
	b->v_out += 0.05f * (s->v_out - b->v_out);
	b->t += p->dt;

	if (!watch(b, i, s)) {
		b->i_out *= 0.95f;
		return;
	}
	if (b->state > JL_BUCK_STOPPED && b->want == JL_BUCK_OFF)
		enter(b, JL_BUCK_STOPPED);

	switch (b->state) {
	case JL_BUCK_STOPPED:
		if (b->want != JL_BUCK_OFF && b->t > 0.004f && !s->trip_voltage && !s->trip_gate &&
		    (b->want == JL_BUCK_PASS || s->v_in > 1.05f * c->v_in_min))
			enter(b, JL_BUCK_CHARGING);
		break;
	case JL_BUCK_CHARGING:               /* the bootstrap supplies */
		if (b->t < p->charge_s) {
			for (k = 0; k < p->phases; k++) {
				o->leg[k] = JL_BUCK_LEG_LOW;
				o->low[k] = p->refresh / p->pwm_dt;
			}
			o->allow_reverse = true;
			break;
		}
		b->t_refresh = 0.0f;
		enter(b, b->want == JL_BUCK_DOWN ? JL_BUCK_WORKING :
			(s->v_in > s->v_out + SAME_V ? JL_BUCK_DRAINING : JL_BUCK_PASSING));
		o->allow_reverse = true;     /* what is left of the pulses */
		break;
	case JL_BUCK_PAUSE:                  /* the bootstrap supplies stay good for some milliseconds */
		if (b->t > 0.0001f && s->v_out < c->v_out + 0.5f * (c->v_out_max - c->v_out) && s->v_in < 0.98f * c->v_in_max)
			enter(b, b->want == JL_BUCK_DOWN && b->t < 0.005f ? JL_BUCK_WORKING : JL_BUCK_STOPPED);
		break;
	case JL_BUCK_DRAINING:               /* a charged input must not be connected to the output */
		if (b->want != JL_BUCK_PASS)
			enter(b, JL_BUCK_STOPPED);
		else if (s->v_in < s->v_out + SAME_V)
			enter(b, JL_BUCK_PASSING);
		else
			sum = work(b, i, s, o);
		break;
	case JL_BUCK_WORKING:
		if (b->want != JL_BUCK_DOWN)
			enter(b, JL_BUCK_STOPPED);
		else
			sum = work(b, i, s, o);
		break;
	case JL_BUCK_PASSING:
		if (b->want != JL_BUCK_PASS || s->v_in > s->v_out + 2.0f * SAME_V)
			enter(b, JL_BUCK_STOPPED);   /* a generator that turns too fast, or a high side that is not on */
		else
			pass(b, o);
		break;
	default:
		break;
	}
	b->i_out += 0.05f * (sum - b->i_out);
}
