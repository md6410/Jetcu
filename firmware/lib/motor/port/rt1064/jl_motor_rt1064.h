/*
 * jl_motor on the NXP i.MX RT1060 / RT1064: up to four motors.
 *
 * What the hardware does by itself, without the CPU:
 *   - three complementary PWM pairs with dead time per motor (FlexPWM 1..4,
 *     submodules 0..2), new duty cycles loaded together at the period boundary
 *   - submodule 3 of the same unit gives the sampling instant; the crossbar takes
 *     it to ADC_ETC, which runs both ADCs at the same time through a list of
 *     channels and stores the results
 *   - a trip input switches the outputs off through a path that needs no clock
 *   - in six-step mode a QTimer3 channel switches the bridge over at the planned
 *     time, through the crossbar and the FORCE input of the PWM unit
 *   - one shunt per motor: submodule 2 gives the instant of the first sample, submodule 3 of the second
 *   - the motors are shifted against each other, so that their ADC sequences and
 *     interrupts do not meet and the supply ripple partly cancels
 *
 * The CPU gets one interrupt per motor and control period with all results ready,
 * calculates, and writes six compare values and one "load" bit.
 *
 * Not part of this file, because it belongs to the board: pin multiplexing, the
 * clock tree (IPG clock of 120 to 150 MHz, for example from jl_rt_clocks()), and the connection of the trip pins
 * (jl_rt1064_xbar()).
 */
#ifndef JL_MOTOR_RT1064_H
#define JL_MOTOR_RT1064_H

#include "../../jl_motor.h"

#define JL_RT_MOTORS 4
#define JL_RT_SEGMENTS 8

typedef enum {
	JL_ADC_NONE = 0, JL_ADC_IU, JL_ADC_IV, JL_ADC_IW, JL_ADC_VBUS, JL_ADC_VU, JL_ADC_VV, JL_ADC_VW,
	JL_ADC_AUX,         /* a free slow signal, see jl_rt1064_aux() */
	/* For an output that only does six-step, in place of the three currents: the mean of the
	 * three amplifier outputs (three equal resistors to one input). In six-step only one shunt
	 * carries current at the time of the sample, so this is a third of the motor current.
	 * amps_per_count stays that of one amplifier. */
	JL_ADC_ISUM,
	/* One shunt in the ground line of the bridge. Goes into the first slot of adc1 or adc2. That converter
	 * measures everything of this motor, the other one only what it cannot reach, and only while the
	 * motor is not driven with FOC. See jl_rt1064_motor.first_trigger */
	JL_ADC_IDC,
	/* The star point of three equal dividers. Takes the place of one phase voltage */
	JL_ADC_STAR
} jl_adc_role;

typedef struct { uint8_t channel; uint8_t role; } jl_adc_slot;

typedef struct {
	uint8_t pwm;                 /* FlexPWM unit 1..4 */
	uint8_t trigger;             /* ADC_ETC trigger 0..3, one per motor */
	uint32_t pwm_hz;
	uint8_t divider;             /* control in every n-th PWM period, 1..16 */
	uint16_t dead_ns;            /* added to the dead time of the gate driver */
	uint16_t driver_dead_ns;     /* dead time that the gate driver makes itself */
	uint16_t sense_settle_ns;    /* low side on-time that a valid sample needs */
	uint16_t sample_lead_ns;     /* start sampling this long before the middle */
	uint8_t faults;              /* bit n: FAULTn switches this motor off */
	uint8_t faults_high;         /* bit n: FAULTn is active high (default: low) */
	uint8_t commutation_timer;   /* QTimer3 channel for six-step, 0xFF none */
	uint8_t segments;            /* used slots per ADC, 1..4 */
	jl_adc_slot adc1[JL_RT_SEGMENTS], adc2[JL_RT_SEGMENTS];   /* converted in pairs */
	/* current into the motor = (count - zero_count) * amps_per_count; may be negative */
	float amps_per_count, zero_count;
	float volts_per_count_bus, volts_per_count_phase;
	const float *shared_vbus;    /* used if no slot has JL_ADC_VBUS */
	/* One shunt, else 0. ADC_ETC trigger for the first of the two samples: 0..3 for ADC1, 4..7 for ADC2, one that
	 * no motor has. Then sample_lead_ns is the time from the trigger to the end of sampling, and
	 * sense_settle_ns the time that driver, amplifier and sampling need. Two such motors, one per converter,
	 * never disturb each other. */
	uint8_t first_trigger;
	/* A divider that is also connected to the star point pulls its input a little towards that:
	 * phase voltage = volts_per_count_phase * (count - star_share * count of the star point) */
	float star_share;
	const uint8_t *aux_list;     /* channels that take turns in the slot JL_ADC_AUX, or 0 */
	uint8_t aux_count;           /* up to 8 */
	bool no_trip;                /* the board has no trip inputs: only the program stops too much current */
} jl_rt1064_motor;

