#include "jetcu_core.h"
#include "base/jl_math.h"

/* --------------------------------------------------------------- helpers */

static float clampf(float v, float low, float high)
{
	return v < low ? low : (v > high ? high : v);
}

/* A NaN fails both comparisons and becomes unusable, whatever the flag says. */
static bool usable(jc_signal s, float low, float high)
{
	return s.valid && s.value >= low && s.value <= high;
}

static bool passed(uint32_t since_ms, uint32_t now_ms, float seconds)
{
	return (float)(uint32_t)(now_ms - since_ms) >= seconds * 1000.0f;
}

/* True once the condition has held without a break for the given time. */
static bool held(jc_engine *e, int timer, bool condition, float seconds)
{
	if (!condition) {
		e->timer[timer] = 0;
		return false;
	}
	if (e->timer[timer] < 0x7FFFFFFFu)
		e->timer[timer] += e->dt_ms;
	return (float)e->timer[timer] >= seconds * 1000.0f;
}

static void note(jc_engine *e, jc_fault code)
{
	e->faults |= (uint64_t)1 << (unsigned)code;
}

bool jc_fault_seen(const jc_engine *e, jc_fault code)
{
	return code >= 0 && ((e->faults >> (unsigned)code) & 1u) != 0;
}

static void enter(jc_engine *e, jc_mode mode)
{
	int i;
	e->mode = mode;
	e->mode_ms = e->step_ms = e->now_ms;
	e->step = JC_STEP_OIL;
	e->starter_done = false;
	e->retreat = false;
	e->separator_up = false;
	e->fuel = 0.0f;
	for (i = 0; i < JC_T_COUNT; i++)
		if (i != JC_T_LINK && i != JC_T_RPM && i != JC_T_EGT)
			e->timer[i] = 0;
}

static void next_step(jc_engine *e, jc_start_step step)
{
	e->step = step;
	e->step_ms = e->now_ms;
}

/* Stops the engine. The fuel is off in the same step, see interlock(). */
static void trip(jc_engine *e, jc_fault code)
{
	note(e, code);
	if (e->trip == JC_FAULT_NONE)
		e->trip = code;
	if (code == JC_FAULT_STARTER_GENERATOR || code == JC_FAULT_OIL_PRESSURE || code == JC_FAULT_SEPARATOR)
		e->crank_ok = false;     /* no starter, or no oil for the bearings */
	if (e->mode != JC_COOL && e->mode != JC_OFF)
		enter(e, JC_COOL);
}

/* --------------------------------------------------------------- signals */

static void read_signals(jc_engine *e, const jc_inputs *in)
{
	const jc_profile *p = e->profile;
	bool ok = usable(in->rpm, 0.0f, p->overspeed_rpm * 2.0f);

	/* A signal that jumps faster than a rotor can is a lost or noisy signal. If
	 * it were believed, a drop to 0 would make the governor add fuel. */
	if (ok && e->rpm_seen) {
		float window = p->max_slew * (float)(uint32_t)(e->now_ms - e->rpm_ms) / 1000.0f + 0.01f * p->max_rpm;
		float change = in->rpm.value - e->rpm;
		ok = change <= window && change >= -window;
	}
	e->rpm_ok = ok;
	if (ok) {
		e->rpm = in->rpm.value;
		e->rpm_ms = e->now_ms;
		e->rpm_seen = true;
	}

	e->egt_ok = usable(in->egt, -80.0f, 1500.0f);
	if (e->egt_ok)
		e->egt = in->egt.value;

	/* Thin air needs less fuel. A lost sensor leaves the last factors in place. */
	if (p->air_gain > 0.0f && usable(in->air_pa, 25000.0f, 120000.0f)) {
		float theta = usable(in->air_c, -70.0f, 70.0f) ? (in->air_c.value + 273.15f) / 288.15f : 1.0f;
		float root = jl_sqrt(theta);
		e->air_fuel = 1.0f + p->air_gain * (in->air_pa.value / 101325.0f * root - 1.0f);
		e->air_speed = 1.0f + p->air_gain * (root - 1.0f);
	}
}

/* ------------------------------------------------------- speeds to avoid */

/* A wanted speed inside a band goes to one of its ends. The end only changes when
 * the wish moves clearly to the other side. */
