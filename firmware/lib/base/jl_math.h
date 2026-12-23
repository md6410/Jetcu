/*
 * Small math helpers for control code. Plain C99, single precision, no libm.
 * On a Cortex-M7 every function here is a few FPU instructions.
 */
#ifndef JL_MATH_H
#define JL_MATH_H

#include <stdbool.h>
#include <stdint.h>

#define JL_PI 3.14159265f
#define JL_TWO_PI 6.28318531f
#define JL_SQRT3 1.73205081f
#define JL_1_SQRT3 0.57735027f

/* Put time-critical functions into fast memory: -DJL_FAST='__attribute__((section("...")))' */
#ifndef JL_FAST
#define JL_FAST
#endif

static inline float jl_clamp(float v, float low, float high)
{
	return v < low ? low : (v > high ? high : v);
}

static inline float jl_abs(float v) { return v < 0.0f ? -v : v; }
static inline float jl_min(float a, float b) { return a < b ? a : b; }
static inline float jl_max(float a, float b) { return a > b ? a : b; }

/* False for NaN and infinity. */
static inline bool jl_finite(float v) { return v - v == 0.0f; }

static inline float jl_sqrt(float v)
{
	if (!(v > 0.0f))
		return 0.0f;
#if defined(__ARM_FP) && defined(__GNUC__)
	{
		float r;
		__asm__("vsqrt.f32 %0, %1" : "=t"(r) : "t"(v));
		return r;
	}
#elif defined(__GNUC__)
	return __builtin_sqrtf(v);
#else
	{
		float r = v > 1.0f ? v : 1.0f;
		int i;
		for (i = 0; i < 40; i++)
			r = 0.5f * (r + v / r);
		return r;
	}
#endif
}

/* Angle into -pi..pi. The input may be off by any number of turns. */
static inline float jl_wrap(float a)
{
	if (a > JL_PI || a < -JL_PI) {
		float turns = a * (1.0f / JL_TWO_PI);
		if (!(turns < 1.0e6f && turns > -1.0e6f))
			return 0.0f;
		a -= JL_TWO_PI * (float)(int32_t)(turns + (turns > 0.0f ? 0.5f : -0.5f));
	}
	return a;
}

/* Sine and cosine for any angle, error below 1e-5. */
static inline void jl_sincos(float a, float *s, float *c)
{
	float x, x2, cs = 1.0f;

	a = jl_wrap(a);
	if (a > 0.5f * JL_PI) {
		a = JL_PI - a;
		cs = -1.0f;
	} else if (a < -0.5f * JL_PI) {
		a = -JL_PI - a;
		cs = -1.0f;
	}
	x = a;
	x2 = x * x;
	*s = x * (1.0f + x2 * (-1.66666657e-1f + x2 * (8.33302525e-3f + x2 * (-1.98074182e-4f + x2 * 2.60190306e-6f))));
	*c = cs * (1.0f + x2 * (-4.99999993e-1f + x2 * (4.16666418e-2f + x2 * (-1.38884160e-3f + x2 *
		(2.47604929e-5f - x2 * 2.60516e-7f)))));
}

/* Angle of a vector, error below 2e-4 rad. 0 for the zero vector. */
static inline float jl_atan2(float y, float x)
{
	float ax = jl_abs(x), ay = jl_abs(y), big = jl_max(ax, ay), q, q2, r;

	if (!(big > 0.0f))
		return 0.0f;
	q = jl_min(ax, ay) / big;
	q2 = q * q;
	r = q * (0.99997726f + q2 * (-0.33262347f + q2 * (0.19354346f + q2 * (-0.11643287f + q2 *
		(0.05265332f - q2 * 0.01172120f)))));
	if (ay > ax)
		r = 0.5f * JL_PI - r;
	if (x < 0.0f)
		r = JL_PI - r;
	return y < 0.0f ? -r : r;
}

/* First-order low-pass, k = dt / (tau + dt). */
static inline void jl_lp(float *state, float in, float k) { *state += k * (in - *state); }
static inline float jl_lp_k(float dt, float tau) { return dt / (tau + dt); }

/* Moves toward the target by at most step. */
static inline float jl_ramp(float now, float target, float step)
{
	return now < target ? jl_min(now + step, target) : jl_max(now - step, target);
}

/* Linear table with rising x, held flat outside of the table. */
static inline float jl_table(const float *x, const float *y, int n, float at)
{
	int i;
	if (!(at > x[0]))
		return y[0];
	for (i = 1; i < n; i++)
		if (at < x[i])
			return y[i - 1] + (y[i] - y[i - 1]) * (at - x[i - 1]) / (x[i] - x[i - 1]);
	return y[n - 1];
}

/* e^x and ln(x), used at low rate only. Relative error below 1e-5. */
static inline float jl_exp(float x)
{
	int32_t n;
	float r, p;
	union { float f; uint32_t u; } two;

	x = jl_clamp(x, -80.0f, 80.0f);
	n = (int32_t)(x * 1.44269504f + (x < 0.0f ? -0.5f : 0.5f));
	r = x - (float)n * 0.693147181f;
	p = 1.0f + r * (1.0f + r * (0.5f + r * (0.166666667f + r * (0.0416666667f + r * 0.00833333333f))));
	two.u = (uint32_t)(n + 127) << 23;
	return p * two.f;
}

static inline float jl_ln(float x)
{
	union { float f; uint32_t u; } v;
	int32_t e;
	float m, y, y2;

	if (!(x > 1.0e-37f))
		return -85.0f;
	v.f = x;
	e = (int32_t)(v.u >> 23) - 127;
	v.u = (v.u & 0x7FFFFFu) | 0x3F800000u;
	m = v.f;
	if (m > 1.41421356f) {
		m *= 0.5f;
		e++;
	}
	y = (m - 1.0f) / (m + 1.0f);
	y2 = y * y;
	return 0.693147181f * (float)e + 2.0f * y * (1.0f + y2 * (0.333333333f + y2 * (0.2f + y2 * 0.142857143f)));
}

static inline float jl_pow(float x, float y) { return jl_exp(y * jl_ln(x)); }

#endif