/* The timing part of a jl_motor_config check: fill the board description. */
jl_motor_board jl_rt1064_board(const jl_rt1064_motor *hw);

/* Text that says what is wrong with the table, or 0. */
const char *jl_rt1064_check(const jl_rt1064_motor *hw, int count, uint32_t ipg_hz);

/* Sets up all units and starts the PWM counters with every output low. Then the
 * control runs from the interrupt. Returns false if the table is wrong. Can be called
 * again with another table while no motor runs. */
bool jl_rt1064_start(const jl_rt1064_motor *hw, jl_motor *const *motors, int count, uint32_t ipg_hz,
	uint8_t irq_priority);

/* Call from ADC_ETC_IRQ0_IRQHandler. */
void jl_rt1064_irq(void);

/* Connects two sides of XBAR1, for the trip pins and others. */
void jl_rt1064_xbar(unsigned in, unsigned out);

/* Connects a trip pin, by its number at XBAR1, to an input FAULT0..3 of a PWM unit. FAULT2 and
 * FAULT3 are shared by all four units. Needed once for every fault input that is used: without it
 * the input reads as a trip and nothing ever moves. */
void jl_rt1064_trip_pin(unsigned xbar_in, unsigned pwm, unsigned fault);

/* Something else that has to run in step with the motors, such as jl_buck_rt1064.h. */
typedef struct {
	uint8_t pwm;                          /* its PWM unit */
	uint32_t done;                        /* its bit in DONE0_1_IRQ */
	void (*setup)(uint32_t ipg_hz);       /* everything but the RUN bits */
	void (*started)(void);                /* the counters run and the first values are loaded */
	void (*step)(void);                   /* in the interrupt */
} jl_rt1064_partner;
void jl_rt1064_with(const jl_rt1064_partner *p);      /* before jl_rt1064_start(). 0: nobody */

/* The same for a slot that several channels share: the last value of entry k of aux_list. */
uint16_t jl_rt1064_aux_of(int motor, int k);

/* PWM counts by which motor n is ahead of motor 0. */
int32_t jl_rt1064_shift(const jl_rt1064_motor *hw, int count, int n, uint32_t ipg_hz);

/* Shorts a motor that works as a generator, with all three low sides and whatever its trip
 * inputs say, or ends that. Meanwhile commands to this motor do nothing. For the control interrupt,
 * or while it cannot come. */
void jl_rt1064_short(int motor, bool on);
/* Largest phase current during the short in the last 50 ms or more, A. -1: not shorted */
float jl_rt1064_short_amps(int motor);

/* Something else that uses the bridge of a motor while that motor is off, such as
 * jl_rectifier_rt1064.h. Called once per control period in the interrupt. It returns true if it has
 * set the outputs. With s = 0 it has to leave at once: every output masked, the unit as it was. */
void jl_rt1064_idle(int motor, bool (*step)(const jl_motor_sample *s));   /* after jl_rt1064_start(). 0: nobody */

/* For the first look at a new board with an oscilloscope: all three legs of a motor that is off switch,
 * half of the time high and half low. No voltage between the wires, so a motor may be connected, but
 * must not turn. Ends by itself with a trip or a command to the motor, then it has to be switched on again. */
void jl_rt1064_gates(int motor, bool on);
bool jl_rt1064_gates_on(int motor);

/* Last value of the JL_ADC_AUX slot of a motor, in counts. */
uint16_t jl_rt1064_aux(int motor);

/* One shunt: how often the calculation was not ready before the period was over. Should stay at 0 */
uint32_t jl_rt1064_late(int motor);

/* Number of control steps so far. If it stands still, the control is dead. */
uint32_t jl_rt1064_count(int motor);

/* All outputs of all four PWM units off at once, for a crash. Needs nothing that could be
 * broken by then. Only a new start brings them back. */
void jl_rt1064_all_off(void);

/* A trip input is active at this moment (bit n: FAULTn). */
uint8_t jl_rt1064_faults(int motor);

#endif