static float outside_bands(jc_engine *e, float target, float throttle)
{
	const jc_profile *p = e->profile;
	int i;

	for (i = 0; i < JC_AVOID_BANDS; i++) {
		const jc_band *b = &p->avoid[i];
		float x;
		if (!(b->high > b->low) || b->high <= p->idle_rpm || b->low >= p->max_rpm)
			continue;
		if (e->retreat && target >= b->low && b->low > p->idle_rpm && e->rpm < b->high) {
			if (throttle > e->retreat_throttle - 0.03f && throttle < e->retreat_throttle + 0.03f)
				return b->low;       /* until the throttle is moved */
			e->retreat = false;
		}
		if (target <= b->low || target >= b->high) {
			e->above[i] = target >= b->high;
			continue;
		}
		x = (target - b->low) / (b->high - b->low);
		if (x > 0.6f)
			e->above[i] = true;
		else if (x < 0.4f)
			e->above[i] = false;
		if (b->low <= p->idle_rpm)
			e->above[i] = true;      /* the idle speed moves up */
		if (b->high >= p->max_rpm)
			e->above[i] = false;     /* and the maximum down */
		target = e->above[i] ? b->high : b->low;
	}
	return target;
}

static bool inside_band(const jc_profile *p, float rpm)
{
	int i;
	for (i = 0; i < JC_AVOID_BANDS; i++) {
		float edge = 0.1f * (p->avoid[i].high - p->avoid[i].low);
		if (rpm > p->avoid[i].low + edge && rpm < p->avoid[i].high - edge)
			return true;
	}
	return false;
}

/* --------------------------------------------------------------- governor */

static void fuel_range(const jc_profile *p, float rpm, float *low, float *high)
{
	const jc_fuel_point *f = p->fuel;
	int i;

	*low = f[0].min_fuel;
	*high = f[0].max_fuel;
	for (i = 1; i < JC_FUEL_POINTS; i++) {
		if (rpm >= f[i].rpm) {
			*low = f[i].min_fuel;
			*high = f[i].max_fuel;
		} else if (rpm > f[i - 1].rpm) {
			float x = (rpm - f[i - 1].rpm) / (f[i].rpm - f[i - 1].rpm);
			*low = f[i - 1].min_fuel + x * (f[i].min_fuel - f[i - 1].min_fuel);
			*high = f[i - 1].max_fuel + x * (f[i].max_fuel - f[i - 1].max_fuel);
		}
	}
}

static void governor_start(jc_engine *e, float fuel, float egt_limit)
{
	const jc_profile *p = e->profile;
	e->fuel = fuel;
	e->setpoint = e->rpm;
	e->speed_i = fuel;
	e->egt_i = fuel - p->kp_egt * (egt_limit - e->egt) / p->egt_trip;
}

/* Two PI controllers, for speed and for temperature. The one that wants less fuel
 * wins. The integral of the other follows the fuel that is really given, within
 * about TRACK_S, so neither can wind up. */
#define TRACK_S 0.5f

static void governor(jc_engine *e, float target, float up, float down, float egt_limit)
{
	const jc_profile *p = e->profile;
	float dt = (float)e->dt_ms / 1000.0f;
	float speed_error, egt_error, by_speed, by_egt, low, high;

	if (!e->rpm_ok || !e->egt_ok)     /* hold until the signal is back or trips */
		return;

	if (e->setpoint < target)
		e->setpoint = clampf(e->setpoint + up * dt, e->setpoint, target);
	else
		e->setpoint = clampf(e->setpoint - down * dt, target, e->setpoint);
	e->setpoint = clampf(e->setpoint, e->rpm - p->setpoint_lead, e->rpm + p->setpoint_lead);

	speed_error = (e->setpoint - e->rpm) / p->max_rpm;
	egt_error = (egt_limit - e->egt) / p->egt_trip;
	by_speed = e->speed_i + p->kp_speed * speed_error;
	by_egt = e->egt_i + p->kp_egt * egt_error;

	fuel_range(p, e->rpm / e->air_speed, &low, &high);
	low = clampf(low * e->air_fuel, 0.0f, 1.0f);
	high = clampf(high * e->air_fuel, 0.0f, 1.0f);
	e->fuel = clampf(by_speed < by_egt ? by_speed : by_egt, low, high);
	e->speed_i += dt * (p->ki_speed * speed_error + (e->fuel - by_speed) / TRACK_S);
	e->egt_i += dt * (p->ki_egt * egt_error + (e->fuel - by_egt) / TRACK_S);
}

/* ------------------------------------------------------------- protection */

