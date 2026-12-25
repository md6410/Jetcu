#include "ecu_app.h"

/* Messages between the ECU and the web station: docs/STATION_LINK.md */
enum { M_HELLO = 1, M_PARAM = 2, M_VALUE = 3, M_SIGNAL = 4, M_TELEMETRY = 5, M_TEXT = 6, M_MAP = 7, M_TUNE = 8,
	M_PROTOCOL = 9, M_ACK = 10, M_SCOPE = 11, M_EVENTS = 12, M_STATE = 13, M_MONITOR = 14, M_UPDATE = 15 };
enum { Q_HELLO = 0x81, Q_PARAMS = 0x82, Q_SET = 0x83, Q_SIGNALS = 0x84, Q_RATE = 0x85, Q_CONTROL = 0x86, Q_SAVE = 0x87,
	Q_ACTION = 0x88, Q_GET = 0x89, Q_PROTOCOL = 0x8A, Q_UPDATE = 0x8B };
enum { UP_BEGIN = 1, UP_DATA, UP_INSTALL, UP_CANCEL, UP_BACK };
enum { ACT_DEFAULTS = 1, ACT_PRESET, ACT_TUNE, ACT_TUNE_STOP, ACT_TUNE_ACCEPT, ACT_TEST, ACT_BASELINE, ACT_CLEAR_MAP, ACT_LEARN,
	ACT_CLEAR_FUEL };

typedef struct { uint8_t d[JL_LINK_MAX]; uint32_t n; } packet;

static void u8(packet *p, uint32_t v) { if (p->n < JL_LINK_MAX) p->d[p->n++] = (uint8_t)v; }
static void u16(packet *p, uint32_t v) { u8(p, v & 255u); u8(p, v >> 8 & 255u); }
static void u32(packet *p, uint32_t v) { u16(p, v & 0xFFFFu); u16(p, v >> 16); }
static void f32(packet *p, float v) { union { float f; uint32_t u; } w; w.f = v; u32(p, w.u); }
static void str(packet *p, const char *s) { while (s && *s) u8(p, (uint8_t)*s++); u8(p, 0); }

static uint32_t rd(const uint8_t *d, int n) { uint32_t v = 0; while (n--) v = v << 8 | d[n]; return v; }
static float rdf(const uint8_t *d) { union { float f; uint32_t u; } w; w.u = rd(d, 4); return w.f; }

static uint32_t can_room(const ecu_app *a) { return a->io.can_room ? a->io.can_room(a->io.ctx) : 128u; }

static bool post(ecu_app *a, uint8_t type, const packet *p)
{
	uint8_t frame[JL_LINK_MAX + JL_LINK_EXTRA];
	uint32_t n = jl_link_build(frame, type, a->seq, p->d, p->n), i;

	if (a->by_can) {
		if (can_room(a) < (n + 7u) / 8u)
			return false;                    /* whole messages only: a part of one fills a slow bus for nothing */
		for (i = 0; i < n; i += 8)
			if (!a->io.can || !a->io.can(a->io.ctx, ECU_CAN_TO_STATION, true, frame + i, (uint8_t)(n - i < 8 ? n - i : 8)))
				return false;
		a->seq++;
		return true;
	}
	if (!a->io.station || !a->io.station(a->io.ctx, frame, n))
		return false;
	a->seq++;
	return true;
}

void ecu_text(ecu_app *a, uint8_t level, const char *text)
{
	packet p;
	p.n = 0;
	u8(&p, level);
	str(&p, text);
	(void)post(a, M_TEXT, &p);
}

static const struct { const char *key, *unit; uint8_t decimals; } SIGNALS[JL_S_COUNT] = {
#define X(name, unit, decimals) { #name, unit, decimals },
	JL_TURBINE_SIGNALS(X)
#undef X
};

