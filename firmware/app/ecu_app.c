#include "ecu_app.h"

/* Places in the EEPROM. Two of each, see jl_param.h */
static const jl_store_place AT_SETTINGS = { 0, 4096 }, AT_BASELINE = { 8192, 1024 }, AT_PROTOCOL = { 10240, 4096 },
	AT_TOTALS = { 18432, 64 };
#define HAS_STORE(a) ((a)->io.store.read && (a)->io.store.write)

bool ecu_running(const ecu_app *a) { return a->engine.mode != JC_OFF; }

/* Without an engine at the board there is no speed; that must not stop an update */
const char *ecu_busy(const ecu_app *a)
{
	if (ecu_running(a))
		return "stop the engine first";
	if (a->engine.rpm_ok && a->engine.rpm > 0.005f * a->active.engine.max_rpm)
		return "wait until the engine stands still";
	if (a->test != ECU_TEST_NONE || a->tune.state == ECU_TS_BUSY)
		return "end the test first";
	return 0;
}

void ecu_command(ecu_app *a, jc_command c)
{
	a->pulse = c;
	a->pulse_until = a->now_ms + 50u;        /* long enough to be seen, then gone */
	a->test = ECU_TEST_NONE;
	if (c == JC_CMD_STOP)
		ecu_tune_halt(a);
}

static void remember(ecu_app *a, int code)
{
	ecu_event *e = &a->event[a->events % ECU_EVENTS];
	e->second = a->now_ms / 1000u;
	e->code = (int16_t)code;
	a->events++;
}

/* --------------------------------------------------------------- settings */

/* Makes the edited settings active, if they are good and the engine allows it. */
void ecu_apply(ecu_app *a)
{
	ecu_settings *s = &a->edit;
	static const jl_motor_board standard = { 25e-6f, 25e-6f, 0.6e-6f, 1.5e-6f, 82.0f, true, false, false, 0.0f, 0.0f, 0.0f };
	const char *error;
	int i, motor = 0;

	s->engine.name = "";
	s->engine.link_timeout_s = 0.1f;         /* the waiting time is in read_commands() */
	s->engine.confirmed = s->confirmed > 0.5f;
	s->engine.has_separator = s->has_separator > 0.5f;
	s->engine.has_oil_switch = s->has_oil_switch > 0.5f;
	s->engine.has_generator = s->has_generator > 0.5f;
	s->engine.vibration_action = (jc_vibration_action)(int)s->vibration_action;
	s->vibe.sample_hz = 8000.0f;
	s->vibe.rpm_top = 1.05f * s->engine.max_rpm;

	error = jc_profile_error(&s->engine);
	for (i = 0; !error && i < ECU_MOTORS; i++) {
		if (i == 2 && !s->engine.has_separator)
			continue;
		jl_motor_board board = standard;
		error = a->io.board && !a->io.board(a->io.ctx, i, s, &board) ? "the hardware of this motor cannot work like that" :
			jl_motor_config_error(&s->motor[i], &board);
		if (error)
			motor = i + 1;
	}
	for (i = 1; !error && i < ECU_FUEL_CURVE; i++)
		if (s->pump_curve[i] < s->pump_curve[i - 1])
			error = "pump curve must rise";
	if (!error && !(s->cmd_rc_high != s->cmd_rc_low && s->cmd_adc_high != s->cmd_adc_low))
		error = "command input: low and high are the same";
	if (!error && a->io.check)
		error = a->io.check(a->io.ctx, s);
	if (!error && s->can_protocol == (float)ECU_CAN_USER && !(a->user_ok && a->user.def.can))
		error = "no own CAN protocol is stored";
	if (!error && s->serial_protocol == (float)ECU_SERIAL_USER && !(a->user_ok && !a->user.def.can))
		error = "no own serial protocol is stored";
	a->pending_error = error;
	a->pending_motor = motor;
	a->send_state = true;
	if (error)
		return;

	{
		bool map_changed = s->vibe.rpm_top != a->active.vibe.rpm_top;
		a->active = *s;
		a->vibe.cfg = s->vibe;
		if (map_changed) {                   /* the bins mean other speeds now */
			jl_vibe_clear_map(&a->vibe);
			a->vibe.has_base = false;
		}
	}
	if (!ecu_running(a)) {
		jc_profile_changed(&a->engine);
		ecu_protocols(a);
	}
	if (a->io.settings)
		a->io.settings(a->io.ctx, &a->active);
}

