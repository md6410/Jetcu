/* The parts of the program for board V7. The logic is in firmware/app. */
#ifndef BOARD_H
#define BOARD_H

#include "ecu_app.h"
#include "power.h"
#include "motor/port/rt1064/jl_motor_rt1064.h"
#include "power/port/rt1064/jl_rectifier_rt1064.h"

/* ----------------------------------------------------------------- motors */
enum { STARTER = 0, PUMP, SEPARATOR };

bool motors_board(void *ctx, int motor, const ecu_settings *s, jl_motor_board *b);     /* for ecu_io */
const char *motors_check(void *ctx, const ecu_settings *s);                            /* also the converter */
void motors_settings(const ecu_settings *s);
/* Every 10 ms: brings new settings into use, commands and supervises the motors */
void motors_step(const ecu_drive *d, const ecu_measure *m, bool power_on, float dt);
void motors_measure(ecu_measure *m);         /* speeds, currents, voltages of both buses, engine speed */
float motors_v28(bool *valid);
const char *motors_text(int motor);          /* why this motor is off although it should not be, or 0 */
const char *motors_error(void);              /* 0: the drives work and the engine speed can be measured */
void motors_tick(void);                      /* every millisecond, in the interrupt */

/* -------------------------------------------------------------- converter
 * Used by motors.c. It feeds the starter from the battery, and the battery from the generator. */
const char *converter_check(const ecu_settings *s, const jl_rt1064_motor *motors);     /* motors = 0: only the values */
void converter_init(const ecu_settings *s);  /* before jl_rt1064_start() */
void converter_step(const ecu_settings *s, bool starter, bool generator, const ecu_measure *m, float dt);
bool converter_busy(void);
bool converter_passing(void);                /* the starter may take current */
bool converter_no_starter(void);             /* and it cannot get any */
float converter_amps(void);                  /* to the 28 V side */
uint32_t converter_count(void);
uint8_t converter_trips(void);               /* bits as FAULT0 to 3: current, reverse current, 12 V, voltages */
const char *converter_error(void);           /* why it is off, or 0 */
const char *converter_lock(void);            /* why the engine must not be started, or 0 */

/* ----------------------------------------------------------------- update */
ecu_update *update_start(void);              /* for ecu_io */
void update_step(ecu_app *a, uint32_t now, bool clocks_good);
/* true: the settings are safe and nobody watches the main loop any more. A text if that is not possible */
const char *board_pause(bool on);

/* ---------------------------------------------------------------- sensors */
void sensors_start(void);
void sensors_step(ecu_measure *m, const ecu_settings *s, float dt);   /* every 10 ms */
float sensors_12v(bool *valid);
int sensors_acceleration(float (*g)[3], int room);   /* new samples at 8 kHz */
const char *sensors_error(void);             /* the first chip that does not answer, or 0 */

#endif
