#include "ecu_app.h"

/*
 * Automatic tuning. Every result is only a proposal: it is shown, and used after the
 * user accepts it with the engine off.
 */

/* Somebody has to watch: the page sends its state several times per second. */
static bool watched(const ecu_app *a) { return a->in.link_ok && a->station_seen && a->now_ms - a->station_ms < 1500u; }

/* Puts back what a run has changed. */
void ecu_tune_end(ecu_app *a)
{
	a->vibe.learning = false;
	if (a->tune.kind == ECU_TUNE_GOVERNOR && a->tune.state == ECU_TS_BUSY && a->tune.t > 0.0f) {
		a->active.engine.kp_speed = a->tune.value[0];
		a->active.engine.ki_speed = a->tune.value[1];
	}
}

static void finish(ecu_app *a, ecu_tune_state state, const char *text)
{
	ecu_tune_end(a);
	a->tune.state = state;
	a->tune.text = text;
	a->send_tune = true;
	ecu_text(a, state == ECU_TS_FAILED ? 1 : 0, text);
}

void ecu_tune_halt(ecu_app *a)
{
	if (a->tune.kind == ECU_TUNE_MOTOR && a->tune.state == ECU_TS_BUSY)
		finish(a, ECU_TS_FAILED, "stopped");
}

void ecu_tune_start(ecu_app *a, ecu_tune_kind kind, int which)
{
	static const ecu_tune empty;
	ecu_tune *t = &a->tune;

	*t = empty;
	t->kind = kind;
	t->which = which;
	t->noise = 0x1F35u;
	t->state = ECU_TS_BUSY;
	t->text = "running";
	a->send_tune = true;
	if ((kind == ECU_TUNE_SURVEY || kind == ECU_TUNE_GOVERNOR) && a->engine.mode != JC_RUN)
		finish(a, ECU_TS_FAILED, "the engine has to run at idle first");
	else if (kind == ECU_TUNE_MOTOR && (a->engine.mode != JC_OFF || which < 0 || which >= ECU_MOTORS))
		finish(a, ECU_TS_FAILED, "motors are measured with the engine off");
	else if (kind == ECU_TUNE_SURVEY) {
		jl_vibe_clear_map(&a->vibe);
		a->vibe.learning = true;
	} else if (kind == ECU_TUNE_THROTTLE) {
		t->value[0] = 1.0e9f;
		t->value[1] = -1.0e9f;
	}
}

/* --------------------------------------------------- survey of the engine */

/* Steady fuel over speed is close to a + b n^2. Fitted, it fills what was not measured. */
static void propose_fuel(ecu_app *a)
{
	ecu_tune *t = &a->tune;
	const jc_profile *p = &a->active.engine;
	double n = 0, x = 0, y = 0, xx = 0, xy = 0, sa, sb;
	int i, k;

	for (i = 0; i < t->n; i++) {
		double q = (double)t->point[i].rpm / (double)p->max_rpm;
		q *= q;
		n += 1; x += q; y += (double)t->point[i].fuel; xx += q * q; xy += q * (double)t->point[i].fuel;
	}
	sb = (n * xy - x * y) / (n * xx - x * x);
	sa = (y - sb * x) / n;
	for (i = 0; i < JC_FUEL_POINTS; i++)
		t->fuel[i] = p->fuel[i];
	/* Two points below idle belong to the start and stay, from idle on all are new. */
	for (i = 2; i < JC_FUEL_POINTS; i++) {
		float rpm = p->idle_rpm + (p->max_rpm - p->idle_rpm) * (float)(i - 2) / (float)(JC_FUEL_POINTS - 3), steady;
		float q = rpm / p->max_rpm;
		steady = (float)(sa + sb * (double)(q * q));
		for (k = 0; k + 1 < t->n; k++)       /* measured here: take that */
			if (rpm >= t->point[k].rpm && rpm <= t->point[k + 1].rpm) {
				float z = (rpm - t->point[k].rpm) / jl_max(t->point[k + 1].rpm - t->point[k].rpm, 1.0f);
				steady = t->point[k].fuel + z * (t->point[k + 1].fuel - t->point[k].fuel);
			}
		t->fuel[i].rpm = rpm;
		t->fuel[i].min_fuel = jl_clamp(steady * a->active.tune_low, 0.001f, 0.98f);
		t->fuel[i].max_fuel = jl_clamp(steady * a->active.tune_high + 0.02f, t->fuel[i].min_fuel + 0.01f, 1.0f);
	}
	for (i = 1; i >= 0; i--)
		if (t->fuel[i].rpm >= t->fuel[i + 1].rpm)
			t->fuel[i].rpm = i ? 0.5f * t->fuel[2].rpm : 0.0f;
}