jl_param_result ecu_set(ecu_app *a, const char *key, float value)
{
	const jl_param *t = ecu_params(a);
	jl_param_result r = jl_param_set(t, ecu_param_count(), jl_param_find(t, ecu_param_count(), key), value, ecu_running(a));
	if (r == JL_PARAM_OK) {
		a->unsaved = true;
		ecu_apply(a);
	}
	return r;
}

static void copy(void *to, const void *from, uint32_t n)
{
	uint8_t *t = to;
	const uint8_t *f = from;
	while (n--)
		*t++ = *f++;
}

/* A vibration map in 4 bytes per bin */
static void pack_map(const jl_vibe_map *m, uint8_t *d)
{
	int i;
	for (i = 0; i < JL_VIBE_BINS; i++, d += 4) {
		uint32_t x = m->bin[i].count ? 1u + (uint32_t)jl_clamp(m->bin[i].shaft * 100.0f, 0.0f, 65000.0f) : 0u;
		uint32_t y = (uint32_t)jl_clamp(m->bin[i].high * 1000.0f, 0.0f, 65000.0f);
		d[0] = (uint8_t)(x & 255u); d[1] = (uint8_t)(x >> 8); d[2] = (uint8_t)(y & 255u); d[3] = (uint8_t)(y >> 8);
	}
}

static void unpack_map(jl_vibe_map *m, const uint8_t *d)
{
	int i;
	for (i = 0; i < JL_VIBE_BINS; i++, d += 4) {
		uint32_t x = (uint32_t)d[0] | (uint32_t)d[1] << 8;
		m->bin[i].count = x ? 1 : 0;
		m->bin[i].shaft = x ? (float)(x - 1u) / 100.0f : 0.0f;
		m->bin[i].high = (float)((uint32_t)d[2] | (uint32_t)d[3] << 8) / 1000.0f;
	}
}

static bool save_totals(ecu_app *a)
{
	float v[3];
	uint8_t d[12];
	v[0] = a->total_h; v[1] = a->starts; v[2] = a->fuel_ml;
	copy(d, v, 12);
	return HAS_STORE(a) && jl_store_write(&a->io.store, &AT_TOTALS, d, 12);
}

bool ecu_save(ecu_app *a)
{
	static uint8_t d[4096];
	uint32_t n;
	bool ok;

	if (!HAS_STORE(a) || ecu_running(a))
		return false;
	n = jl_param_save(ecu_params(a), ecu_param_count(), d, sizeof d - 16u);
	ok = n && jl_store_write(&a->io.store, &AT_SETTINGS, d, n);
	if (a->vibe.has_base) {
		pack_map(&a->vibe.base, d + 4);
		copy(d, &a->active.vibe.rpm_top, 4);
		ok = jl_store_write(&a->io.store, &AT_BASELINE, d, 4u + 4u * JL_VIBE_BINS) && ok;
	}
	if (a->user_ok) {
		n = jl_protocol_store(&a->user.def, d, sizeof d - 16u);
		ok = n && jl_store_write(&a->io.store, &AT_PROTOCOL, d, n) && ok;
	}
	if (ok)
		a->unsaved = false;
	return save_totals(a) && ok;
}

static void load(ecu_app *a)
{
	static uint8_t d[4096];
	uint32_t n;

	jl_param_defaults(ecu_params(a), ecu_param_count());
	if (!HAS_STORE(a))
		return;
	n = jl_store_read(&a->io.store, &AT_SETTINGS, d, sizeof d);
	jl_param_load(ecu_params(a), ecu_param_count(), d, n);
	n = jl_store_read(&a->io.store, &AT_PROTOCOL, d, sizeof d);
	a->user_ok = n && !jl_user_protocol_load(&a->user, d, n);
	n = jl_store_read(&a->io.store, &AT_TOTALS, d, sizeof d);
	if (n == 12u) {
		float v[3];
		copy(v, d, 12);
		if (jl_finite(v[0]) && jl_finite(v[1]) && jl_finite(v[2])) {
			a->total_h = v[0]; a->starts = v[1]; a->fuel_ml = v[2];
		}
	}
}

