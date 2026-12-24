/*
 * What the station lets through between the browsers and the ECU. No ESP32 code in here,
 * so the rules are tested on a computer (tests/host/test_bridge.c).
 */
#ifndef BRIDGE_H
#define BRIDGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "comm/jl_link.h"

#define BRIDGE_CLIENTS 4

typedef struct {
	bool locked;                             /* the factory password is still in use: look and STOP only */
	int holder;                              /* number of the page that has control, -1: none */
	bool open[BRIDGE_CLIENTS];
	jl_link rx[BRIDGE_CLIENTS];
	void (*to_ecu)(void *ctx, const uint8_t *data, uint32_t len);
	void *ctx;
	uint32_t can_kbit;                       /* 0: unknown or off, then the station stays off the bus */
	bool running;                            /* the engine is not off, so the station must not restart */
} bridge;

void bridge_init(bridge *b, bool locked, void (*to_ecu)(void *, const uint8_t *, uint32_t), void *ctx);
void bridge_open(bridge *b, int client);
void bridge_close(bridge *b, int client);
void bridge_data(bridge *b, int client, const uint8_t *data, uint32_t len);
bool bridge_take(bridge *b, int client);         /* the page asks for control */

/* A message of the ECU. Remembers the speed of its CAN bus and whether the engine runs. */
void bridge_from_ecu(bridge *b, const jl_link *l);

/* A foreign web page must not talk to the station through the user's browser. */
bool bridge_origin_ok(const char *host, const char *origin);
const char *bridge_wifi_error(const char *ssid, const char *pass, const char *factory_pass);   /* 0: good */

#endif