static bool send_param(ecu_app *a, uint32_t i)
{
	const jl_param *t = &ecu_params(a)[i];
	packet p;
	p.n = 0;
	u16(&p, i); u8(&p, t->type); u8(&p, t->flags);
	f32(&p, *t->value); f32(&p, t->standard); f32(&p, t->min); f32(&p, t->max);
	str(&p, t->key); str(&p, t->unit); str(&p, t->choices);
	return post(a, M_PARAM, &p);
}

static bool send_state(ecu_app *a)
{
	packet p;
	p.n = 0;
	u8(&p, (a->unsaved ? 1u : 0u) | (a->vibe.has_base ? 2u : 0u) | (a->user_ok ? 4u : 0u) | (a->vibe.learning ? 8u : 0u) |
		(uint32_t)a->pending_motor << 4 | (a->told_running ? 64u : 0u));
	str(&p, a->pending_error);
	u16(&p, ecu_can_kbit(a));                /* the station uses it if the serial line fails */
	return post(a, M_STATE, &p);
}

static bool send_map(ecu_app *a)
{
	jl_vibe_band b[JL_VIBE_BANDS];
	int n = jl_vibe_bands(&a->vibe, b), i, k;
	packet p;
	p.n = 0;
	f32(&p, a->active.vibe.rpm_top);
	u8(&p, JL_VIBE_BINS); u8(&p, (uint32_t)n);
	for (k = 0; k < 2; k++)
		for (i = 0; i < JL_VIBE_BINS; i++) {
			const jl_vibe_bin *q = k ? &a->vibe.base.bin[i] : &a->vibe.map.bin[i];
			bool have = q->count > 0 && (k == 0 || a->vibe.has_base);
			u16(&p, have ? 1u + (uint32_t)jl_clamp(q->shaft * 100.0f, 0.0f, 65000.0f) : 0u);
		}
	for (i = 0; i < n; i++) {
		f32(&p, b[i].low); f32(&p, b[i].high); f32(&p, b[i].peak);
	}
	return post(a, M_MAP, &p);
}

static bool send_tune(ecu_app *a)
{
	const ecu_tune *t = &a->tune;
	packet p;
	int i;
	p.n = 0;
	u8(&p, t->kind); u8(&p, t->state); u8(&p, (uint32_t)t->which); u8(&p, (uint32_t)(100.0f * jl_clamp(t->progress, 0.0f, 1.0f)));
	str(&p, t->text);
	for (i = 0; i < 5; i++)
		f32(&p, t->value[i]);
	u8(&p, t->kind == ECU_TUNE_SURVEY ? (uint32_t)t->n : 0u);
	for (i = 0; t->kind == ECU_TUNE_SURVEY && i < t->n; i++) {
		f32(&p, t->point[i].rpm); u16(&p, (uint32_t)(jl_clamp(t->point[i].fuel, 0.0f, 1.0f) * 60000.0f));
		u16(&p, (uint32_t)jl_clamp(t->point[i].egt, 0.0f, 2000.0f)); u16(&p, (uint32_t)jl_clamp(t->point[i].shaft * 100.0f, 0.0f, 65000.0f));
	}
	u8(&p, (uint32_t)t->bands);
	for (i = 0; i < t->bands; i++) {
		f32(&p, t->band[i].low); f32(&p, t->band[i].high);
	}
	return post(a, M_TUNE, &p);
}

static void send_events(ecu_app *a)
{
	packet p;
	p.n = 0;
	if (a->events - a->event_at > ECU_EVENTS)
		a->event_at = a->events - ECU_EVENTS;
	u32(&p, a->event_at);
	while (a->event_at + (p.n - 4u) / 6u < a->events) {
		const ecu_event *e = &a->event[(a->event_at + (p.n - 4u) / 6u) % ECU_EVENTS];
		u32(&p, e->second);
		u16(&p, (uint16_t)e->code);
	}
	if (post(a, M_EVENTS, &p))
		a->event_at = a->events;
}

/* ---- a new program for the ECU */