static void survey(ecu_app *a, float dt)
{
	ecu_tune *t = &a->tune;
	const ecu_settings *s = &a->active;
	const jc_profile *p = &s->engine;
	int points = (int)s->tune_points;
	float top = p->idle_rpm + s->tune_top * (p->max_rpm - p->idle_rpm);
	float want = p->idle_rpm + (top - p->idle_rpm) * (float)t->step / (float)(points - 1);

	if (a->engine.mode != JC_RUN) {
		finish(a, ECU_TS_FAILED, "the engine was stopped");
		return;
	}
	if (!watched(a)) {
		finish(a, ECU_TS_FAILED, "connection lost");
		return;
	}
	if (a->vibe.state >= JL_VIBE_TRIP_LEVEL) {
		finish(a, ECU_TS_FAILED, "too much vibration");
		return;
	}
	a->in.hold_rpm = want;
	t->t += dt;
	t->settled = jl_abs(a->engine.rpm - want) < 0.006f * p->max_rpm ? t->settled + dt : 0.0f;
	if (t->settled == 0.0f)
		t->sum[0] = t->sum[1] = t->sum[2] = t->sum[3] = t->wait = 0.0f;
	if (t->settled > s->tune_settle_s) {
		t->sum[0] += a->engine.rpm; t->sum[1] += a->out.fuel; t->sum[2] += a->engine.egt;
		t->sum[3] += a->vibe.shaft_mms;
		t->wait += 1.0f;
	}
	if (t->settled > s->tune_settle_s + 1.5f) {
		ecu_point *q = &t->point[t->n++];
		q->rpm = t->sum[0] / t->wait;
		q->fuel = t->sum[1] / t->wait / a->engine.air_fuel;
		q->egt = t->sum[2] / t->wait;
		q->shaft = t->sum[3] / t->wait;
		t->step++;
		t->t = t->settled = t->wait = 0.0f;
		t->sum[0] = t->sum[1] = t->sum[2] = t->sum[3] = 0.0f;
		a->send_tune = true;
	} else if (t->t > 15.0f + 3.0f * s->tune_settle_s + (top - p->idle_rpm) / p->accel) {
		t->top_reached = true;               /* hotter than allowed: this is the end of the range */
	}
	t->progress = (float)t->step / (float)points;
	if (t->step >= points || t->top_reached) {
		if (t->n < 4) {
			finish(a, ECU_TS_FAILED, "too few speeds could be held");
			return;
		}
		propose_fuel(a);
		t->bands = jl_vibe_bands(&a->vibe, t->band);
		finish(a, ECU_TS_DONE, t->top_reached ? "done; the top speeds could not be held, their fuel is extrapolated" : "done");
	}
}

/* ------------------------------------------------------------- governor */

#define SAMPLE_S 0.1f

/* Solves the 4 x 4 system; false if the engine was not moved enough. */
static bool solve(double m[4][5], double x[4])
{
	int i, j, k;
	for (i = 0; i < 4; i++) {
		int best = i;
		for (j = i + 1; j < 4; j++)
			if ((m[j][i] < 0 ? -m[j][i] : m[j][i]) > (m[best][i] < 0 ? -m[best][i] : m[best][i]))
				best = j;
		for (k = 0; k < 5; k++) {
			double h = m[i][k];
			m[i][k] = m[best][k];
			m[best][k] = h;
		}
		if (m[i][i] < 1e-12 && m[i][i] > -1e-12)
			return false;
		for (j = 0; j < 4; j++)
			if (j != i) {
				double f = m[j][i] / m[i][i];
				for (k = i; k < 5; k++)
					m[j][k] -= f * m[i][k];
			}
	}
	for (i = 0; i < 4; i++)
		x[i] = m[i][4] / m[i][i];
	return true;
}