static void load_baseline(ecu_app *a)
{
	static uint8_t d[1024];
	float top;
	if (!HAS_STORE(a) || jl_store_read(&a->io.store, &AT_BASELINE, d, sizeof d) != 4u + 4u * JL_VIBE_BINS)
		return;
	copy(&top, d, 4);
	if (top == a->active.vibe.rpm_top) {     /* else the engine is another one now */
		unpack_map(&a->vibe.base, d + 4);
		a->vibe.has_base = true;
	}
}

/* -------------------------------------------------------------- protocols */

static float get_signal(void *ctx, uint16_t s) { return s < JL_S_COUNT ? ((ecu_app *)ctx)->sig[s] : 0.0f; }

static void set_signal(void *ctx, uint16_t s, float v)
{
	ecu_app *a = ctx;
	bool chosen = a->active.cmd_source == (float)ECU_SOURCE_PROTOCOL;

	if (s < JL_S_CMD_SWITCH || s > JL_S_CMD_TEST)
		return;                              /* measured values cannot be written */
	a->wire_ms = a->now_ms;
	a->wire_seen = true;
	switch (s) {
	case JL_S_CMD_THROTTLE: a->wire_throttle = jl_clamp(v * 0.01f, 0.0f, 1.0f); break;
	case JL_S_CMD_STOP: if (v > 0.0f) ecu_command(a, JC_CMD_STOP); break;      /* from everywhere, always */
	case JL_S_CMD_START: if (v > 0.0f && chosen) ecu_command(a, JC_CMD_START); break;
	case JL_S_CMD_COOL: if (v > 0.0f && chosen) ecu_command(a, JC_CMD_COOL); break;
	case JL_S_CMD_CRANK: if (v > 0.0f && chosen) ecu_command(a, JC_CMD_DRY_CRANK); break;
	case JL_S_CMD_SWITCH: {
		int x = (int)jl_clamp(v, 0.0f, 3.0f);
		if (x == JL_SWITCH_NONE)
			break;
		/* START only counts after READY or STOP was seen, so not at power-up. */
		if (x == JL_SWITCH_STOP && a->last_switch != x)
			ecu_command(a, JC_CMD_STOP);
		else if (x == JL_SWITCH_START && chosen && (a->last_switch == JL_SWITCH_READY || a->last_switch == JL_SWITCH_STOP))
			ecu_command(a, JC_CMD_START);
		a->last_switch = x;
		break;
	}
	default: break;
	}
	a->sig[s] = v;
}

static bool send_can(void *ctx, uint32_t id, bool ext, const uint8_t *d, uint8_t len)
{
	ecu_app *a = ctx;
	if (!a->io.can || !a->io.can(a->io.ctx, id, ext, d, len))
		return false;
	ecu_monitor(a, ECU_BUS_SENT | (ext ? ECU_BUS_EXTENDED : 0), id, d, len);
	return true;
}

static bool send_serial(void *ctx, uint32_t id, bool ext, const uint8_t *d, uint8_t len)
{
	ecu_app *a = ctx;
	(void)id;
	(void)ext;
	if (!a->io.serial || !a->io.serial(a->io.ctx, d, len))
		return false;
	ecu_monitor(a, ECU_BUS_SENT | ECU_BUS_SERIAL, 0, d, len);
	return true;
}

void ecu_protocols(ecu_app *a)
{
	const ecu_settings *s = &a->active;
	jl_proto_io can, serial;

	can.ctx = serial.ctx = a;
	can.get = serial.get = get_signal;
	can.set = serial.set = set_signal;
	can.send = send_can;
	serial.send = send_serial;
	jl_canas_init(&a->canas, (int)s->can_protocol == ECU_CAN_TJ100 ? &jl_tj100 : 0, &can, (uint8_t)s->can_node,
		(uint16_t)s->can_period_ms);
	jl_proto_init(&a->can, (int)s->can_protocol == ECU_CAN_JETCU ? &jl_turbine_can :
		((int)s->can_protocol == ECU_CAN_USER && a->user_ok && a->user.def.can ? &a->user.def : 0), &can, true);
	jl_proto_init(&a->serial, (int)s->serial_protocol == ECU_SERIAL_SWIWIN ? &jl_swiwin :
		((int)s->serial_protocol == ECU_SERIAL_USER && a->user_ok && !a->user.def.can ? &a->user.def : 0), &serial, true);
	a->mavlink.system = (uint8_t)s->mav_system;
	a->mavlink.component = 1;
	a->last_switch = 0;
}

