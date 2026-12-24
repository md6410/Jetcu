#include "jl_rectifier.h"

#define N JL_RECT_BINS
#define LEARN 0.2f                   /* part of a difference that goes into the shape at once */
#define FRESH 600u                   /* steps. What was not measured for longer is not trusted */
#define WAIT 0.02f                   /* s, on the diodes before each start */
#define GAP 6                        /* angles that may be missing between two samples */
#define EARLY 0.03f                  /* turns. A MOSFET opens this much before the calculated end */
#define PLL_P 0.10f
#define PLL_I 0.0020f
#define SLOW_P 0.02f
#define SLOW_I 0.0002f

void jl_rectifier_init(jl_rectifier *r, const jl_rectifier_config *c)
{
	static const jl_rectifier empty;

	*r = empty;
	r->cfg = *c;
}

static void restart(jl_rectifier *r, jl_rectifier_state s)
{
	r->state = s;
	r->since = 0;
	r->length = 0.0f;
	r->error = r->power = 0.0f;
}

void jl_rectifier_enable(jl_rectifier *r, bool on)
{
	if (on != r->want) {
		r->wait = WAIT;
		restart(r, on ? JL_RECT_PAUSE : JL_RECT_OFF);
	}
	r->want = on;
	if (!on)
		r->amps = r->i_top = 0.0f;
}

void jl_rectifier_stop(jl_rectifier *r)
{
	if (r->state == JL_RECT_WORK) {
		r->stops++;
		r->wait = jl_min(r->wait * 2.0f, 10.0f);     /* it may be a wrong connection: less and less often */
	}
	if (r->want)
		restart(r, JL_RECT_PAUSE);
}

JL_FAST static float part(float turns)               /* 0..1 */
{
	turns -= (float)(int32_t)turns;
	return turns < 0.0f ? turns + 1.0f : turns;
}

/* The first idea of the shape: half a sine wave */
static void begin(jl_rectifier *r)
{
	float s, c;
	int k;

	for (k = 0; k < N; k++) {
		jl_sincos(JL_TWO_PI * (float)k / (float)N, &s, &c);
		r->shape[k] = jl_max(c, 0.0f) * r->level;
		r->seen[k] = r->n;
	}
	r->steep = 0.25f * JL_TWO_PI * JL_TWO_PI * r->level * r->level;
	restart(r, JL_RECT_LEARN);
}

JL_FAST static bool fresh(const jl_rectifier *r, int k) { return r->n - r->seen[k] <= FRESH; }

/* Steps from the top of the shape to its last measured point above the limit. At some speeds the samples
 * always fall on the same few angles: gaps are bridged if there is current on both sides of them. */
JL_FAST static int side(const jl_rectifier *r, int at, int step, float limit)
{
	int n, k = at, last = 0;

	for (n = 1; n < N / 2 && n - last <= GAP; n++) {
		k += step;
		k = k < 0 ? N - 1 : (k >= N ? 0 : k);
		if (!fresh(r, k))
			continue;
		if (r->shape[k] < limit)
			break;
		last = n;
	}
	return last;
}

/* Angles without samples: a line between their neighbours */
JL_FAST static void fill_gaps(jl_rectifier *r)
{
	int k, j, known = 0;

	for (k = 0; k < N; k++)
		if (fresh(r, k))
			break;
	for (j = 1; j <= N && k < N; j++) {
		int now = k + j >= N ? k + j - N : k + j, from = k + known >= N ? k + known - N : k + known, m;
		if (!fresh(r, now))
			continue;
		if (j - known > 1) {
			float slope = (r->shape[now] - r->shape[from]) / (float)(j - known);
			for (m = 1; m < j - known; m++)
				r->shape[from + m >= N ? from + m - N : from + m] = r->shape[from] + slope * (float)m;
		}
		known = j;
	}
}