static void governor(ecu_app *a, float dt)
{
	ecu_tune *t = &a->tune;
	const ecu_settings *s = &a->active;
	const jc_profile *p = &s->engine;
	const float total = 45.0f, lead = 4.0f;
	int i, j;

	if (a->engine.mode != JC_RUN || !watched(a)) {
		finish(a, ECU_TS_FAILED, a->engine.mode != JC_RUN ? "the engine was stopped" : "connection lost");
		return;
	}
	a->in.hold_rpm = p->idle_rpm + 0.5f * (p->max_rpm - p->idle_rpm);
	if (t->t == 0.0f) {
		t->value[0] = p->kp_speed;
		t->value[1] = p->ki_speed;
	}
	t->t += dt;
	if (t->t < lead + 4.0f)
		return;                              /* get there first */
	/* The governor would hide the answer of the engine, so it is weak meanwhile. All
	 * limits stay in force. */
	a->active.engine.kp_speed = 0.25f * t->value[0];
	a->active.engine.ki_speed = 0.1f * t->value[1];
	/* A pseudo-random step in the fuel every 0.5 s */
	t->settled += dt;
	if (t->settled >= 0.5f) {
		t->settled = 0.0f;
		t->noise = t->noise >> 1 ^ ((t->noise & 1u) ? 0xB400u : 0u);
	}
	a->in.fuel_offset = t->noise & 1u ? s->tune_step : -s->tune_step;
	t->sum[0] += a->out.fuel / a->engine.air_fuel;       /* what was given in the last interval */
	t->sum[1] += 1.0f;
	t->sample_t += dt;
	if (t->sample_t >= SAMPLE_S - 0.5f * dt) {
		double row[5];
		float x = a->engine.rpm / p->max_rpm, u = t->sum[0] / t->sum[1];
		if (t->n++ > 1) {
			row[0] = (double)t->x_old - 0.5; row[1] = (double)u - 0.3; row[2] = (double)t->u_old - 0.3; row[3] = 1;
			row[4] = (double)(x - t->x_old);
			for (i = 0; i < 4; i++)
				for (j = 0; j < 5; j++)
					t->s[i][j] += row[i] * row[j];
		}
		t->x_old = x;
		t->u_old = u;
		t->sum[0] = t->sum[1] = 0.0f;
		t->sample_t -= SAMPLE_S;
	}
	t->progress = (t->t - lead) / (total - lead);
	if (t->t < total)
		return;
	{
		double m[4][5], r[4];
		float tau, gain, want = s->tune_response_s;
		for (i = 0; i < 4; i++)
			for (j = 0; j < 5; j++)
				m[i][j] = t->s[i][j];
		if (!solve(m, r) || !(r[0] < -0.002) || !(r[0] > -0.9) || !(r[1] + r[2] > 0.0005)) {
			finish(a, ECU_TS_FAILED, "the answer of the engine was not clear enough; try a larger step");
			return;
		}
		tau = -SAMPLE_S / jl_ln(1.0f + (float)r[0]);
		gain = (float)(-(r[1] + r[2]) / r[0]);
		ecu_tune_end(a);
		t->t = 0.0f;                         /* put back already */
		t->value[2] = tau;
		t->value[3] = gain;
		t->value[0] = jl_clamp(tau / (gain * want), 0.05f, 20.0f);
		t->value[1] = jl_clamp(1.0f / (gain * want), 0.05f, 50.0f);
		finish(a, ECU_TS_DONE, "done");
	}
}

/* ----------------------------------------------------------------- others */