static bool burning(const jc_engine *e)
{
	return e->mode == JC_RUN || (e->mode == JC_START && e->step >= JC_STEP_ACCEL);
}

/* Checks that apply whenever the rotor is driven. Returns false after a trip. */
static bool protect(jc_engine *e, const jc_inputs *in)
{
	const jc_profile *p = e->profile;
	bool fueled = e->mode == JC_RUN || (e->mode == JC_START && e->step >= JC_STEP_LIGHT);
	bool oil_needed = e->mode == JC_RUN || (e->mode == JC_START && e->step > JC_STEP_OIL);
	jc_fault f = JC_FAULT_NONE;

	if (in->vibration >= 1 && p->vibration_action != JC_VIBE_IGNORE)
		note(e, JC_FAULT_VIBRATION_WARNING);

	/* Every timer is updated in every step, so none is skipped by an earlier one. */
	bool overspeed = held(e, JC_T_OVERSPEED, e->rpm_ok && e->rpm > p->overspeed_rpm, p->overspeed_s);
	bool overtemp = held(e, JC_T_OVERTEMP, e->egt_ok && e->egt > p->egt_trip, p->egt_trip_s);
	bool rpm_lost = held(e, JC_T_RPM, !e->rpm_ok, p->signal_loss_s);
	bool egt_lost = held(e, JC_T_EGT, !e->egt_ok, p->signal_loss_s);
	bool no_oil = p->has_oil_switch && held(e, JC_T_OIL, oil_needed && !in->oil_pressure, p->oil_loss_s);
	bool no_separator = p->has_separator &&
		held(e, JC_T_SEPARATOR, oil_needed && !(in->separator_rpm >= 0.8f * p->separator_rpm), p->oil_loss_s);
	bool underspeed = held(e, JC_T_UNDERSPEED, e->mode == JC_RUN && e->rpm_ok && e->rpm < p->underspeed_rpm,
		p->underspeed_s);
	bool flameout = held(e, JC_T_FLAMEOUT, burning(e) && e->egt_ok && e->egt < p->flameout_egt, p->flameout_s);
	bool overvoltage = p->has_generator &&
		held(e, JC_T_GENERATOR, in->bus_v.valid && !(in->bus_v.value <= p->gen_trip_v), p->gen_trip_s);

	if (e->dt_ms > JC_MAX_STEP_MS)
		f = JC_FAULT_LOOP_STALL;
	else if (overspeed)
		f = JC_FAULT_OVERSPEED;
	else if (rpm_lost)
		f = JC_FAULT_SPEED_SIGNAL;
	else if (overtemp)
		f = JC_FAULT_OVERTEMP;
	else if (egt_lost && e->mode != JC_DRY_CRANK)
		f = JC_FAULT_EGT_SIGNAL;
	else if (no_oil)
		f = JC_FAULT_OIL_PRESSURE;
	else if (no_separator || (p->has_separator && in->separator_fault))
		f = JC_FAULT_SEPARATOR;
	else if (in->pump_fault && fueled)
		f = JC_FAULT_FUEL_PUMP;
	else if (overvoltage)
		f = JC_FAULT_STARTER_GENERATOR;
	else if (in->starter_fault && (e->mode == JC_DRY_CRANK || (e->mode == JC_START && !e->starter_done)))
		f = JC_FAULT_STARTER_GENERATOR;
	else if (underspeed || flameout)
		f = JC_FAULT_UNDERSPEED;
	else if (in->vibration >= 2 && p->vibration_action == JC_VIBE_STOP)
		f = JC_FAULT_VIBRATION;      /* its hold time has passed in the vibration analysis */

	if (f == JC_FAULT_NONE)
		return true;
	trip(e, f);
	return false;
}

/* ------------------------------------------------------------------ modes */

jc_start_block jc_can_start(const jc_engine *e, const jc_inputs *in)
{
	const jc_profile *p = e->profile;

	if (e->profile_error)
		return JC_BLOCK_PROFILE;
	if (!p->confirmed)
		return JC_BLOCK_UNCONFIRMED;
	if (e->mode != JC_OFF)
		return JC_BLOCK_MODE;
	if (e->trip != JC_FAULT_NONE)
		return JC_BLOCK_FAULT;
	if (!e->rpm_ok)
		return JC_BLOCK_SPEED_SIGNAL;
	if (!e->egt_ok)
		return JC_BLOCK_EGT_SIGNAL;
	if (e->egt > p->cool_done_egt)
		return JC_BLOCK_HOT;
	if (e->rpm >= p->starter_cutoff_rpm)
		return JC_BLOCK_SPEED;
	if (!(in->battery_v.valid && in->battery_v.value >= p->start_battery_min_v))
		return JC_BLOCK_BATTERY;
	if (in->starter_fault || in->pump_fault || (p->has_separator && in->separator_fault))
		return JC_BLOCK_DRIVE;
	return JC_READY;
}