JL_FAST static void look_at_shape(jl_rectifier *r)
{
	float top = 0.0f, sum = 0.0f, steep = 0.0f, last = r->shape[N - 1];
	int k;

	for (k = 0; k < N; k++) {
		float v = r->shape[k];
		steep += (v - last) * (v - last);
		sum += v;
		last = v;
		if (v > top && fresh(r, k)) {
			top = v;
			r->top_at = k;
		}
	}
	r->i_top = top;
	r->amps = sum * (3.0f / (float)N);
	r->steep = jl_max(steep * (float)N, 1.0f);
}

/* From the shape to the time in which a low side is on */
JL_FAST static void find_pulse(jl_rectifier *r)
{
	float top = r->i_top, limit, a, b, rest = 0.0f;
	int k, at = r->top_at, left, right;

	r->length = 0.0f;
	limit = jl_max(0.6f * r->cfg.i_off, 0.12f * top);
	if (top < limit * 1.5f)
		return;
	left = side(r, at, -1, limit);
	right = side(r, at, 1, 1.5f * limit);
	/* The end between two measured points: where the line between them crosses the limit */
	k = at + right >= N ? at + right - N : at + right;
	a = r->shape[k];
	k = k + 1 >= N ? 0 : k + 1;
	b = r->shape[k];
	if (fresh(r, k) && a - b > 1e-3f)
		rest = jl_clamp((a - 1.5f * limit) / (a - b), 0.0f, 1.0f);
	k = at - left;
	r->from = (float)(k < 0 ? k + N : k) / (float)N;
	/* The high side of the same leg follows half a turn later */
	r->length = jl_min(((float)(left + right) + rest) / (float)N, 0.47f);
}

JL_FAST static void pulse(const jl_rectifier *r, float at, float *on, float *off)
{
	float inside = part(at - r->from), per = 1.0f / r->rate, length = r->length - EARLY - r->cfg.margin / r->cfg.dt * r->rate;

	*on = *off = 0.0f;
	if (length <= 0.0f)
		return;
	if (inside < length) {
		*off = jl_min((length - inside) * per, 1.0f);
	} else if ((1.0f - inside) * per < 1.0f) {
		*on = (1.0f - inside) * per;
		*off = jl_min(*on + length * per, 1.0f);
	}
	if ((*off - *on) * r->cfg.dt < r->cfg.min_pulse)
		*on = *off = 0.0f;
}

