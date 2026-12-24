/*
 * jl_rectifier on the bridge of one motor of jl_motor_rt1064: while the motor is off and something
 * else turns it, its MOSFETs work as rectifier. One bridge per program.
 *
 * The control runs in the interrupt of that motor and uses its currents and phase voltages. The PWM
 * unit makes the edges, so they do not depend on the load of the CPU. High and low side of a leg are
 * switched independently then and the dead time of the PWM unit does not work: there is at least 1 us
 * in between by calculation, and the gate driver should have its own lock against both.
 *
 * If the control interrupt stops, the last pulses repeat. The program has to notice that, as it has to
 * for a running motor: jl_rt1064_count() stands still while jl_rectifier_rt1064_active().
 */
#ifndef JL_RECTIFIER_RT1064_H
#define JL_RECTIFIER_RT1064_H

#include "../../jl_rectifier.h"
#include "../../../motor/port/rt1064/jl_motor_rt1064.h"

/* The times of a jl_rectifier_config for this motor. The currents are left to the caller. */
void jl_rectifier_rt1064_times(const jl_rt1064_motor *hw, jl_rectifier_config *c);

/* After every jl_rt1064_start(). hw and motor: entry n of its tables. The motor needs phase voltages, all
 * three currents and divider 1, else this returns false and the diodes work alone.
 * jl_rectifier_enable() then switches it on and off, with the interrupt locked. */
bool jl_rectifier_rt1064_use(jl_rectifier *r, const jl_rt1064_motor *hw, const jl_motor *motor, int n, uint32_t ipg_hz);

/* MOSFETs are switched on in time at this moment. */
bool jl_rectifier_rt1064_active(void);

#endif
