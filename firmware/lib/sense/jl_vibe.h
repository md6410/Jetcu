/*
 * Vibration of a machine with one main shaft, from a three-axis accelerometer.
 *
 * - amplitude at shaft speed (imbalance), twice and half of it, and all the rest
 * - a map over speed, from which resonances are found: speeds to stay away from
 * - comparison with the map of the healthy machine, and sudden jumps
 *
 * The board with the sensor must be fixed rigidly to the machine. On rubber or
 * foam this measures the rubber.
 */
#ifndef JL_VIBE_H
#define JL_VIBE_H

#include "../base/jl_math.h"

#define JL_VIBE_BINS 64
#define JL_VIBE_BANDS 4

/* All floats, so that a parameter table can point to them. */
typedef struct {
	float sample_hz;
	float rpm_top;               /* upper end of the map */
	float warn_mms, trip_mms;    /* limits for the vibration at shaft speed, mm/s RMS; 0: off */
	float warn_ratio, trip_ratio;/* compared with the healthy machine; 0: off */
	float jump_ratio;            /* sudden rise at constant speed; 0: off */
	float floor_mms, floor_g;    /* less than this is not judged */
	float hold_s;                /* a limit must be exceeded for this long */
	float band_ratio;            /* peak against the shoulders beside it, for a resonance */
	float band_min_mms;
	float band_margin;           /* wider on both sides, part of rpm_top */
} jl_vibe_config;

typedef enum { JL_VIBE_GOOD = 0, JL_VIBE_WARN_LEVEL, JL_VIBE_WARN_CHANGE, JL_VIBE_WARN_JUMP, JL_VIBE_TRIP_LEVEL,
	JL_VIBE_TRIP_CHANGE } jl_vibe_state;

typedef struct { float shaft, high; uint16_t count; } jl_vibe_bin;   /* mm/s, g */
typedef struct { jl_vibe_bin bin[JL_VIBE_BINS]; } jl_vibe_map;
typedef struct { float low, high, peak; } jl_vibe_band;              /* RPM, RPM, mm/s */

typedef struct {
	jl_vibe_config cfg;
	/* results, new after every window */
	float total_g, high_g, shaft_mms, twice_mms, half_mms;
	float shaft_axis[3];         /* mm/s of each axis */
	float ratio;                 /* against the healthy machine, 1 = the same, 0 = no baseline here */
	jl_vibe_state state;
	bool clipped;                /* more than the sensor can measure: judged like a trip level */
	jl_vibe_map map, base;
	bool has_base, learning;

	/* inside */
	float re[3][3], im[3][3], sum[3], sum2[3], osc_c[3], osc_s[3], slow_shaft, slow_high, slow_rpm;
	float rpm_low, rpm_high, rpm_sum, over_s[3], jump_s;
	int n, window;
	bool clip_now;
} jl_vibe;

void jl_vibe_init(jl_vibe *v, const jl_vibe_config *c);

/* One sample in g with the shaft speed of this moment. True: new results. */
bool jl_vibe_sample(jl_vibe *v, const float g[3], float rpm);

void jl_vibe_clear_map(jl_vibe *v);
void jl_vibe_take_baseline(jl_vibe *v);          /* the present map is the healthy machine */
float jl_vibe_coverage(const jl_vibe *v, const jl_vibe_map *m, float from, float to);   /* 0..1 */

/* Finds resonances in the map. Returns their number. */
int jl_vibe_bands(const jl_vibe *v, jl_vibe_band out[JL_VIBE_BANDS]);

#endif
