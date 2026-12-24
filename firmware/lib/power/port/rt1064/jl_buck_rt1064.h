/*
 * jl_buck on the NXP i.MX RT1060 / RT1064: a converter with two phases next to the motors of
 * jl_motor_rt1064.h.
 *
 * What the hardware does by itself, without the CPU:
 *   - submodules 0 and 1 of one FlexPWM unit switch the two phases, shifted by half a period.
 *     Both MOSFETs of a phase have their own switching times, so the low side can open early
 *   - submodules 2 and 3 start the ADCs in the middle of the pulses: phase 1 and the input
 *     voltage on ADC1, phase 2 and the output voltage on ADC2
 *   - trip inputs, see the table. Too much current ends the pulse, the next period starts again
 *
 * The converter runs in step with the motors, so that no current is sampled while another one
 * keeps the ADCs busy: jl_buck_rt1064_check() finds out whether the chosen frequencies allow it.
 *
 *   jl_buck_rt1064_use(&table, &buck);        before jl_rt1064_start(), which starts both
 */
#ifndef JL_BUCK_RT1064_H
#define JL_BUCK_RT1064_H

#include "../../jl_buck.h"
#include "../../../motor/port/rt1064/jl_motor_rt1064.h"

typedef struct {
	uint8_t pwm;                 /* FlexPWM unit 1..4, not used by a motor */
	uint8_t trigger;             /* ADC_ETC trigger 0..3, not used by a motor */
	uint32_t pwm_hz;
	uint8_t divider;             /* control in every n-th PWM period */
	uint16_t sample_at_ns;       /* phase 1 is sampled this long after the starter of the motors' pattern */
	uint16_t sample_lead_ns;     /* start sampling this long before the middle of the pulse */
	uint16_t dead_ns;            /* pause between the two inputs of the driver */
	uint16_t driver_dead_ns;     /* pause that the driver makes itself. The longer one counts */
	uint8_t adc1_i, adc1_v_in, adc2_i, adc2_v_out;       /* channels */
	uint8_t fault_current, fault_reverse, fault_gate, fault_voltage;     /* numbers of the FAULT inputs, all active low */
	float amps_per_count, zero_count, volts_per_count_in, volts_per_count_out;
	void (*short_input)(bool on);        /* short the generator, called in the interrupt when it changes */
} jl_buck_rt1064;

/* The timing part of a jl_buck_board. l, c_out, i_peak and the refresh times are left to the caller. */
void jl_buck_rt1064_board(const jl_buck_rt1064 *hw, jl_buck_board *b);

/* Text that says what is wrong with the table together with these motors, or 0. */
const char *jl_buck_rt1064_check(const jl_buck_rt1064 *hw, const jl_rt1064_motor *motors, int count, uint32_t ipg_hz);

/* The next jl_rt1064_start() also starts this converter. hw = 0: none */
void jl_buck_rt1064_use(const jl_buck_rt1064 *hw, jl_buck *b);

uint32_t jl_buck_rt1064_count(void);     /* control steps so far */

/* A trip input is active at this moment (bit n: FAULTn). After jl_rt1064_start(). */
uint8_t jl_buck_rt1064_faults(void);

#endif
