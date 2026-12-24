/* The parts of the program for board V7. The logic is in firmware/app. */
#ifndef BOARD_H
#define BOARD_H

#include "ecu_app.h"
#include "power.h"

/* ----------------------------------------------------------------- motors */
enum { STARTER = 0, PUMP, SEPARATOR };

/* The starter gets its power through the converter. That has no program yet: until then
 * the current flows through the body diodes of its MOSFETs, and those get hot. */
#define CONVERTER_WORKS 0
#define STARTER_AMPS_WITHOUT_CONVERTER 10.0f

bool motors_board(void *ctx, int motor, const ecu_settings *s, jl_motor_board *b);     /* for ecu_io */
void motors_settings(const ecu_settings *s);
/* Every 10 ms: brings new settings into use, commands and supervises the motors */
void motors_step(const ecu_drive *d, bool power_on, float dt);
void motors_measure(ecu_measure *m);         /* speeds, currents, voltages of both buses, engine speed */
float motors_v28(bool *valid);
const char *motors_error(void);              /* 0: the drives work and the engine speed can be measured */
void motors_tick(void);                      /* every millisecond, in the interrupt */

/* ---------------------------------------------------------------- sensors */
void sensors_start(void);
void sensors_step(ecu_measure *m, const ecu_settings *s, float dt);   /* every 10 ms */
float sensors_12v(bool *valid);
int sensors_acceleration(float (*g)[3], int room);   /* new samples at 8 kHz */
const char *sensors_error(void);             /* the first chip that does not answer, or 0 */

#endif