uint32_t ecu_can_kbit(const ecu_app *a)
{
	const ecu_settings *s = &a->active;
	if ((int)s->can_protocol == ECU_CAN_OFF)
		return 0;
	if (s->can_kbit >= 10.0f)
		return (uint32_t)s->can_kbit;
	return (a->canas.def ? a->canas.def->baud : a->can.def ? a->can.def->baud : 500000u) / 1000u;
}

uint32_t ecu_serial_baud(const ecu_app *a)
{
	const ecu_settings *s = &a->active;
	if ((int)s->serial_protocol == ECU_SERIAL_OFF)
		return 0;
	if (s->serial_baud >= 600.0f)
		return (uint32_t)s->serial_baud;
	return a->serial.def ? a->serial.def->baud : 57600u;     /* MAVLink */
}

void ecu_can_rx(ecu_app *a, uint32_t id, bool extended, const uint8_t *data, uint8_t len)
{
	if (extended && id == ECU_CAN_FROM_STATION) {
		a->by_can = true;
		ecu_station_bytes(a, data, len);
		return;
	}
	ecu_monitor(a, extended ? ECU_BUS_EXTENDED : 0, id, data, len);
	if (a->canas.def && !extended && jl_canas_rx(&a->canas, id, data, len))
		a->wire_ms = a->now_ms;              /* a master that only reads is alive too */
	(void)jl_proto_can(&a->can, id, extended, data, len);
}

void ecu_serial_rx(ecu_app *a, const uint8_t *data, uint32_t len)
{
	ecu_monitor(a, ECU_BUS_SERIAL, 0, data, len);
	jl_proto_serial(&a->serial, data, len);
}

static void step_protocols(ecu_app *a)
{
	jl_canas_step(&a->canas, a->now_ms);
	jl_proto_step(&a->can, a->now_ms);
	jl_proto_step(&a->serial, a->now_ms);
	if ((int)a->active.serial_protocol == ECU_SERIAL_MAVLINK && (int32_t)(a->now_ms - a->mav_due) >= 0) {
		uint8_t frame[JL_EFI_STATUS_LEN];
		jl_proto_io io = a->can.io;
		uint32_t n = jl_efi_status(&a->mavlink, &io, frame);
		if (send_serial(a, 0, false, frame, (uint8_t)n))
			a->mav_due = a->now_ms + (uint32_t)(1000.0f / a->active.mav_rate_hz);
	}
}

/* ----------------------------------------------------------------- command */

static float span(float v, float low, float high) { return jl_clamp((v - low) / (high - low), 0.0f, 1.0f); }

/* With one stick or knob: full for a second and back to zero within three seconds starts
 * the engine. */
static void start_gesture(ecu_app *a, float t)
{
	const ecu_settings *s = &a->active;

	if (a->engine.mode != JC_OFF || a->tune.state == ECU_TS_BUSY) {
		a->rc_up_ms = 0;             /* not while the stick is being calibrated */
	} else if (t >= s->cmd_rc_start) {
		if (!a->rc_up_ms)
			a->rc_up_ms = a->now_ms | 1u;
		a->rc_top_ms = a->now_ms;
	} else if (a->rc_up_ms && t < 0.05f) {
		if (a->rc_top_ms - a->rc_up_ms >= 1000u && a->now_ms - a->rc_top_ms < 3000u)
			ecu_command(a, JC_CMD_START);
		a->rc_up_ms = 0;
	}
}

/* An RC pulse clearly below the lowest position (trim down) stops it. */
static void rc_gesture(ecu_app *a, float us, float t)
{
	const ecu_settings *s = &a->active;
	float side = s->cmd_rc_high > s->cmd_rc_low ? 1.0f : -1.0f;

	if ((us - s->cmd_rc_low) * side < -60.0f) {
		if (!a->rc_low)
			ecu_command(a, JC_CMD_STOP);
		a->rc_low = true;
		a->rc_up_ms = 0;
		return;
	}
	a->rc_low = false;
	start_gesture(a, t);
}

/* The switch on pin 1 to ground. A switch that is closed at power-up starts nothing. */
static void read_switch(ecu_app *a, const ecu_measure *m, float t)
{
	bool closed = (m->io_in & ECU_IN_SWITCH) != 0;

	if (closed != a->sw_raw) {
		a->sw_raw = closed;
		a->sw_ms = a->now_ms;
	}
	if (a->now_ms - a->sw_ms < 50u || (a->sw_known && closed == a->sw_closed))
		return;
	if (a->sw_known && (int)a->active.cmd_switch > 0) {
		if (!closed)
			ecu_command(a, JC_CMD_STOP);
		else if ((int)a->active.cmd_switch == 2 && (int)a->active.cmd_source == ECU_SOURCE_ANALOG) {
			if (t < 0.05f)
				ecu_command(a, JC_CMD_START);
			else
				ecu_text(a, 2, "start refused: turn the throttle to zero first");
		}
	}
	a->sw_known = true;
	a->sw_closed = closed;
}