static void step_start(jc_engine *e, const jc_inputs *in, jc_outputs *out)
{
	const jc_profile *p = e->profile;
	bool separator_ready = !p->has_separator || in->separator_rpm >= 0.95f * p->separator_rpm;
	/* Less air means less power for the acceleration, so take more time for it. */
	float ramp, up = p->start_accel * e->air_fuel, idle = outside_bands(e, p->idle_rpm, 0.0f);

	out->separator_rpm = p->has_separator ? p->separator_rpm : 0.0f;

	switch (e->step) {
	case JC_STEP_OIL:
		if (separator_ready && !e->separator_up) {
			e->separator_up = true;
			e->step_ms = e->now_ms;
		}
		if (!e->separator_up) {
			if (passed(e->step_ms, e->now_ms, p->separator_timeout_s))
				trip(e, JC_FAULT_SEPARATOR);
		} else if (!p->has_oil_switch || in->oil_pressure) {
			next_step(e, JC_STEP_CRANK);
		} else if (passed(e->step_ms, e->now_ms, p->oil_timeout_s)) {
			trip(e, JC_FAULT_OIL_PRESSURE);
		}
		break;

	case JC_STEP_CRANK:
		out->starter_rpm = p->crank_rpm;
		if (e->rpm_ok && e->rpm >= 0.95f * p->crank_rpm) {
			e->light_base_egt = e->egt;
			next_step(e, JC_STEP_LIGHT);
		} else if (passed(e->step_ms, e->now_ms, p->crank_timeout_s)) {
			trip(e, JC_FAULT_STARTER_GENERATOR);
		}
		break;

	case JC_STEP_LIGHT:
		out->starter_rpm = p->crank_rpm;
		out->igniter = true;
		if (!passed(e->step_ms, e->now_ms, p->preheat_s)) {
			e->fuel = 0.0f;              /* only heat, no fuel yet */
			e->light_base_egt = e->egt;
			break;
		}
		e->unburned_fuel = true;
		e->fuel = clampf(p->light_fuel * e->air_fuel, 0.0f, 1.0f);
		/* The rise is needed too: a warm engine is not a burning engine. */
		if (e->egt_ok && e->egt >= p->light_egt && e->egt - e->light_base_egt >= p->light_rise) {
			e->unburned_fuel = false;
			governor_start(e, e->fuel, p->egt_limit_start);
			next_step(e, JC_STEP_ACCEL);
		} else if (passed(e->step_ms, e->now_ms, p->preheat_s + p->light_timeout_s)) {
			trip(e, JC_FAULT_START_TIMEOUT);
		}
		break;

	case JC_STEP_ACCEL:
		if (e->rpm_ok && e->rpm >= p->starter_cutoff_rpm)
			e->starter_done = true;     /* stays off for the rest of this start */
		if (!e->starter_done) {
			ramp = p->crank_rpm + up * (float)(uint32_t)(e->now_ms - e->step_ms) / 1000.0f;
			out->starter_rpm = clampf(ramp, p->crank_rpm, 1.05f * p->starter_cutoff_rpm);
		}
		governor(e, idle, up, p->decel, p->egt_limit_start);
		if (e->rpm_ok && e->rpm >= 0.98f * p->idle_rpm) {
			if (p->has_generator)
				next_step(e, JC_STEP_GENERATOR);
			else
				e->mode = JC_RUN;
		} else if (passed(e->step_ms, e->now_ms, p->start_timeout_s / clampf(e->air_fuel, 0.4f, 1.0f))) {
			trip(e, JC_FAULT_START_TIMEOUT);
		}
		break;

	case JC_STEP_GENERATOR:
		governor(e, idle, up, p->decel, p->egt_limit_run);
		if (in->bus_v.valid && in->bus_v.value >= p->gen_min_v && in->bus_v.value <= p->gen_idle_max_v)
			e->mode = JC_RUN;
		else if (passed(e->step_ms, e->now_ms, p->gen_timeout_s))
			trip(e, JC_FAULT_STARTER_GENERATOR);
		break;
	}
}

