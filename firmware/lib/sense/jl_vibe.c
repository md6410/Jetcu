#include "jl_vibe.h"

static const float ORDER[3] = { 1.0f, 2.0f, 0.5f };
#define G_TO_MMS 9806.65f

static void begin_window(jl_vibe *v)
{
	int a, k;
	v->n = 0;
	v->rpm_sum = 0.0f;
	v->rpm_low = 1.0e9f;
	v->rpm_high = 0.0f;
	v->clip_now = false;
	for (k = 0; k < 3; k++) {
		v->osc_c[k] = 1.0f;
		v->osc_s[k] = 0.0f;
		v->sum[k] = v->sum2[k] = 0.0f;
		for (a = 0; a < 3; a++)
			v->re[k][a] = v->im[k][a] = 0.0f;
	}
}

void jl_vibe_init(jl_vibe *v, const jl_vibe_config *c)
{
	static const jl_vibe empty;
	*v = empty;
	v->cfg = *c;
	v->window = (int)(0.125f * c->sample_hz);
	begin_window(v);
}

void jl_vibe_clear_map(jl_vibe *v)
{
	static const jl_vibe_map empty;
	v->map = empty;
}

void jl_vibe_take_baseline(jl_vibe *v)
{
	v->base = v->map;
	v->has_base = true;
}

static int bin_of(const jl_vibe *v, float rpm)
{
	int b = (int)(rpm / v->cfg.rpm_top * (float)JL_VIBE_BINS);
	return b < 0 ? 0 : (b >= JL_VIBE_BINS ? JL_VIBE_BINS - 1 : b);
}

float jl_vibe_coverage(const jl_vibe *v, const jl_vibe_map *m, float from, float to)
{
	int a = bin_of(v, from), b = bin_of(v, to), k, have = 0;
	for (k = a; k <= b; k++)
		have += m->bin[k].count > 0;
	return (float)have / (float)(b - a + 1);
}

static bool longer(float *timer, bool now, float dt, float limit)
{
	*timer = now ? *timer + dt : 0.0f;
	return now && *timer >= limit;
}

static void judge(jl_vibe *v, float rpm, bool steady)
{
	const jl_vibe_config *c = &v->cfg;
	const jl_vibe_bin *b = &v->base.bin[bin_of(v, rpm)];
	float dt = (float)v->window / c->sample_hz, r1 = 0.0f, r2 = 0.0f;
	bool jump, level, change;
	jl_vibe_state s = JL_VIBE_GOOD;

	v->ratio = 0.0f;
	if (v->has_base && b->count > 0) {
		r1 = v->shaft_mms / jl_max(b->shaft, c->floor_mms);
		r2 = v->high_g / jl_max(b->high, c->floor_g);
		v->ratio = jl_max(r1, r2);
	}

	/* A jump: at the same speed as before, but suddenly much more */
	jump = c->jump_ratio > 0.0f && steady && v->slow_rpm > 0.0f && jl_abs(rpm - v->slow_rpm) < 0.015f * c->rpm_top &&
		(v->shaft_mms > c->jump_ratio * jl_max(v->slow_shaft, c->floor_mms) ||
		 v->high_g > c->jump_ratio * jl_max(v->slow_high, c->floor_g));
	if (jump)
		v->jump_s = 5.0f;                /* keep it visible for a while */
	else
		v->jump_s = jl_max(v->jump_s - dt, 0.0f);
	if (jl_abs(rpm - v->slow_rpm) >= 0.015f * c->rpm_top) {
		v->slow_rpm = rpm;
		v->slow_shaft = v->shaft_mms;
		v->slow_high = v->high_g;
	} else if (!jump) {
		jl_lp(&v->slow_shaft, v->shaft_mms, 0.1f);
		jl_lp(&v->slow_high, v->high_g, 0.1f);
	}

	level = longer(&v->over_s[0], c->warn_mms > 0.0f && (v->shaft_mms > c->warn_mms || v->clipped), dt, c->hold_s);
	change = longer(&v->over_s[1], c->warn_ratio > 0.0f && v->ratio > c->warn_ratio, dt, c->hold_s);
	if (v->jump_s > 0.0f)
		s = JL_VIBE_WARN_JUMP;
	else if (level)
		s = JL_VIBE_WARN_LEVEL;
	else if (change)
		s = JL_VIBE_WARN_CHANGE;
	level = c->trip_mms > 0.0f && (v->shaft_mms > c->trip_mms || v->clipped);
	if (longer(&v->over_s[2], level || (c->trip_ratio > 0.0f && v->ratio > c->trip_ratio), dt, c->hold_s))
		s = level ? JL_VIBE_TRIP_LEVEL : JL_VIBE_TRIP_CHANGE;
	v->state = s;
}