/* A knob between 10 V and ground. If its ground wire breaks, the voltage jumps up, which
 * would be a sudden full throttle. No hand is that quick, so a jump is not followed until
 * the knob is back where it was or at zero. A broken signal wire reads zero: idle. */
static bool read_knob(ecu_app *a, jc_signal v, float *t)
{
	const ecu_settings *s = &a->active;

	if (!v.valid || !(v.value > -1.0f && v.value < 16.0f))
		return false;
	*t = span(v.value, s->cmd_adc_low, s->cmd_adc_high);
	if (*t > a->knob + 0.3f)
		a->knob_bad = true;
	else if (a->knob_bad && (*t < 0.05f || (*t < a->knob + 0.05f && *t > a->knob - 0.05f)))
		a->knob_bad = false;
	if (a->knob_bad)
		return false;
	a->knob = *t;
	return true;
}

static void read_commands(ecu_app *a, const ecu_measure *m)
{
	const ecu_settings *s = &a->active;
	uint32_t timeout = (uint32_t)(1000.0f * s->cmd_timeout_s);
	float t = 0.0f;
	bool ok = false;

	switch ((int)s->cmd_source) {
	case ECU_SOURCE_STATION:
		ok = a->station_seen && a->now_ms - a->station_ms <= timeout;
		t = a->station_throttle;
		break;
	case ECU_SOURCE_PROTOCOL:
		ok = a->wire_seen && a->now_ms - a->wire_ms <= timeout;
		t = a->wire_throttle;
		break;
	case ECU_SOURCE_RC:
		ok = m->rc_us.valid && m->rc_us.value > 700.0f && m->rc_us.value < 2300.0f;
		t = span(m->rc_us.value, s->cmd_rc_low, s->cmd_rc_high);
		if (ok)
			rc_gesture(a, m->rc_us.value, t);
		break;
	default:
		ok = read_knob(a, m->throttle_v, &t);
		if (ok)
			start_gesture(a, t);
		break;
	}
	if (!jl_finite(t))
		ok = false;
	read_switch(a, m, ok ? t : 1.0f);
	if (ok) {                                /* curve: -1 flat at the start .. 1 steep at the start */
		t = t + s->cmd_curve * t * (1.0f - t);
		a->throttle = jl_clamp(t, 0.0f, 1.0f);
	}
	a->in.throttle = a->throttle;
	a->in.link_ok = ok;
	a->in.command = (int32_t)(a->pulse_until - a->now_ms) > 0 ? a->pulse : JC_CMD_NONE;
	if (a->in.command == JC_CMD_START && (int)s->cmd_switch > 0 && !(a->sw_known && a->sw_closed)) {
		a->in.command = a->pulse = JC_CMD_NONE;
		ecu_text(a, 2, "start refused: the switch is open");
	}
	if (a->in.command == JC_CMD_START && a->pending_error) {
		a->in.command = JC_CMD_NONE;         /* what is on the screen is not what would run */
		ecu_text(a, 2, "start refused: the settings contain an error");
		a->pulse = JC_CMD_NONE;
	}
	if (a->in.command == JC_CMD_START && a->io.update && (a->io.update->trial || a->up_state == 3)) {
		a->in.command = a->pulse = JC_CMD_NONE;
		ecu_text(a, 2, a->io.update->trial ? "start refused: the new program is still on trial" : "start refused: a new program is being installed");
	}
	if (a->in.command == JC_CMD_START && a->io.start_lock) {
		const char *why = a->io.start_lock(a->io.ctx);
		if (why) {
			a->in.command = a->pulse = JC_CMD_NONE;
			ecu_text(a, 2, why);
		}
	}
}

/* ------------------------------------------------------------------- step */