/* The answer to every piece is short, the texts only come when something changes */
static bool send_update(ecu_app *a, bool all)
{
	const ecu_update *u = a->io.update;
	packet p;

	p.n = 0;
	u8(&p, (uint32_t)a->up_state);
	u8(&p, u ? 1u | (u->trial ? 2u : 0u) | (u->previous ? 4u : 0u) : 0u);
	u8(&p, u ? u->result : 0u);
	u32(&p, a->up_got); u32(&p, a->up_size);
	if (all) {
		str(&p, u ? u->version : 0); str(&p, u ? u->previous : 0); str(&p, a->up_error);
	}
	return post(a, M_UPDATE, &p);
}

static void update_message(ecu_app *a, const uint8_t *d, uint32_t n)
{
	ecu_update *u = a->io.update;
	const char *error;
	uint32_t i, at;

	if (!u || !n || a->up_state == 3) {
		(void)send_update(a, true);
		return;
	}
	error = d[0] == UP_CANCEL ? 0 : u->trial ? "the running program is still on trial" : ecu_busy(a);
	switch (error ? 0 : d[0]) {
	case UP_BEGIN:
		a->up_got = 0;
		a->up_size = n >= 5 ? rd(d + 1, 4) : 0;
		a->up_state = 1;
		if (!a->up_size || a->up_size > u->room)
			error = "the file is too large";
		break;
	case UP_DATA:                            /* a piece at another place: the station sees what is needed */
		at = n >= 5 ? rd(d + 1, 4) : 0xFFFFFFFFu;
		if (a->up_state != 1 || at != a->up_got || n - 5u > a->up_size - at) {
			(void)send_update(a, false);
			return;
		}
		for (i = 5; i < n; i++)
			u->buffer[a->up_got++] = d[i];
		if (a->up_got < a->up_size) {
			(void)send_update(a, false);
			return;
		}
		error = u->check(a->io.ctx, u->buffer, a->up_size);
		a->up_state = 2;
		break;
	case UP_INSTALL:
	case UP_BACK:
		a->up_back = d[0] == UP_BACK;
		if (a->up_back ? !u->previous : a->up_state != 2)
			error = a->up_back ? "there is no program before this one" : "the program is not complete";
		a->up_state = 3;
		a->up_due = a->now_ms + 300u;        /* the station still gets the answer */
		break;
	default:
		a->up_state = 0;
		break;
	}
	a->up_error = error;
	if (error)
		a->up_state = 0;
	a->send_update = !send_update(a, true);
}

static void update_step(ecu_app *a)
{
	const char *error = 0;

	if (a->up_state == 0 || !a->io.update)
		return;
	if (a->up_state < 3) {
		if (!ecu_running(a))
			return;
		error = "the engine was started";
	} else {
		error = ecu_busy(a);                 /* all the time: what was on a moment ago may not be off yet */
		if (!error && (int32_t)(a->now_ms - a->up_due) < 0)
			return;
		if (!error)
			error = a->io.update->install(a->io.ctx, a->up_back ? 0 : a->io.update->buffer, a->up_size);
		if (!error) {                        /* only a simulated board comes back without one */
			a->up_due = a->now_ms + 60000u;
			return;
		}
	}
	a->up_state = 0;
	a->up_error = error;
	a->send_update = true;
}

/* Collects the traffic of one step; what does not fit is left out. */
void ecu_monitor(ecu_app *a, int bus, uint32_t id, const uint8_t *data, uint32_t len)
{
	uint8_t *p = a->monitor + a->monitor_len;
	uint32_t i;

	if (len > JL_EFI_STATUS_LEN)
		len = JL_EFI_STATUS_LEN;
	if ((int32_t)(a->monitor_until - a->now_ms) <= 0 || a->monitor_len + 6u + len > sizeof a->monitor)
		return;
	*p++ = (uint8_t)bus;
	for (i = 0; i < 4; i++)
		*p++ = (uint8_t)(id >> 8 * i);
	*p++ = (uint8_t)len;
	for (i = 0; i < len; i++)
		*p++ = data[i];
	a->monitor_len += 6u + len;
}