static void end_window(jl_vibe *v)
{
	const jl_vibe_config *c = &v->cfg;
	float n = (float)v->window, rpm = v->rpm_sum / n, order_g2 = 0.0f, mms[3], total = 0.0f;
	bool steady = v->rpm_high - v->rpm_low < 0.01f * c->rpm_top, turning = rpm > 0.02f * c->rpm_top;
	int a, k;

	for (a = 0; a < 3; a++) {            /* without gravity and offset; the window has the mean 1/2 */
		float mean = 2.0f * v->sum[a] / n;
		total += jl_max(2.0f * v->sum2[a] / n - mean * mean, 0.0f);
	}
	for (k = 0; k < 3; k++) {
		float power = 0.0f, w = JL_TWO_PI * ORDER[k] * rpm / 60.0f;
		for (a = 0; a < 3; a++) {
			/* Hann window: its mean is 1/2, so a sine of peak A gives A n / 4 */
			float p = 0.5f * 16.0f * (v->re[k][a] * v->re[k][a] + v->im[k][a] * v->im[k][a]) / (n * n);
			power += p;
			if (k == 0)
				v->shaft_axis[a] = turning ? jl_sqrt(p) * G_TO_MMS / w : 0.0f;
		}
		mms[k] = turning ? jl_sqrt(power) * G_TO_MMS / w : 0.0f;
		if (turning)
			order_g2 += power;
	}
	v->total_g = jl_sqrt(total);
	if (steady)                          /* while the speed changes, the parts cannot be told apart */
		v->high_g = jl_sqrt(jl_max(total - order_g2, 0.0f));
	v->shaft_mms = mms[0];
	v->twice_mms = mms[1];
	v->half_mms = mms[2];

	v->clipped = v->clip_now;
	if (turning) {
		judge(v, rpm, steady);
		if (v->learning && !v->clipped && v->rpm_high - v->rpm_low < 0.06f * c->rpm_top) {
			jl_vibe_bin *b = &v->map.bin[bin_of(v, rpm)];
			float g;
			if (b->count < 60000)
				b->count++;
			g = jl_max(1.0f / (float)b->count, 0.05f);
			jl_lp(&b->shaft, v->shaft_mms, g);
			if (steady)
				jl_lp(&b->high, v->high_g, g);
		}
	} else if (!turning) {
		v->state = JL_VIBE_GOOD;
		v->ratio = v->slow_rpm = v->jump_s = 0.0f;
		v->over_s[0] = v->over_s[1] = v->over_s[2] = 0.0f;
	}
}

bool jl_vibe_sample(jl_vibe *v, const float g[3], float rpm)
{
	float w = JL_TWO_PI * rpm / (60.0f * v->cfg.sample_hz), hann, s, c, x[3];
	int k, a;

	jl_sincos(JL_PI * ((float)v->n + 0.5f) / (float)v->window, &s, &c);
	hann = s * s;
	for (a = 0; a < 3; a++) {
		if (jl_abs(g[a]) > 15.9f || !jl_finite(g[a]))
			v->clip_now = true;
		x[a] = jl_finite(g[a]) ? jl_clamp(g[a], -32.0f, 32.0f) : 0.0f;
		v->sum[a] += hann * x[a];
		v->sum2[a] += hann * x[a] * x[a];
	}
	for (k = 0; k < 3; k++) {            /* oscillators that follow the shaft */
		float old = v->osc_c[k];
		jl_sincos(jl_wrap(w * ORDER[k]), &s, &c);
		v->osc_c[k] = old * c - v->osc_s[k] * s;
		v->osc_s[k] = v->osc_s[k] * c + old * s;
		for (a = 0; a < 3; a++) {
			v->re[k][a] += hann * x[a] * v->osc_c[k];
			v->im[k][a] += hann * x[a] * v->osc_s[k];
		}
	}
	v->rpm_sum += rpm;
	v->rpm_low = jl_min(v->rpm_low, rpm);
	v->rpm_high = jl_max(v->rpm_high, rpm);
	if (++v->n < v->window)
		return false;
	end_window(v);
	begin_window(v);
	return true;
}

int jl_vibe_bands(const jl_vibe *v, jl_vibe_band out[JL_VIBE_BANDS])
{
	const jl_vibe_config *c = &v->cfg;
	const jl_vibe_bin *b = v->map.bin;
	float width = c->rpm_top / (float)JL_VIBE_BINS;
	int n = 0, i, k;

	for (i = 1; i < JL_VIBE_BINS - 1; i++) {
		float left, right, shoulder, level, low, high;
		int l, r;

		if (!b[i].count || b[i].shaft < c->band_min_mms)
			continue;
		/* The highest point between two lower ones: go down on both sides. */
		left = right = b[i].shaft;
		for (l = i - 1; l >= 0 && b[l].count && b[l].shaft <= b[i].shaft; l--)
			left = jl_min(left, b[l].shaft);
		if (l >= 0 && b[l].count && left * c->band_ratio > b[i].shaft)
			continue;
		for (r = i + 1; r < JL_VIBE_BINS && b[r].count && b[r].shaft < b[i].shaft; r++)
			right = jl_min(right, b[r].shaft);
		shoulder = jl_max(left, right);
		if (shoulder * c->band_ratio > b[i].shaft)
			continue;
		level = shoulder + 0.4f * (b[i].shaft - shoulder);
		for (l = i; l > 0 && b[l - 1].count && b[l - 1].shaft > level; l--)
			;
		for (r = i; r < JL_VIBE_BINS - 1 && b[r + 1].count && b[r + 1].shaft > level; r++)
			;
		low = (float)l * width - c->band_margin * c->rpm_top;
		high = (float)(r + 1) * width + c->band_margin * c->rpm_top;
		if (n && low <= out[n - 1].high) {       /* they touch: one band */
			out[n - 1].high = jl_max(high, out[n - 1].high);
			out[n - 1].peak = jl_max(out[n - 1].peak, b[i].shaft);
			continue;
		}
		if (n == JL_VIBE_BANDS) {                /* full: keep the strongest */
			int weak = 0;
			for (k = 1; k < n; k++)
				if (out[k].peak < out[weak].peak)
					weak = k;
			if (out[weak].peak >= b[i].shaft)
				continue;
			for (k = weak; k < n - 1; k++)
				out[k] = out[k + 1];
			n--;
		}
		out[n].low = jl_max(low, 0.0f);
		out[n].high = high;
		out[n++].peak = b[i].shaft;
	}
	return n;
}