static int phase(const ecu_app *a)
{
	switch (a->engine.mode) {
	case JC_START:
		switch (a->engine.step) {
		case JC_STEP_OIL: return JL_P_OIL;
		case JC_STEP_CRANK: return JL_P_CRANK;
		case JC_STEP_LIGHT: return a->out.fuel_valve ? JL_P_LIGHT : JL_P_PREHEAT;
		case JC_STEP_ACCEL: return JL_P_ACCEL;
		default: return JL_P_GENERATOR;
		}
	case JC_RUN: return JL_P_RUN;
	case JC_COOL: return JL_P_COOL;
	case JC_DRY_CRANK: return JL_P_DRY_CRANK;
	default: return JL_P_OFF;
	}
}

static float or0(jc_signal s) { return s.valid && jl_finite(s.value) ? s.value : 0.0f; }

static void publish(ecu_app *a, const ecu_measure *m, float dt)
{
	const ecu_settings *s = &a->active;
	float *g = a->sig, n = a->engine.rpm / s->engine.max_rpm, flow = a->out.fuel * s->pump_ml_min;

	g[JL_S_RPM] = a->engine.rpm; g[JL_S_RPM_PERCENT] = 100.0f * n; g[JL_S_EGT] = a->engine.egt;
	g[JL_S_SETPOINT] = a->engine.mode == JC_RUN ? a->engine.target : 0.0f;
	g[JL_S_THROTTLE] = 100.0f * a->in.throttle; g[JL_S_FUEL] = 100.0f * a->out.fuel;
	g[JL_S_PHASE] = (float)phase(a); g[JL_S_FAULT] = (float)a->engine.trip; g[JL_S_START_BLOCK] = (float)a->engine.start_block;
	g[JL_S_T_INLET] = or0(a->in.air_c); g[JL_S_T_STARTER] = or0(m->t_motor[0]); g[JL_S_T_PUMP] = or0(m->t_motor[1]);
	g[JL_S_T_CONVERTER] = or0(m->t_converter); g[JL_S_T_BOARD] = or0(m->t_board);
	g[JL_S_P_AMBIENT] = 0.001f * or0(m->air_pa); g[JL_S_ALTITUDE] = m->air_pa.valid ? jl_air_altitude(jl_max(m->air_pa.value, 20000.0f)) : 0.0f;
	g[JL_S_AIR_FACTOR] = a->engine.air_fuel;
	g[JL_S_P_FUEL] = m->fuel_p_v.valid ? jl_max((m->fuel_p_v.value - s->fuel_p_zero_v) * s->fuel_p_bar_per_v, 0.0f) : 0.0f;
	g[JL_S_V_BATTERY] = or0(a->in.battery_v); g[JL_S_V_GENERATOR] = or0(a->in.bus_v); g[JL_S_V_CONTROL] = m->throttle_v.valid ? m->throttle_v.value : 0.1f * g[JL_S_THROTTLE];
	g[JL_S_V_PUMP] = m->pump_v; g[JL_S_I_SUPPLY] = or0(m->supply_i);
	g[JL_S_RPM_STARTER] = m->motor_rpm[0]; g[JL_S_I_STARTER] = m->motor_i[0]; g[JL_S_RPM_PUMP] = m->motor_rpm[1];
	g[JL_S_I_PUMP] = m->motor_i[1]; g[JL_S_RPM_SEPARATOR] = m->motor_rpm[2]; g[JL_S_I_SEPARATOR] = m->motor_i[2];
	a->fuel_ml += flow * dt / 60.0f;
	g[JL_S_FUEL_FLOW] = flow; g[JL_S_FUEL_USED] = a->fuel_ml;
	/* An estimate from the speed alone, not a measurement */
	g[JL_S_THRUST] = a->engine.mode == JC_RUN ? s->thrust_max * a->engine.air_fuel * n * n * n : 0.0f;
	if (a->engine.mode == JC_RUN) {
		a->run_s += dt;
		a->total_h += dt / 3600.0f;
	}
	g[JL_S_RUN_SECONDS] = a->run_s; g[JL_S_TOTAL_HOURS] = a->total_h; g[JL_S_STARTS] = a->starts;
	g[JL_S_VIB_TOTAL] = a->vibe.total_g; g[JL_S_VIB_1X] = a->vibe.shaft_mms; g[JL_S_VIB_2X] = a->vibe.twice_mms;
	g[JL_S_VIB_HALF] = a->vibe.half_mms; g[JL_S_VIB_HIGH] = a->vibe.high_g;
	g[JL_S_VIB_CONDITION] = a->vibe.ratio > 0.0f ? 100.0f * jl_min(1.0f / a->vibe.ratio, 1.0f) : 0.0f;
	g[JL_S_IO_OUT] = (float)((a->out.fuel_valve ? 1 : 0) | (a->out.igniter ? 2 : 0) | (a->out.converter ? 4 : 0));
	g[JL_S_IO_IN] = (float)m->io_in; g[JL_S_ERPM_MAX] = s->engine.max_rpm;
	g[JL_S_CMD_TEST] = (float)a->test;
	g[JL_S_I_CONVERTER] = or0(m->converter_i); g[JL_S_IO_TRIP] = (float)m->trips;
	if (a->last_switch == 0 || (int)s->cmd_source != ECU_SOURCE_PROTOCOL)
		g[JL_S_CMD_SWITCH] = a->engine.mode == JC_RUN || a->engine.mode == JC_START ? 3.0f : 1.0f;
}