/* A few messages per step, so that the line and the CPU are never blocked. */
void ecu_link_step(ecu_app *a)
{
	packet p;
	int i, budget = a->by_can ? can_room(a) >= 96u : 4;    /* long lists leave room for values and answers */

	update_step(a);
	if (!a->station_seen)
		return;
	if (a->send_hello) {
		p.n = 0;
		u8(&p, ECU_VERSION); u16(&p, (uint32_t)ecu_param_count()); u16(&p, JL_S_COUNT); str(&p, a->io.name ? a->io.name : "Jetcu");
		if (!post(a, M_HELLO, &p))
			return;
		a->send_hello = false;
	}
	if ((int32_t)(a->now_ms - a->telemetry_due) >= 0) {
		p.n = 0;
		u32(&p, a->now_ms);
		u32(&p, (uint32_t)(a->engine.faults & 0xFFFFFFFFu)); u32(&p, (uint32_t)(a->engine.faults >> 32));
		for (i = 0; i < JL_S_COUNT; i++)
			f32(&p, a->sig[i]);
		if (!post(a, M_TELEMETRY, &p))
			return;                          /* before everything below, as soon as there is room */
		a->telemetry_due = a->now_ms + (a->by_can && a->telemetry_ms < 500u ? 500u : a->telemetry_ms);
	}
	if (a->told_running != ecu_running(a)) {     /* the ESP32 must not restart while the engine runs */
		a->told_running = !a->told_running;
		a->send_state = true;
	}
	if (a->send_state && send_state(a))
		a->send_state = false;
	if (a->send_tune && send_tune(a))
		a->send_tune = false;
	if (a->send_update && send_update(a, true))
		a->send_update = false;
	if (a->event_at != a->events)
		send_events(a);
	if (a->scope_left > 0 && a->scope_n >= 80) {
		p.n = 0;
		f32(&p, a->engine.rpm);
		for (i = 0; i < 240; i++)
			u16(&p, (uint16_t)a->scope[i]);
		(void)post(a, M_SCOPE, &p);
		a->scope_n = 0;
		a->scope_left--;
	}
	if (a->monitor_len) {
		uint32_t k;
		p.n = 0;
		u32(&p, a->now_ms);
		for (k = 0; k < a->monitor_len; k++)
			u8(&p, a->monitor[k]);
		(void)post(a, M_MONITOR, &p);
		a->monitor_len = 0;
	}
	while (budget > 0 && a->signal_at < a->signal_end) {
		p.n = 0;
		u16(&p, a->signal_at); u8(&p, SIGNALS[a->signal_at].decimals);
		str(&p, SIGNALS[a->signal_at].key); str(&p, SIGNALS[a->signal_at].unit);
		if (!post(a, M_SIGNAL, &p))
			return;
		a->signal_at++;
		budget--;
	}
	while (budget > 0 && a->param_at < a->param_end) {
		if (!send_param(a, a->param_at))
			return;
		a->param_at++;
		budget--;
	}
	if (budget > 0 && a->blob_out < a->blob_out_len) {
		uint32_t k, n = a->blob_out_len - a->blob_out;
		n = n > 400u ? 400u : n;
		p.n = 0;
		u16(&p, a->blob_out); u16(&p, a->blob_out_len);
		for (k = 0; k < n; k++)
			u8(&p, a->blob[a->blob_out + k]);
		if (post(a, M_PROTOCOL, &p))
			a->blob_out += n;
	}
}

static void ack(ecu_app *a, uint8_t what, uint8_t result, const char *text)
{
	packet p;
	p.n = 0;
	u8(&p, what); u8(&p, result); str(&p, text);
	(void)post(a, M_ACK, &p);
}

