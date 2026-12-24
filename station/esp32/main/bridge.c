#include "bridge.h"
#include <string.h>

enum { M_STATE = 13, Q_HELLO = 0x81, Q_PARAMS = 0x82, Q_SIGNALS = 0x84, Q_RATE = 0x85, Q_CONTROL = 0x86, Q_GET = 0x89, COMMAND_STOP = 1,
	STATE_RUNNING = 64 };

void bridge_init(bridge *b, bool locked, void (*to_ecu)(void *, const uint8_t *, uint32_t), void *ctx)
{
	memset(b, 0, sizeof *b);
	b->locked = locked;
	b->holder = -1;
	b->to_ecu = to_ecu;
	b->ctx = ctx;
}

void bridge_open(bridge *b, int client)
{
	if (client < 0 || client >= BRIDGE_CLIENTS)
		return;
	memset(&b->rx[client], 0, sizeof b->rx[client]);
	b->open[client] = true;
	if (b->holder < 0 && !b->locked)
		b->holder = client;
}

/* Nobody takes over by itself: without control messages the ECU goes to idle. */
void bridge_close(bridge *b, int client)
{
	if (client < 0 || client >= BRIDGE_CLIENTS)
		return;
	b->open[client] = false;
	if (b->holder == client)
		b->holder = -1;
}

bool bridge_take(bridge *b, int client)
{
	if (client < 0 || client >= BRIDGE_CLIENTS || !b->open[client] || b->locked)
		return false;
	b->holder = client;
	return true;
}

static void frame(bridge *b, int client)
{
	const jl_link *l = &b->rx[client];
	uint8_t type = jl_link_type(l);
	uint32_t n = jl_link_len(l);
	bool master = client == b->holder && !b->locked;

	if (type == Q_HELLO || type == Q_PARAMS || type == Q_SIGNALS || type == Q_RATE || type == Q_GET || master) {
		b->to_ecu(b->ctx, l->frame, n + JL_LINK_EXTRA);
	} else if (type == Q_CONTROL && n >= 1 && jl_link_data(l)[0] == COMMAND_STOP) {
		/* STOP is let through from everybody, but with the throttle at zero */
		static const uint8_t stop[5] = { COMMAND_STOP, 0, 0, 0, 0 };
		uint8_t out[sizeof stop + JL_LINK_EXTRA];
		b->to_ecu(b->ctx, out, jl_link_build(out, Q_CONTROL, jl_link_seq(l), stop, sizeof stop));
	}
}

void bridge_data(bridge *b, int client, const uint8_t *data, uint32_t len)
{
	if (client < 0 || client >= BRIDGE_CLIENTS || !b->open[client])
		return;
	while (len--)
		if (jl_link_byte(&b->rx[client], *data++))
			frame(b, client);
}

void bridge_from_ecu(bridge *b, const jl_link *l)
{
	const uint8_t *d = jl_link_data(l);
	uint32_t n = jl_link_len(l), i = 1;

	if (jl_link_type(l) != M_STATE)
		return;
	while (i < n && d[i])                    /* flags, text, speed */
		i++;
	if (i + 3 != n)
		return;
	b->running = (d[0] & STATE_RUNNING) != 0;
	b->can_kbit = (uint32_t)d[i + 1] | (uint32_t)d[i + 2] << 8;
}

bool bridge_origin_ok(const char *host, const char *origin)
{
	static const char *const names[] = { "192.168.4.1", "192.168.4.1:80" };
	size_t i;

	if (!host || !origin || strncmp(origin, "http://", 7) != 0)
		return false;
	for (i = 0; i < sizeof names / sizeof names[0]; i++)
		if (strcmp(host, names[i]) == 0)
			return strcmp(origin + 7, "192.168.4.1") == 0 || strcmp(origin + 7, "192.168.4.1:80") == 0;
	return false;
}

const char *bridge_wifi_error(const char *ssid, const char *pass, const char *factory_pass)
{
	size_t i, n = strlen(ssid), k = strlen(pass);

	if (n < 1 || n > 32)
		return "the network name needs 1 to 32 characters";
	if (k < 10 || k > 63)
		return "the password needs 10 to 63 characters";
	for (i = 0; i < k; i++)
		if (pass[i] < 32 || pass[i] > 126)
			return "only plain letters, digits and signs in the password";
	if (strcmp(pass, factory_pass) == 0)
		return "this is the factory password";
	return 0;
}