static void watch(ecu_app *a)
{
	int i, p = phase(a);

	if (p != a->phase_told) {
		remember(a, -10 - p);
		if (p == JL_P_OFF) {
			(void)save_totals(a);
			ecu_apply(a);                    /* changes that had to wait */
		}
		if (a->engine.mode == JC_START && a->mode_told != JC_START) {
			a->starts += 1.0f;
			a->run_s = 0.0f;
		}
		a->phase_told = p;
		a->mode_told = a->engine.mode;
	}
	if (a->engine.faults != a->faults_told) {
		for (i = 0; i < 64; i++)
			if ((a->engine.faults & ~a->faults_told) >> i & 1u)
				remember(a, i);
		a->faults_told = a->engine.faults;
	}
}

void ecu_acceleration(ecu_app *a, const float (*g)[3], int n, float rpm)
{
	int i, k;
	for (i = 0; i < n; i++) {
		(void)jl_vibe_sample(&a->vibe, g[i], rpm);
		if (a->scope_left > 0 && a->scope_n < 80) {      /* raw values for the spectrum on the screen */
			for (k = 0; k < 3; k++)
				a->scope[3 * a->scope_n + k] = (int16_t)(jl_finite(g[i][k]) ? jl_clamp(g[i][k], -16.0f, 16.0f) * 2047.0f : 0.0f);
			a->scope_n++;
		}
	}
}

static jc_signal scaled(jc_signal s, float gain, float offset)
{
	s.value = s.value * gain + offset;
	return s;
}

/* Broken wire and short circuit give a temperature that no inlet has */
static jc_signal inlet(jc_signal ohm, const ecu_settings *s)
{
	jc_signal t = { 0.0f, false };

	if (ohm.valid && jl_finite(ohm.value)) {
		t.value = jl_rtd_celsius(ohm.value, s->rtd_r0, s->rtd_a, s->rtd_b) + s->inlet_offset;
		t.valid = t.value > -70.0f && t.value < 100.0f;
	}
	return t;
}

/* Why this test must not run now, or 0 */
const char *ecu_test_error(const ecu_app *a, int test)
{
	const jc_profile *p = &a->active.engine;

	if (test < ECU_TEST_IGNITER || test > ECU_TEST_LAST)
		return "unknown";
	if (a->io.test_lock && a->io.test_lock(a->io.ctx, test))
		return a->io.test_lock(a->io.ctx, test);
	if (a->engine.mode != JC_OFF)
		return "only with the engine off and standing still";
	if (test == ECU_TEST_CONVERTER)
		return 0;
	if (!a->engine.rpm_ok || a->engine.rpm > 0.005f * p->max_rpm)
		return "only with the engine off and standing still";
	if ((test == ECU_TEST_PUMP || test == ECU_TEST_SEPARATOR) && a->pending_error)
		return "the settings contain an error";      /* what is on the screen is not what would run */
	/* Fuel and sparks need a cold engine, the board alone needs no sensor */
	if (test <= ECU_TEST_SEPARATOR && !(a->engine.egt_ok && a->engine.egt < p->cool_done_egt))
		return "only with a cold engine and a good exhaust temperature sensor";
	return 0;
}