static void step_run(jc_engine *e, const jc_inputs *in, jc_outputs *out)
{
	const jc_profile *p = e->profile;
	float throttle = in->throttle >= 0.0f ? clampf(in->throttle, 0.0f, 1.0f) : 0.0f;   /* NaN: idle */
	float offset = 0.0f;
	bool hold;

	if (held(e, JC_T_LINK, !in->link_ok, p->link_timeout_s)) {
		note(e, JC_FAULT_LINK_LOST);
		throttle = 0.0f;
	}
	if (in->vibration >= 2 && p->vibration_action == JC_VIBE_IDLE)
		throttle = 0.0f;
	out->separator_rpm = p->has_separator ? p->separator_rpm : 0.0f;

	hold = in->link_ok && in->hold_rpm >= p->idle_rpm && in->hold_rpm <= p->max_rpm && in->vibration < 2;
	if (hold) {                      /* a survey has to look into the bands as well */
		e->target = in->hold_rpm;
		e->timer[JC_T_BAND] = 0;
	} else {
		if (p->avoid_dwell_s > 0.0f && held(e, JC_T_BAND, inside_band(p, e->rpm), p->avoid_dwell_s) && !e->retreat) {
			e->retreat = true;           /* the temperature limit or the load keeps it in there */
			e->retreat_throttle = throttle;
			note(e, JC_FAULT_AVOID_BAND);
		}
		e->target = outside_bands(e, p->idle_rpm + throttle * (p->max_rpm - p->idle_rpm), throttle);
	}
	governor(e, e->target, p->accel, p->decel, p->egt_limit_run);
	if (hold)
		offset = in->fuel_offset >= -0.05f && in->fuel_offset <= 0.05f ? in->fuel_offset : 0.0f;
	if (offset != 0.0f && e->rpm_ok && e->egt_ok && e->egt < p->egt_limit_run) {
		float low, high;
		fuel_range(p, e->rpm / e->air_speed, &low, &high);
		e->fuel = clampf(e->fuel + offset, low * e->air_fuel, clampf(high * e->air_fuel, 0.0f, 1.0f));
	}
	out->converter = p->has_generator && in->bus_v.valid && in->bus_v.value >= p->gen_min_v &&
		in->bus_v.value <= p->gen_trip_v;
}

static void step_cool(jc_engine *e, const jc_inputs *in, jc_outputs *out)
{
	const jc_profile *p = e->profile;
	bool purged = !e->unburned_fuel || passed(e->mode_ms, e->now_ms, p->purge_s);
	bool cold = e->egt_ok && e->egt <= p->cool_done_egt;
	bool slow = e->rpm_ok && e->rpm <= 1.25f * p->cool_rpm;

	if (in->starter_fault)
		e->crank_ok = false;
	out->separator_rpm = p->has_separator && !in->separator_fault ? p->separator_rpm : 0.0f;
	/* The starter is only connected once the rotor has slowed down by itself. */
	if (e->crank_ok && e->rpm_ok && e->rpm < 1.1f * p->cool_rpm)
		out->starter_rpm = p->cool_rpm;

	if ((purged && cold && slow) || passed(e->mode_ms, e->now_ms, p->cool_max_s)) {
		e->unburned_fuel = false;
		enter(e, JC_OFF);
	}
}

static void step_dry_crank(jc_engine *e, jc_outputs *out)
{
	const jc_profile *p = e->profile;

	out->separator_rpm = p->has_separator ? p->separator_rpm : 0.0f;
	out->starter_rpm = p->dry_crank_rpm;
	if (passed(e->mode_ms, e->now_ms, p->dry_crank_s))
		enter(e, JC_OFF);
}

