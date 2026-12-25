/* The parts of the program that only board V6.1 has. The rest is in board/common and firmware/app. */
#ifndef BOARD_H
#define BOARD_H

#define BOARD_NAME "V6.1"
#define BOARD_STATION_UART 1                 /* pads 5 and 6 of the programming port */
#define BOARD_SERIAL_UART 0                  /* no other serial port has a track */
#define BOARD_EEPROM_PAGE 32u                /* "AT24C**" in the schematic: this suits every size */

#include "board_api.h"
#include "motor/port/rt1064/jl_motor_rt1064.h"

/* Slow signals, measured in turn by the converter of the separator, in counts */
enum { SLOW_EGT = 0, SLOW_CIT, SLOW_THROTTLE, SLOW_GENERATOR, SLOW_STARTER_U, SLOW_STARTER_W, SLOW_COUNT };
float motors_slow(int which);
bool motors_alive(void);                     /* the measurement runs */
bool motors_late(void);                      /* the control was not ready in time within the last second */

#endif