void ecu_step(ecu_app *a, const ecu_measure *m, uint32_t now_ms, ecu_drive *d)
{
	static const ecu_drive nothing;
	const ecu_settings *s = &a->active;
	float dt = (float)(uint32_t)(now_ms - a->now_ms) / 1000.0f;

	a->now_ms = now_ms;
	a->sig[JL_S_CMD_THROTTLE] = 100.0f * a->throttle;
	*d = nothing;

	a->in.rpm = m->rpm;
	a->in.egt = scaled(m->egt, s->egt_gain, s->egt_offset);
	a->in.battery_v = scaled(m->battery_v, s->battery_gain, 0.0f);
	a->in.bus_v = scaled(m->generator_v, s->generator_gain, 0.0f);
	a->in.separator_rpm = m->motor_rpm[2];
	a->in.oil_pressure = m->oil_pressure;
	a->in.starter_fault = m->motor_fault[0];
	a->in.pump_fault = m->motor_fault[1];
	a->in.separator_fault = m->motor_fault[2];
	a->in.air_pa = scaled(m->air_pa, 1.0f, s->air_offset_pa);
	a->in.air_c = inlet(m->r_inlet, s);                /* the pressure sensor only knows the temperature of the board */
	a->in.vibration = s->vibe_on > 0.5f ? (a->vibe.state >= JL_VIBE_TRIP_LEVEL ? 2 : (a->vibe.state != JL_VIBE_GOOD)) : 0;
	a->in.hold_rpm = a->in.fuel_offset = 0.0f;

	read_commands(a, m);
	ecu_tune_step(a, m, dt);
	jc_step(&a->engine, &a->in, now_ms, &a->out);

	d->fuel_valve = a->out.fuel_valve;
	d->igniter = a->out.igniter;
	d->converter = a->out.converter;
	d->motor_rpm[0] = a->out.starter_rpm;
	d->motor_rpm[2] = a->out.separator_rpm;
	if (a->out.fuel > 0.0f) {
		float x = 4.0f * jl_clamp(a->out.fuel, 0.0f, 1.0f);
		int k = x >= 3.0f ? 3 : (int)x;
		float y = s->pump_curve[k] + (x - (float)k) * (s->pump_curve[k + 1] - s->pump_curve[k]);
		d->motor_rpm[1] = y * s->pump_rpm_max;
	}

	/* Single parts, only with the engine off and while the page is open */
	if (a->test) {
		if (ecu_test_error(a, a->test) || (int32_t)(a->test_until - now_ms) <= 0 || now_ms - a->station_ms > 1000u) {
			a->test = ECU_TEST_NONE;
		} else {
			float v = jl_clamp(a->test_value, 0.0f, 1.0f);
			d->igniter = a->test == ECU_TEST_IGNITER;
			d->fuel_valve = a->test == ECU_TEST_VALVE;
			if (a->test == ECU_TEST_PUMP)    /* the valve stays closed */
				d->motor_rpm[1] = v * s->pump_rpm_max;
			if (a->test == ECU_TEST_SEPARATOR)
				d->motor_rpm[2] = v * s->motor[2].rpm_max;
			d->converter = a->test == ECU_TEST_CONVERTER && a->in.bus_v.valid && a->in.bus_v.value >= s->engine.gen_min_v &&
				a->in.bus_v.value <= s->engine.gen_trip_v;
			d->pass = a->test == ECU_TEST_PASS;
			d->gates = a->test >= ECU_TEST_GATES ? 1 + a->test - ECU_TEST_GATES : 0;
		}
	}
	if (a->tune.kind == ECU_TUNE_MOTOR && a->tune.state == ECU_TS_BUSY && a->engine.mode == JC_OFF)
		d->identify = 1 + a->tune.which;

	watch(a);
	publish(a, m, dt);
	step_protocols(a);
	ecu_link_step(a);
}

void ecu_init(ecu_app *a, const ecu_io *io)
{
	static const ecu_app empty;

	*a = empty;
	a->io = *io;
	load(a);
	a->edit.vibe.sample_hz = 8000.0f;
	a->edit.vibe.rpm_top = 1.05f * a->edit.engine.max_rpm;
	a->active = a->edit;
	jl_vibe_init(&a->vibe, &a->edit.vibe);
	jc_init(&a->engine, &a->active.engine);
	ecu_apply(a);
	if (a->pending_error) {                  /* nothing good is known: the engine core refuses to start */
		a->active = a->edit;
		jc_profile_changed(&a->engine);
	}
	load_baseline(a);
	a->telemetry_ms = 50;
	a->event_at = 0;
	a->unsaved = false;
	remember(a, -1);                         /* power on */
	a->phase_told = JL_P_OFF;
	a->send_hello = true;
}