static void handle_command(jc_engine *e, const jc_inputs *in)
{
	bool changed = in->command != e->last_command;

	e->last_command = in->command;
	if (in->command == JC_CMD_STOP) {
		if (e->mode == JC_START || e->mode == JC_RUN)
			enter(e, JC_COOL);
		else if (e->mode == JC_DRY_CRANK)
			enter(e, JC_OFF);
		else if (e->mode == JC_OFF && changed) {
			e->faults = 0;
			e->trip = JC_FAULT_NONE;
			if (e->profile_error)
				note(e, JC_FAULT_PROFILE);
		}
		return;
	}
	if (!changed || in->command == JC_CMD_NONE)
		return;

	switch (in->command) {
	case JC_CMD_START:
		e->start_block = jc_can_start(e, in);
		if (e->start_block == JC_READY) {
			e->crank_ok = true;
			e->unburned_fuel = false;
			enter(e, JC_START);
			return;
		}
		break;
	case JC_CMD_COOL:
		if (e->mode == JC_OFF && !e->profile_error) {
			e->crank_ok = !in->starter_fault;
			enter(e, JC_COOL);
			return;
		}
		break;
	case JC_CMD_DRY_CRANK:
		if (e->mode == JC_OFF && !e->profile_error && e->rpm_ok && !in->starter_fault &&
		    e->trip == JC_FAULT_NONE && e->rpm < e->profile->starter_cutoff_rpm) {
			e->crank_ok = true;
			enter(e, JC_DRY_CRANK);
			return;
		}
		break;
	default:
		break;
	}
	note(e, JC_FAULT_COMMAND_REJECTED);
}

/* The only place that switches fuel and igniter on. Whatever the code above
 * does, they stay off outside of the two modes that burn fuel. */
static void interlock(const jc_engine *e, jc_outputs *out)
{
	bool allowed = !e->profile_error && e->profile->confirmed && e->trip == JC_FAULT_NONE &&
		(e->mode == JC_RUN || (e->mode == JC_START && e->step >= JC_STEP_LIGHT));

	/* The valve stays closed while the igniter preheats. */
	out->fuel_valve = allowed && (e->fuel > 0.0f || e->mode == JC_RUN || e->step != JC_STEP_LIGHT);
	out->fuel = allowed && e->fuel > 0.0f ? clampf(e->fuel, 0.0f, 1.0f) : 0.0f;
	if (!allowed)
		out->igniter = false;
	if (e->mode == JC_OFF) {
		out->starter_rpm = out->separator_rpm = 0.0f;
		out->converter = false;
	}
}

/* ----------------------------------------------------------------- public */

void jc_init(jc_engine *e, const jc_profile *profile)
{
	static const jc_engine empty;
	*e = empty;
	e->profile = profile;
	e->air_fuel = e->air_speed = 1.0f;
	e->profile_error = jc_profile_error(profile);
	e->trip = JC_FAULT_NONE;
	if (e->profile_error)
		note(e, JC_FAULT_PROFILE);
}

void jc_profile_changed(jc_engine *e)
{
	e->profile_error = jc_profile_error(e->profile);
	if (e->profile->air_gain <= 0.0f)
		e->air_fuel = e->air_speed = 1.0f;
	if (e->profile_error)
		note(e, JC_FAULT_PROFILE);
	else
		e->faults &= ~((uint64_t)1 << JC_FAULT_PROFILE);
}

void jc_step(jc_engine *e, const jc_inputs *in, uint32_t now_ms, jc_outputs *out)
{
	static const jc_outputs off;
	jc_mode before;

	*out = off;
	e->dt_ms = e->running_clock ? now_ms - e->now_ms : 0;
	e->now_ms = now_ms;
	if (e->profile_error)
		return;
	read_signals(e, in);

	if (!e->running_clock) {
		/* A START that is already there at power-up must not start the engine. */
		e->running_clock = true;
		e->last_command = in->command;
		return;
	}

	handle_command(e, in);
	if (e->mode == JC_START || e->mode == JC_RUN || e->mode == JC_DRY_CRANK)
		(void)protect(e, in);

	before = e->mode;
	switch (e->mode) {
	case JC_START: step_start(e, in, out); break;
	case JC_RUN: step_run(e, in, out); break;
	case JC_COOL: step_cool(e, in, out); break;
	case JC_DRY_CRANK: step_dry_crank(e, out); break;
	case JC_OFF: break;
	}
	if (before != e->mode && e->mode == JC_COOL)
		*out = off;                  /* tripped inside the step: nothing stays on */
	interlock(e, out);
}

uint8_t jc_fault_frame(jc_fault code, uint8_t node, uint8_t message_code, uint8_t data[8])
{
	uint16_t value = code >= 0 ? (uint16_t)code : 0u;
	int i;

	for (i = 0; i < 8; i++)
		data[i] = 0;
	data[0] = node;
	data[1] = 7;                         /* USHORT */
	data[2] = 0;                         /* service code */
	data[3] = message_code;
	data[4] = (uint8_t)(value >> 8);     /* most significant byte first */
	data[5] = (uint8_t)(value & 0xFFu);
	return 6;
}
