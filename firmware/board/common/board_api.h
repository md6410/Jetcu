/*
 * What main.c needs from a board. The logic of the engine is in firmware/app.
 * board.h of the board includes this and says:
 *   BOARD_NAME            "V7"; an update for another board is refused
 *   BOARD_STATION_UART    LPUART of the ESP32-S3
 *   BOARD_SERIAL_UART     LPUART for the protocols, 0: the board has none
 *   BOARD_EEPROM_PAGE     bytes per page of the EEPROM, at most
 */
#ifndef BOARD_API_H
#define BOARD_API_H

#include "ecu_app.h"

extern const ecu_standard board_standards[];           /* for ecu_io */

/* ----------------------------------------------------------------- supply */
/* Every 10 ms: switches the supplies on in the right order. True: the motors may run */
bool supply_step(const ecu_measure *m, float dt);
const char *supply_error(void);              /* 0: nothing wrong so far */
/* More texts for the station, 0 where nothing is wrong. Always the same number */
#define BOARD_TEXTS 5
void board_texts(const char *text[BOARD_TEXTS], bool power_good);

/* ----------------------------------------------------------------- motors */
enum { STARTER = 0, PUMP, SEPARATOR };

bool motors_board(void *ctx, int motor, const ecu_settings *s, jl_motor_board *b);     /* for ecu_io */
const char *motors_check(void *ctx, const ecu_settings *s);                            /* the whole board */
const char *motors_test(void *ctx, int test);          /* what this board cannot do. Also for ecu_io */
void motors_settings(const ecu_settings *s);
/* Every 10 ms: brings new settings into use, commands and supervises the motors */
void motors_step(const ecu_drive *d, const ecu_measure *m, bool power_on, float dt);
void motors_measure(ecu_measure *m);         /* speeds, currents, voltages of both buses, engine speed */
float motors_v28(bool *valid);
const char *motors_text(int motor);          /* why this motor is off although it should not be, or 0 */
const char *motors_error(void);              /* why the engine must not be started, or 0 */
void motors_tick(void);                      /* every millisecond, in the interrupt */

/* ---------------------------------------------------------------- sensors */
void sensors_start(void);
void sensors_step(ecu_measure *m, const ecu_settings *s, float dt);   /* every 10 ms */
int sensors_acceleration(float (*g)[3], int room);   /* new samples at 8 kHz */
const char *sensors_error(void);             /* the first chip that does not answer, or 0 */

/* ----------------------------------------------------------------- update */
ecu_update *update_start(void);              /* for ecu_io */
void update_step(ecu_app *a, uint32_t now, bool clocks_good);
/* true: the settings are safe and nobody watches the main loop any more. A text if that is not possible */
const char *board_pause(bool on);

#endif
