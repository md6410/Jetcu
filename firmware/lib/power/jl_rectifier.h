/*
 * jl_rectifier: switches the MOSFETs of a three-phase bridge on while their body diodes conduct.
 *
 * A generator with permanent magnets feeds a DC bus through the diodes of the bridge that starts it.
 * That works without any control, but a diode loses some 0.7 V. A MOSFET that is switched on in the
 * same moment loses a fraction of it. Nothing else changes: each MOSFET switches once per electrical
 * turn, and the diodes go on if this control stops.
 *
 * The danger is a MOSFET that stays on after its current has ended: the bus then feeds the generator.
 * So this module learns the shape of the current over one turn, from the three low side shunts,
 * and opens each MOSFET before the end. The samples of many turns fall
 * on different angles and together give a fine picture, although there are only some ten per turn.
 * No data of the generator are needed. The high sides cannot be measured, they work like the low
 * sides half a turn later.
 *
 * Plain C99 without hardware access. The port calls jl_rectifier_step() once per control period.
 */
#ifndef JL_RECTIFIER_H
#define JL_RECTIFIER_H

#include "../base/jl_math.h"

#define JL_RECT_BINS 48

typedef struct {
	float dt;               /* control period = PWM period, s */
	float lead;             /* from the sample to the start of the period in which its result works, s */
	float margin;           /* a MOSFET opens this much earlier than calculated: delays of driver and timer, s */
	float min_pulse;        /* shorter ones are left out, s */
	float i_on, i_off;      /* top of a phase current: works above i_on, rests below i_off, A */
	float i_back;           /* so much current in the wrong direction stops everything, A */
} jl_rectifier_config;

/* Parts of the coming period in which a MOSFET is on. on >= off: not at all. 0 and 1 are the ends of
 * the period, so on = 0 goes on without a gap after off = 1. */
typedef struct {
	bool active;
	float low_on[3], low_off[3], high_on[3], high_off[3];
} jl_rectifier_output;

typedef enum { JL_RECT_OFF = 0, JL_RECT_LEARN, JL_RECT_WORK, JL_RECT_PAUSE } jl_rectifier_state;

typedef struct {
	jl_rectifier_config cfg;

	/* Results: read these */
	jl_rectifier_state state;
	float amps;             /* to the DC bus, mean value. Also while the diodes do the work */
	float i_top;            /* top of the phase currents */
	uint32_t stops;         /* because of current in the wrong direction or a trip */

	bool want;
	float turn, rate, off;       /* angle in turns, turns per step. Always forward */
	float shape[JL_RECT_BINS], zero[3];
	uint32_t seen[JL_RECT_BINS], n, since;
	int top_at;
	float wait, level, error, power, steep, from, length;      /* of the low side pulse, in turns */
} jl_rectifier;

void jl_rectifier_init(jl_rectifier *r, const jl_rectifier_config *c);
void jl_rectifier_enable(jl_rectifier *r, bool on);
/* The hardware has switched off, or the bridge was used for something else */
void jl_rectifier_stop(jl_rectifier *r);
/* i: currents of the low side shunts, positive from ground into the generator.
 * angle: of the vector of the three phase voltages, rad. hz: its frequency, both negative for the other
 * direction (phase order U W V). A few percent are good enough.
 * With active = false the port has to switch off at once, not at the next period. */
void jl_rectifier_step(jl_rectifier *r, const float i[3], float angle, float hz, jl_rectifier_output *o);

#endif