static void action(ecu_app *a, uint8_t what, float value, float extra)
{
	const char *error = 0;
	bool off = !ecu_running(a);

	switch (what) {
	case ACT_DEFAULTS:
		if (off) {
			jl_param_defaults(ecu_params(a), ecu_param_count());
			a->unsaved = true;
			ecu_apply(a);
			a->param_at = 0;
			a->param_end = (uint32_t)ecu_param_count();
		} else
			error = "stop the engine first";
		break;
	case ACT_PRESET:
		if (off) {
			ecu_load_preset(a, (int)value);
			a->param_at = 0;
			a->param_end = (uint32_t)ecu_param_count();
		} else
			error = "stop the engine first";
		break;
	case ACT_TUNE: ecu_tune_start(a, (ecu_tune_kind)(int)jl_clamp(value, 0.0f, 4.0f), (int)jl_clamp(extra, 0.0f, 2.0f)); break;
	case ACT_TUNE_STOP:
		if (a->tune.state == ECU_TS_BUSY)
			a->tune.text = "stopped";
		ecu_tune_end(a);
		a->tune.state = ECU_TS_IDLE;
		a->send_tune = true;
		break;
	case ACT_TUNE_ACCEPT:
		error = ecu_tune_accept(a);
		a->param_at = 0;
		a->param_end = (uint32_t)ecu_param_count();
		break;
	case ACT_TEST:
		if (value < 0.5f)
			a->test = ECU_TEST_NONE;
		else {
			int test = (int)jl_clamp(value, 0.0f, 100.0f);
			error = ecu_test_error(a, test);
			if (!error) {
				a->test = test;
				a->test_value = extra;
				a->test_until = a->now_ms + (test <= ECU_TEST_VALVE ? 3000u : test <= ECU_TEST_SEPARATOR ? 10000u :
					test == ECU_TEST_CONVERTER ? 3600000u : 60000u);
			}
		}
		break;
	case ACT_BASELINE:
		if (jl_vibe_coverage(&a->vibe, &a->vibe.map, a->active.engine.idle_rpm, a->active.engine.max_rpm) < 0.3f)
			error = "the map is still too empty";
		else
			jl_vibe_take_baseline(&a->vibe);
		a->unsaved = true;
		break;
	case ACT_CLEAR_MAP: jl_vibe_clear_map(&a->vibe); break;
	case ACT_LEARN: a->vibe.learning = value > 0.5f; break;
	case ACT_CLEAR_FUEL: a->fuel_ml = 0.0f; break;
	default: error = "unknown"; break;
	}
	a->send_state = true;
	ack(a, what, error ? 1 : 0, error);
}