void ecu_tune_step(ecu_app *a, const ecu_measure *m, float dt)
{
	ecu_tune *t = &a->tune;

	if (t->state != ECU_TS_BUSY)
		return;
	switch (t->kind) {
	case ECU_TUNE_SURVEY: survey(a, dt); break;
	case ECU_TUNE_GOVERNOR: governor(a, dt); break;
	case ECU_TUNE_MOTOR:
		t->t += dt;
		t->progress = jl_min(t->t / 20.0f, 0.95f);
		if (a->engine.mode != JC_OFF)
			finish(a, ECU_TS_FAILED, "stopped");
		else if (m->ident == ECU_IDENT_DONE && t->t > 0.2f) {
			t->value[0] = m->ident_r; t->value[1] = m->ident_ld; t->value[2] = m->ident_lq;
			t->value[3] = m->ident_flux; t->value[4] = m->ident_j;
			finish(a, ECU_TS_DONE, "done");
		} else if ((m->ident == ECU_IDENT_FAILED && t->t > 0.2f) || t->t > 60.0f)
			finish(a, ECU_TS_FAILED, "the motor could not be measured");
		break;
	case ECU_TUNE_THROTTLE: {
		bool rc = (int)a->active.cmd_source != ECU_SOURCE_ANALOG;
		jc_signal in = rc ? m->rc_us : m->throttle_v;
		t->t += dt;
		t->progress = jl_min(t->t / 15.0f, 1.0f);
		if (in.valid) {
			t->value[0] = jl_min(t->value[0], in.value);
			t->value[1] = jl_max(t->value[1], in.value);
		}
		t->value[2] = in.value;
		if (t->t > 15.0f) {
			if (t->value[1] - t->value[0] < (rc ? 200.0f : 0.5f))
				finish(a, ECU_TS_FAILED, "the stick was not moved over its whole way");
			else
				finish(a, ECU_TS_DONE, "done");
		}
		break;
	}
	default: finish(a, ECU_TS_IDLE, "");
	}
	if (a->tune.state == ECU_TS_BUSY && (int32_t)(a->now_ms - a->tune_due) >= 0) {
		a->tune_due = a->now_ms + 500u;
		a->send_tune = true;
	}
}

static void put(ecu_app *a, const char *key, float v)
{
	const jl_param *t = ecu_params(a);
	int i = jl_param_find(t, ecu_param_count(), key);
	if (i >= 0)
		(void)jl_param_set(t, ecu_param_count(), i, jl_clamp(v, t[i].min, t[i].max), false);
}

/* Returns why it is refused, or 0. */
const char *ecu_tune_accept(ecu_app *a)
{
	ecu_tune *t = &a->tune;
	ecu_settings *s = &a->edit;
	int i;

	if (t->state != ECU_TS_DONE)
		return "there is no result";
	if (ecu_running(a))
		return "stop the engine first";
	switch (t->kind) {
	case ECU_TUNE_SURVEY:
		for (i = 0; i < JC_FUEL_POINTS; i++)
			s->engine.fuel[i] = t->fuel[i];
		for (i = 0; i < JC_AVOID_BANDS; i++) {
			s->engine.avoid[i].low = i < t->bands ? t->band[i].low : 0.0f;
			s->engine.avoid[i].high = i < t->bands ? t->band[i].high : 0.0f;
		}
		jl_vibe_take_baseline(&a->vibe);
		break;
	case ECU_TUNE_GOVERNOR:
		put(a, "governor.kp_speed", t->value[0]);
		put(a, "governor.ki_speed", t->value[1]);
		break;
	case ECU_TUNE_MOTOR: {
		jl_motor_config *c = &s->motor[t->which];
		c->r = t->value[0]; c->ld = t->value[1]; c->lq = t->value[2]; c->flux = t->value[3]; c->j = t->value[4];
		break;
	}
	case ECU_TUNE_THROTTLE:
		if ((int)a->active.cmd_source == ECU_SOURCE_ANALOG) {
			float edge = 0.02f * (t->value[1] - t->value[0]);
			put(a, "command.adc_low", t->value[0] + edge);
			put(a, "command.adc_high", t->value[1] - edge);
		} else {
			put(a, "command.rc_low", t->value[0] + 10.0f);
			put(a, "command.rc_high", t->value[1] - 10.0f);
		}
		break;
	default: break;
	}
	a->unsaved = true;
	ecu_apply(a);
	t->state = ECU_TS_IDLE;
	a->send_tune = true;
	return a->pending_error;
}
