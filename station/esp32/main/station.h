/* What the parts of the station program share. */
#ifndef STATION_H
#define STATION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "bridge.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

/* Board V7, see hardware/v7: module pins 37, 36, 4, 5, 6, 27, 25 */
#define PIN_TX 43
#define PIN_RX 44
#define PIN_CAN_TX 4
#define PIN_CAN_RX 5
#define PIN_CAN_STANDBY 6
#define PIN_BOOT 0
#define PIN_LED 48

#define FACTORY_PASS "jetcu-setup"

/* The rules, and the CAN driver: used by the web server and by the task of the ECU lines */
extern bridge br;
extern SemaphoreHandle_t lock;

/* store.c: what survives switching off */
typedef struct {
	char ssid[33], pass[64];
	uint8_t channel;                         /* 1 to 11 */
	uint8_t radio_off_min;                   /* Wi-Fi off after this time without a page, 0: never */
	uint16_t can_kbit;                       /* speed of the ECU's bus, as last told by it */
} station_settings;
extern station_settings cfg;
void store_start(void);
bool store_wifi(const station_settings *s);
void store_can(uint16_t kbit);
void store_forget(void);                     /* back to the factory password */

/* network.c */
void network_start(void);
void network_off(void);

/* lines.c: serial line and CAN to the ECU */
typedef enum { LINE_NONE = 0, LINE_SERIAL, LINE_CAN } line_kind;
void lines_start(void);                      /* pins and drivers */
void lines_run(void);                        /* starts the task, after the web server */
void lines_stop(void);                       /* leaves both, before a restart */
void lines_send(void *ctx, const uint8_t *d, uint32_t n);
line_kind lines_state(void);
uint32_t lines_damaged(void);

/* web.c */
void web_start(void);
void web_message(const uint8_t *frame, uint32_t n);   /* a message of the ECU, only from the task of the lines */
void web_flush(void);                        /* sends what has come together */
int web_pages(bool *control);
uint32_t web_alive(void);                    /* seconds since the web server last answered */

/* update.c */
struct httpd_req;
int update_receive(struct httpd_req *r, const char **error);   /* the new program, in a task of its own */
bool update_busy(void);
void update_good(void);                      /* the running program works, do not go back to the old one */

/* main.c */
void restart_soon(void);
bool restart_allowed(void);                  /* not while the engine runs */

#endif