static void receive(ecu_app *a)
{
	const uint8_t *d = jl_link_data(&a->link);
	uint32_t n = jl_link_len(&a->link), i;
	uint8_t type = jl_link_type(&a->link);

	a->station_seen = true;
	switch (type) {
	case Q_HELLO:
		a->send_hello = a->send_state = a->send_tune = true;
		a->event_at = a->events > ECU_EVENTS ? a->events - ECU_EVENTS : 0;
		break;
	case Q_PARAMS:
		if (n >= 4) {
			a->param_at = rd(d, 2);
			a->param_end = a->param_at + rd(d + 2, 2);
			if (a->param_end > (uint32_t)ecu_param_count())
				a->param_end = (uint32_t)ecu_param_count();
		}
		break;
	case Q_SIGNALS:
		a->signal_at = 0;
		a->signal_end = JL_S_COUNT;
		break;
	case Q_SET:
		if (n >= 6) {
			packet p;
			const jl_param *t = ecu_params(a);
			jl_param_result r;
			i = rd(d, 2);
			r = jl_param_set(t, ecu_param_count(), (int)i, rdf(d + 2), ecu_running(a));
			if (r == JL_PARAM_OK) {
				a->unsaved = true;
				ecu_apply(a);
			}
			p.n = 0;
			u16(&p, i); u8(&p, r); f32(&p, r == JL_PARAM_UNKNOWN ? 0.0f : *t[i].value);
			(void)post(a, M_VALUE, &p);
		}
		break;
	case Q_RATE:
		if (n >= 2)
			a->telemetry_ms = rd(d, 2) < 20u ? 20u : rd(d, 2);
		break;
	case Q_CONTROL:                          /* command, throttle; several times per second */
		if (n >= 5) {
			float t = rdf(d + 1);
			a->station_ms = a->now_ms;
			a->station_throttle = jl_clamp(jl_finite(t) ? t : 0.0f, 0.0f, 1.0f);
			if (d[0] == JC_CMD_STOP) {
				ecu_command(a, JC_CMD_STOP);
				if (a->tune.state == ECU_TS_BUSY) {
					ecu_tune_end(a);
					a->tune.state = ECU_TS_IDLE;
					a->send_tune = true;
				}
			} else if (d[0] > JC_CMD_STOP && d[0] <= JC_CMD_DRY_CRANK) {
				if ((int)a->active.cmd_source == ECU_SOURCE_STATION || (int)a->active.cmd_source == ECU_SOURCE_ANALOG)
					ecu_command(a, (jc_command)d[0]);
				else
					ecu_text(a, 1, "the commands come from another source, see the settings");
			}
		}
		break;
	case Q_SAVE:
		ack(a, Q_SAVE, ecu_save(a) ? 0 : 1, a->unsaved ? "not saved: engine running, or no memory" : 0);
		a->send_state = true;
		break;
	case Q_ACTION:
		if (n >= 9)
			action(a, d[0], rdf(d + 1), rdf(d + 5));
		break;
	case Q_GET:                              /* 1 map, 2 raw acceleration, 3 to 5 a protocol description, 6 the traffic for 10 s, 7 the program */
		if (n >= 1 && d[0] == 1)
			(void)send_map(a);
		else if (n >= 1 && d[0] == 2)
			a->scope_left = 4;
		else if (n >= 1 && d[0] == 6)
			a->monitor_until = a->now_ms + 10000u;
		else if (n >= 1 && d[0] == 7)
			(void)send_update(a, true);
		else if (n >= 1 && d[0] >= 3 && d[0] <= 5) {
			const jl_protocol *q = d[0] == 3 ? (a->user_ok ? &a->user.def : 0) : (d[0] == 4 ? &jl_swiwin : &jl_turbine_can);
			a->blob_out = 0;
			a->blob_out_len = q ? jl_protocol_store(q, a->blob, sizeof a->blob) : 0u;
			if (!q)
				ack(a, Q_GET, 1, "nothing is stored");
		}
		break;
	case Q_PROTOCOL:                         /* offset, total, bytes */
		if (n >= 4 && !ecu_running(a)) {
			uint32_t at = rd(d, 2), total = rd(d + 2, 2);
			a->blob_out = a->blob_out_len = 0;
			if (at == 0)
				a->blob_len = 0;
			if (at != a->blob_len || at + n - 4u > sizeof a->blob || total > sizeof a->blob) {
				ack(a, Q_PROTOCOL, 1, "transfer broken");
				break;
			}
			for (i = 4; i < n; i++)
				a->blob[a->blob_len++] = d[i];
			if (a->blob_len == total) {
				static jl_user_protocol fresh;
				const char *error = jl_user_protocol_load(&fresh, a->blob, total);
				if (!error) {                /* only a good one replaces the old one */
					(void)jl_user_protocol_load(&a->user, a->blob, total);
					a->user_ok = true;
					a->unsaved = true;
					ecu_protocols(a);
					ecu_apply(a);
				}
				ack(a, Q_PROTOCOL, error ? 1 : 0, error);
				a->blob_len = 0;
			} else
				ack(a, Q_PROTOCOL, 2, 0);    /* next part */
		} else
			ack(a, Q_PROTOCOL, 1, "stop the engine first");
		break;
	case Q_UPDATE: update_message(a, d, n); break;
	default: break;
	}
}

void ecu_station_rx(ecu_app *a, const uint8_t *data, uint32_t len)
{
	a->by_can = false;
	ecu_station_bytes(a, data, len);
}

void ecu_station_bytes(ecu_app *a, const uint8_t *data, uint32_t len)
{
	while (len--)
		if (jl_link_byte(&a->link, *data++))
			receive(a);
}
