/* The parts of the program that only board V7 has. The rest is in board/common and firmware/app. */
#ifndef BOARD_H
#define BOARD_H

#define BOARD_NAME "V7"
#define BOARD_STATION_UART 3
#define BOARD_SERIAL_UART 1
#define BOARD_EEPROM_PAGE 64u                /* 24C256 */

#include "board_api.h"
#include "power.h"
#include "motor/port/rt1064/jl_motor_rt1064.h"
#include "power/port/rt1064/jl_rectifier_rt1064.h"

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

float sensors_12v(bool *valid);

#endif