JL_FAST void jl_rectifier_step(jl_rectifier *r, const float in[3], float angle, float hz, jl_rectifier_output *o)
{
	const jl_rectifier_config *c = &r->cfg;
	float back = hz < 0.0f ? -1.0f : 1.0f, rate = jl_abs(hz) * c->dt, i[3], most = 0.0f, all = 0.0f, least = 0.0f, e = 0.0f, miss = 0.0f, size = 0.0f;
	float at[3], off;
	int k;

	o->active = false;
	for (k = 0; k < 3; k++)
		o->low_on[k] = o->low_off[k] = o->high_on[k] = o->high_off[k] = 0.0f;
	if (!r->want)
		return;
	r->n++;
	if (r->since < 0xFFFFFFu)
		r->since++;
	/* At least six samples per turn, and a turn within the time for which the shape is trusted */
	if (!(rate > 0.004f && rate < 0.17f) || !jl_finite(in[0] + in[1] + in[2])) {
		if (r->state != JL_RECT_PAUSE)
			restart(r, JL_RECT_PAUSE);
		return;
	}
	for (k = 0; k < 3; k++) {
		i[k] = in[k] - r->zero[k];
		most = jl_max(most, i[k]);
		least = jl_min(least, i[k]);
		all += jl_max(i[k], 0.0f);
	}
	r->level += 0.05f * (most - r->level);

	/* The low side conducts while the voltage of its phase is low. The voltages move in steps, so this
	 * is only good for the beginning and to notice when something is wrong. */
	r->turn = part(r->turn + r->rate);
	off = part(back * angle * (1.0f / JL_TWO_PI) + 0.5f - r->turn + 0.5f) - 0.5f;
	r->off += 0.01f * (off - r->off);

	if (r->state == JL_RECT_PAUSE) {
		if (r->since == 1u) {
			r->rate = rate;
			r->turn = part(r->turn + off);
			off = r->off = 0.0f;
		}
		r->turn = part(r->turn + 0.04f * off);
		r->rate = jl_clamp(r->rate + 0.0008f * off, 0.8f * rate, 1.2f * rate);
		r->amps = r->level;
		r->i_top = r->level;
		if ((float)r->since * c->dt > r->wait && r->level > 0.7f * c->i_on)
			begin(r);
		return;
	}

	/* Current into the low side although its diode blocks: only a MOSFET that is on too long does that */
	if (r->state == JL_RECT_WORK && least < -c->i_back) {
		jl_rectifier_stop(r);
		return;
	}

	/* The angle of this sample, and how well the shape fits to it */
	for (k = 0; k < 3; k++) {
		float x, w, v, d;
		int a, b;

		at[k] = part(r->turn - back * (float)k * (1.0f / 3.0f));
		x = at[k] * (float)N;
		a = (int)x;
		w = x - (float)a;
		a = a >= N ? 0 : a;
		b = a + 1 >= N ? 0 : a + 1;
		v = r->shape[a] + w * (r->shape[b] - r->shape[a]);
		d = i[k] - v;
		e += d * (r->shape[b] - r->shape[a]) * (float)N;
		miss += d * d;
		size += i[k] * i[k];
		r->shape[a] += LEARN * (1.0f - w) * d;
		r->shape[b] += LEARN * w * d;
		r->seen[w < 0.5f ? a : b] = r->n;
		/* While the high side conducts, the shunt shows the error of its amplifier */
		if (r->length > 0.25f && jl_abs(part(at[k] - r->from - 0.5f * r->length) - 0.5f) < 0.08f)
			r->zero[k] += 0.005f * i[k];
	}
	if (r->state == JL_RECT_LEARN && r->since < 200u) {
		r->turn = part(r->turn + 0.04f * off);
		r->rate += 0.0008f * off;
	} else {
		e = jl_clamp(e / (3.0f * r->steep), -0.02f, 0.02f);
		/* The shape alone could follow a wrong speed if there are nearly n samples per turn */
		r->turn = part(r->turn + PLL_P * e + SLOW_P * (off));
		r->rate += PLL_I * e + SLOW_I * (off);
	}
	r->rate = jl_clamp(r->rate, 0.8f * rate, 1.2f * rate);
	r->error += 0.01f * (miss - r->error);
	r->power += 0.01f * (size - r->power);

	switch (r->n & 7u) {             /* some of the work in each step */
	case 0: fill_gaps(r); break;
	case 1: look_at_shape(r); break;
	case 2: find_pulse(r); break;
	default: break;
	}

	if (r->state == JL_RECT_LEARN) {
		if (r->since > 600u && r->error < 0.03f * r->power && r->i_top > c->i_on)
			restart(r, JL_RECT_WORK);
		else if (r->since > 4000u)
			restart(r, JL_RECT_PAUSE);
		return;
	}
	if (r->error > 0.06f * r->power || r->i_top < c->i_off || jl_abs(r->off) > 0.15f) {
		restart(r, JL_RECT_PAUSE);
		return;
	}
	if (r->since > 60000u)
		r->wait = WAIT;

	/* The low sides together always carry the current of the DC bus. Much less of it than a moment
	 * ago: the end of each pulse comes earlier too. Wait for the new shape */
	if (r->length <= 0.0f || all < 0.5f * r->amps)
		return;

	o->active = true;
	for (k = 0; k < 3; k++) {
		float start = at[k] + r->rate * c->lead / c->dt;
		pulse(r, start, &o->low_on[k], &o->low_off[k]);
		pulse(r, start + 0.5f, &o->high_on[k], &o->high_off[k]);
	}
}
