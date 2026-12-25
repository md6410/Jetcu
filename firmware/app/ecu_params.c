#include "ecu_app.h"

/* The names of one block of settings per motor */
#define F(field_) offsetof(ecu_settings, field_)
#include <stddef.h>

typedef struct { const char *key, *unit, *choices; size_t at; float standard, min, max; uint8_t type, flags; } entry;

#define NUM(key, unit, field, std, lo, hi, flags) { key, unit, 0, F(field), std, lo, hi, JL_PT_FLOAT, flags }
#define INT(key, unit, field, std, lo, hi, flags) { key, unit, 0, F(field), std, lo, hi, JL_PT_INT, flags }
#define YES(key, field, std, flags) { key, "", 0, F(field), std, 0, 1, JL_PT_BOOL, flags }
#define ONE(key, choices, n, field, std, flags) { key, "", choices, F(field), std, 0, (n) - 1, JL_PT_CHOICE, flags }
#define S JL_PF_STOPPED
#define A JL_PF_ADVANCED
#define D JL_PF_DANGER

#define FUEL(n, rpm_, low_, high_) \
	NUM("fuel.rpm_" #n, "rpm", engine.fuel[n].rpm, rpm_, 0, 300000, S), \
	NUM("fuel.min_" #n, "1", engine.fuel[n].min_fuel, low_, 0, 1, S), \
	NUM("fuel.max_" #n, "1", engine.fuel[n].max_fuel, high_, 0, 1, S)
#define BAND(n) \
	NUM("avoid.low_" #n, "rpm", engine.avoid[n].low, 0, 0, 300000, 0), \
	NUM("avoid.high_" #n, "rpm", engine.avoid[n].high, 0, 0, 300000, 0)

/* Pump and separator: the resistors on board V7 choose the currents (FOC) or the voltages (ESC) */
#define MOTOR(m, name, modes, mode_count, sixstep, pp, r_, l_, flux_, j_, imax, ibr, itrip, vmax, rpm_, istart, oacc, orpm, acc, pwm) \
	ONE(name ".mode", modes, mode_count, motor[m].mode, sixstep, S), \
	INT(name ".pole_pairs", "", motor[m].pole_pairs, pp, 1, 50, S), \
	NUM(name ".r", "ohm", motor[m].r, r_, 0, 10, S), \
	NUM(name ".ld", "H", motor[m].ld, l_, 0, 0.1f, S), \
	NUM(name ".lq", "H", motor[m].lq, l_, 0, 0.1f, S), \
	NUM(name ".flux", "Vs", motor[m].flux, flux_, 0, 1, S), \
	NUM(name ".j", "kgm2", motor[m].j, j_, 0, 1, S | A), \
	YES(name ".reverse", motor[m].reverse, 0, S), \
	NUM(name ".i_max", "A", motor[m].i_max, imax, 0.1f, 80, S), \
	NUM(name ".i_brake", "A", motor[m].i_brake, ibr, 0, 80, S), \
	NUM(name ".i_trip", "A", motor[m].i_trip, itrip, 0.1f, 80, S), \
	NUM(name ".i_ground_trip", "A", motor[m].i_ground_trip, 0, 0, 80, S | A), \
	NUM(name ".i_cont", "A", motor[m].i_cont, 0, 0, 80, S), \
	NUM(name ".i_cont_s", "s", motor[m].i_cont_s, 0, 0, 1000, S), \
	NUM(name ".ibus_max", "A", motor[m].ibus_max, 0, 0, 80, S), \
	NUM(name ".ifw_max", "A", motor[m].ifw_max, 0, 0, 80, S | A), \
	NUM(name ".v_min", "V", motor[m].v_min, 9, 5, 100, S), \
	NUM(name ".v_max", "V", motor[m].v_max, vmax, 6, 130, S), \
	NUM(name ".v_brake", "V", motor[m].v_brake, 0, 0, 130, S | A), \
	NUM(name ".duty_max", "1", motor[m].duty_max, 0.94f, 0.1f, 0.96f, S | A), \
	NUM(name ".rpm_max", "rpm", motor[m].rpm_max, rpm_, 100, 200000, S), \
	NUM(name ".align_s", "s", motor[m].align_s, 0.2f, 0, 5, S), \
	NUM(name ".i_start", "A", motor[m].i_start, istart, 0.1f, 80, S), \
	NUM(name ".open_accel", "rpm/s", motor[m].open_accel, oacc, 10, 1000000, S), \
	NUM(name ".open_rpm", "rpm", motor[m].open_rpm, orpm, 10, 50000, S), \
	NUM(name ".open_max_s", "s", motor[m].open_max_s, 0.5f, 0.01f, 20, S | A), \
	YES(name ".catch", motor[m].catch_spinning, 1, S), \
	INT(name ".retries", "", motor[m].retries, 3, 0, 20, S), \
	NUM(name ".accel", "rpm/s", motor[m].accel, acc, 10, 1000000, S), \
	NUM(name ".decel", "rpm/s", motor[m].decel, acc, 10, 1000000, S), \
	NUM(name ".current_bw", "Hz", motor[m].current_bw, 0, 0, 5000, S | A), \
	NUM(name ".speed_bw", "Hz", motor[m].speed_bw, 10, 0.1f, 200, S | A), \
	NUM(name ".speed_kp", "A/rpm", motor[m].speed_kp, 0, 0, 10, S | A), \
	NUM(name ".speed_ki", "A/rpm/s", motor[m].speed_ki, 0, 0, 100, S | A), \
	NUM(name ".observer", "", motor[m].observer_gain, 1, 0.1f, 10, S | A), \
	ONE(name ".pwm_mode", "Automatic|Continuous|Clamped", 3, motor[m].pwm_mode, 0, S | A), \
	YES(name ".mtpa", motor[m].mtpa, 1, S | A), \
	NUM(name ".advance_deg", "deg", motor[m].advance_deg, 5, 0, 25, S | A), \
	NUM(name ".start_duty", "1", motor[m].start_duty, 0.1f, 0.01f, 0.5f, S | A), \
	NUM(name ".ident_i", "A", motor[m].ident_i, istart, 0.1f, 80, S), \
	NUM(name ".ident_rpm", "rpm", motor[m].ident_rpm, orpm * 2, 0, 50000, S), \
	NUM(name ".pwm_khz", "kHz", motor_pwm_khz[m], pwm, 10, 80, S | A | JL_PF_RESTART), \
	NUM(name ".dead_ns", "ns", motor_dead_ns[m], 200, 50, 2000, S | A | JL_PF_RESTART)

/* The standard is an example that suits the simulator, not a real engine. */
static const entry table[] = {
	YES("engine.confirmed", confirmed, 0, S | D),
	NUM("engine.idle_rpm", "rpm", engine.idle_rpm, 45000, 500, 300000, S),
	NUM("engine.max_rpm", "rpm", engine.max_rpm, 150000, 1000, 300000, S),
	NUM("engine.overspeed_rpm", "rpm", engine.overspeed_rpm, 155000, 1000, 320000, S | D),
	NUM("engine.overspeed_s", "s", engine.overspeed_s, 0.05f, 0.01f, 0.1f, S | A),
	NUM("engine.underspeed_rpm", "rpm", engine.underspeed_rpm, 37000, 100, 300000, S),
	NUM("engine.underspeed_s", "s", engine.underspeed_s, 1, 0.05f, 10, S | A),
	NUM("engine.accel", "rpm/s", engine.accel, 20000, 100, 500000, 0),
	NUM("engine.decel", "rpm/s", engine.decel, 20000, 100, 500000, 0),
	NUM("engine.max_slew", "rpm/s", engine.max_slew, 150000, 1000, 5000000, S | A),
	NUM("engine.signal_loss_s", "s", engine.signal_loss_s, 0.2f, 0.02f, 0.5f, S | A),
	NUM("engine.thrust_max", "N", thrust_max, 0, 0, 5000, 0),
	YES("engine.has_separator", has_separator, 0, S),
	YES("engine.has_oil_switch", has_oil_switch, 0, S),
	YES("engine.has_generator", has_generator, 0, S),

	NUM("temp.limit_start", "C", engine.egt_limit_start, 750, 100, 1300, S | D),
	NUM("temp.limit_run", "C", engine.egt_limit_run, 760, 100, 1300, S | D),
	NUM("temp.trip", "C", engine.egt_trip, 850, 150, 1400, S | D),
	NUM("temp.trip_s", "s", engine.egt_trip_s, 0.5f, 0.05f, 2, S | A),
	NUM("temp.flameout", "C", engine.flameout_egt, 120, 20, 800, S),
	NUM("temp.flameout_s", "s", engine.flameout_s, 1, 0.1f, 10, S | A),

	NUM("start.crank_rpm", "rpm", engine.crank_rpm, 9000, 100, 100000, S),
	NUM("start.crank_timeout_s", "s", engine.crank_timeout_s, 8, 1, 120, S),
	NUM("start.preheat_s", "s", engine.preheat_s, 0, 0, 60, S),
	NUM("start.light_fuel", "1", engine.light_fuel, 0.10f, 0.001f, 1, S),
	NUM("start.light_egt", "C", engine.light_egt, 150, 30, 800, S),
	NUM("start.light_rise", "C", engine.light_rise, 60, 5, 500, S),
	NUM("start.light_timeout_s", "s", engine.light_timeout_s, 12, 1, 120, S),
	NUM("start.accel", "rpm/s", engine.start_accel, 5000, 50, 200000, S),
	NUM("start.starter_cutoff_rpm", "rpm", engine.starter_cutoff_rpm, 32000, 200, 200000, S),
	NUM("start.timeout_s", "s", engine.start_timeout_s, 30, 2, 300, S),
	NUM("start.battery_min_v", "V", engine.start_battery_min_v, 9, 1, 100, S),
	NUM("start.separator_rpm", "rpm", engine.separator_rpm, 20000, 0, 200000, S),
	NUM("start.separator_timeout_s", "s", engine.separator_timeout_s, 5, 0, 60, S | A),
	NUM("start.oil_timeout_s", "s", engine.oil_timeout_s, 3, 0, 60, S),
	NUM("start.oil_loss_s", "s", engine.oil_loss_s, 0.5f, 0, 10, S),

	NUM("stop.cool_rpm", "rpm", engine.cool_rpm, 5000, 50, 100000, S),
	NUM("stop.cool_done", "C", engine.cool_done_egt, 100, 20, 500, S),
	NUM("stop.cool_max_s", "s", engine.cool_max_s, 60, 1, 1000, S),
	NUM("stop.purge_s", "s", engine.purge_s, 8, 0.5f, 100, S),
	NUM("stop.crank_rpm", "rpm", engine.dry_crank_rpm, 9000, 50, 100000, S),
	NUM("stop.crank_s", "s", engine.dry_crank_s, 10, 1, 120, S),

	NUM("governor.kp_speed", "", engine.kp_speed, 2, 0.01f, 50, 0),
	NUM("governor.ki_speed", "1/s", engine.ki_speed, 1.5f, 0.01f, 100, 0),
	NUM("governor.kp_temp", "", engine.kp_egt, 1, 0.01f, 50, A),
	NUM("governor.ki_temp", "1/s", engine.ki_egt, 1, 0.01f, 100, A),
	NUM("governor.lead", "rpm", engine.setpoint_lead, 6000, 50, 100000, A),
	FUEL(0, 0, 0.05f, 0.20f), FUEL(1, 15000, 0.05f, 0.22f), FUEL(2, 35000, 0.06f, 0.28f),
	FUEL(3, 75000, 0.14f, 0.42f), FUEL(4, 112500, 0.28f, 0.70f), FUEL(5, 150000, 0.45f, 0.95f),
	NUM("air.gain", "1", engine.air_gain, 1, 0, 1, S),
	NUM("air.offset", "Pa", air_offset_pa, 0, -5000, 5000, A),

	BAND(0), BAND(1), BAND(2), BAND(3),
	NUM("avoid.dwell_s", "s", engine.avoid_dwell_s, 4, 0, 60, 0),
	YES("vibration.on", vibe_on, 1, 0),
	ONE("vibration.action", "Ignore|Warn|Go to idle|Stop the engine", 4, vibration_action, 1, 0),
	NUM("vibration.warn", "mm/s", vibe.warn_mms, 15, 0, 1000, 0),
	NUM("vibration.trip", "mm/s", vibe.trip_mms, 40, 0, 1000, 0),
	NUM("vibration.warn_ratio", "x", vibe.warn_ratio, 2.5f, 0, 100, 0),
	NUM("vibration.trip_ratio", "x", vibe.trip_ratio, 6, 0, 100, 0),
	NUM("vibration.jump_ratio", "x", vibe.jump_ratio, 2.5f, 0, 100, 0),
	NUM("vibration.hold_s", "s", vibe.hold_s, 1, 0.1f, 20, 0),
	NUM("vibration.floor", "mm/s", vibe.floor_mms, 1, 0.01f, 100, A),
	NUM("vibration.floor_high", "g", vibe.floor_g, 0.3f, 0.01f, 10, A),
	NUM("vibration.band_ratio", "x", vibe.band_ratio, 1.8f, 1.1f, 20, A),
	NUM("vibration.band_min", "mm/s", vibe.band_min_mms, 3, 0.1f, 200, A),
	NUM("vibration.band_margin", "1", vibe.band_margin, 0.01f, 0, 0.1f, A),

	MOTOR(0, "starter", "FOC|Six-step (ESC)|FOC, ESC if it fails", 3, 2, 1, 0.05f, 30e-6f, 0.002f, 2e-5f, 40, 0, 60, 60, 40000, 25, 5000, 2000, 20000, 20),
	MOTOR(1, "pump", "FOC|Six-step (ESC)", 2, 0, 4, 0.05f, 30e-6f, 0.001f, 1e-6f, 15, 5, 30, 33, 30000, 8, 20000, 2500, 100000, 40),
	NUM("pump.curve_0", "1", pump_curve[0], 0, 0, 1, S), NUM("pump.curve_25", "1", pump_curve[1], 0.25f, 0, 1, S),
	NUM("pump.curve_50", "1", pump_curve[2], 0.5f, 0, 1, S), NUM("pump.curve_75", "1", pump_curve[3], 0.75f, 0, 1, S),
	NUM("pump.curve_100", "1", pump_curve[4], 1, 0, 1, S),
	NUM("pump.full_rpm", "rpm", pump_rpm_max, 25000, 100, 200000, S),
	NUM("pump.full_flow", "ml/min", pump_ml_min, 600, 0, 20000, 0),
	MOTOR(2, "separator", "FOC|Six-step (ESC)", 2, 0, 4, 0.05f, 30e-6f, 0.001f, 2e-6f, 15, 5, 30, 33, 30000, 8, 20000, 2500, 50000, 40),

	NUM("power.out_v", "V", out_v, 28, 5, 60, S), NUM("power.out_i_max", "A", out_i_max, 25, 0.5f, 40, S),
	YES("power.rectifier", rectifier, 1, S),
	NUM("power.gen_min_v", "V", engine.gen_min_v, 40, 1, 150, S), NUM("power.gen_idle_max_v", "V", engine.gen_idle_max_v, 70, 1, 150, S),
	NUM("power.gen_trip_v", "V", engine.gen_trip_v, 95, 1, 120, S | D), NUM("power.gen_trip_s", "s", engine.gen_trip_s, 0.1f, 0.01f, 5, S | A),
	NUM("power.gen_timeout_s", "s", engine.gen_timeout_s, 3, 0.1f, 60, S | A),

	NUM("sensor.rpm_pulses", "", rpm_pulses, 1, 0.1f, 100, S), NUM("sensor.rpm_filter_ms", "ms", rpm_filter_ms, 5, 0, 200, S | A),
	NUM("sensor.egt_offset", "C", egt_offset, 0, -100, 100, S), NUM("sensor.egt_gain", "", egt_gain, 1, 0.5f, 2, S | A),
	NUM("sensor.battery_gain", "", battery_gain, 1, 0.8f, 1.2f, S), NUM("sensor.generator_gain", "", generator_gain, 1, 0.8f, 1.2f, S),
	NUM("sensor.rtd_r0", "ohm", rtd_r0, 100, 10, 800, S), NUM("sensor.rtd_a", "1/K", rtd_a, 3.9083e-3f, 1e-3f, 1e-2f, S),
	NUM("sensor.rtd_b", "1/K2", rtd_b, -5.775e-7f, -5e-6f, 5e-6f, S | A), NUM("sensor.inlet_offset", "C", inlet_offset, 0, -30, 30, S),
	NUM("sensor.ntc_r25", "ohm", ntc_r25, 10000, 100, 1000000, S), NUM("sensor.ntc_beta", "K", ntc_beta, 3435, 1000, 6000, S),
	NUM("sensor.ntc_pullup", "ohm", ntc_pullup, 10000, 100, 1000000, S | A),
	NUM("sensor.fuel_p_zero", "V", fuel_p_zero_v, 0.5f, 0, 5, S), NUM("sensor.fuel_p_gain", "bar/V", fuel_p_bar_per_v, 2.5f, 0, 100, S),

	ONE("command.source", "Web station|CAN or serial|RC signal|Analog input", 4, cmd_source, 0, S),
	NUM("command.rc_low", "us", cmd_rc_low, 1100, 700, 2300, S), NUM("command.rc_high", "us", cmd_rc_high, 1900, 700, 2300, S),
	NUM("command.rc_start", "1", cmd_rc_start, 0.9f, 0.5f, 1, S | A),
	NUM("command.adc_low", "V", cmd_adc_low, 0.3f, 0, 15, S), NUM("command.adc_high", "V", cmd_adc_high, 9.5f, 0, 15, S),
	ONE("command.switch", "Not used|Opening stops|Closing starts, opening stops", 3, cmd_switch, 0, S),
	NUM("command.curve", "", cmd_curve, 0, -1, 1, 0), NUM("command.timeout_s", "s", cmd_timeout_s, 1, 0.1f, 10, S),

	ONE("comm.can", "Off|TJ100 (CANaerospace)|Jetcu|Own protocol", 4, can_protocol, 2, S),
	INT("comm.can_kbit", "kbit/s", can_kbit, 0, 0, 1000, S), INT("comm.can_node", "", can_node, 16, 1, 255, S),
	INT("comm.can_period", "ms", can_period_ms, 200, 0, 5000, S),
	ONE("comm.serial", "Off|Swiwin ZK|MAVLink|Own protocol", 4, serial_protocol, 0, S),
	INT("comm.serial_baud", "baud", serial_baud, 0, 0, 2000000, S), INT("comm.mav_system", "", mav_system, 1, 1, 255, S),
	NUM("comm.mav_rate", "Hz", mav_rate_hz, 5, 0.2f, 50, S),

	INT("tune.points", "", tune_points, 16, 5, ECU_SURVEY, 0), NUM("tune.top", "1", tune_top, 1, 0.3f, 1, 0),
	NUM("tune.settle_s", "s", tune_settle_s, 2, 0.5f, 30, 0), NUM("tune.step", "1", tune_step, 0.015f, 0.002f, 0.05f, A),
	NUM("tune.response_s", "s", tune_response_s, 1, 0.2f, 10, 0), NUM("tune.fuel_low", "x", tune_low, 0.6f, 0.2f, 0.95f, 0),
	NUM("tune.fuel_high", "x", tune_high, 1.4f, 1.1f, 3, 0)
};
#define COUNT ((int)(sizeof table / sizeof table[0]))

int ecu_param_count(void) { return COUNT; }

const jl_param *ecu_params(ecu_app *a)
{
	static jl_param list[COUNT];
	static ecu_app *owner;
	static const ecu_standard *board;
	const ecu_standard *own;
	int i;

	if (owner != a || board != a->io.standards) {
		for (i = 0; i < COUNT; i++) {
			const entry *t = &table[i];
			jl_param *p = &list[i];
			p->key = t->key;
			p->unit = t->unit;
			p->choices = t->choices;
			p->value = (float *)(void *)((char *)&a->edit + t->at);
			p->standard = t->standard;
			p->min = t->min;
			p->max = t->max;
			p->type = t->type;
			p->flags = t->flags;
		}
		for (own = a->io.standards; own && own->key; own++)
			if ((i = jl_param_find(list, COUNT, own->key)) >= 0)
				list[i].standard = own->value;
		owner = a;
		board = a->io.standards;
	}
	return list;
}

/* Copies a profile of the engine core into the settings; the rest stays. */
void ecu_load_preset(ecu_app *a, int preset)
{
	const jc_profile *p = preset == 1 ? &jc_profile_tj100 : &jc_profile_small;
	ecu_settings *s = &a->edit;
	float gain = s->engine.air_gain, dwell = s->engine.avoid_dwell_s;

	if (ecu_running(a))
		return;
	s->engine = *p;
	s->engine.air_gain = gain;
	s->engine.avoid_dwell_s = dwell;
	s->confirmed = 0.0f;                     /* somebody has to look at the numbers first */
	s->has_separator = p->has_separator;
	s->has_oil_switch = p->has_oil_switch;
	s->has_generator = p->has_generator;
	if (preset == 1)
		s->can_protocol = ECU_CAN_TJ100;
	{                                        /* values that a small engine does not need, within their limits */
		const jl_param *t = ecu_params(a);
		int i;
		for (i = 0; i < COUNT; i++)
			if (!(*t[i].value >= t[i].min && *t[i].value <= t[i].max))
				*t[i].value = t[i].standard;
	}
	a->unsaved = true;
	ecu_apply(a);
}
