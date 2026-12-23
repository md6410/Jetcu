#include "../jetcu_core.h"

/*
 * PBS TJ100. NOT CONFIRMED: do not run an engine with it.
 *
 * From the old firmware settings (origin unknown): crank, light, cutoff, idle
 * and cooling speeds, start and cooling times, generator voltages, separator speed.
 * Everything else (temperature limits, fuel table, gains, rates, trip times) is a
 * guess that suits the simulator. Replace it all with values from the engine
 * manual and set "confirmed" only then.
 */
const jc_profile jc_profile_tj100 = {
	.name = "PBS TJ100", .confirmed = false,
	.has_separator = true, .has_oil_switch = true, .has_generator = true,

	.separator_rpm = 20000, .separator_timeout_s = 5, .oil_timeout_s = 3, .oil_loss_s = 0.5f,

	.crank_rpm = 4000, .crank_timeout_s = 10,
	.light_fuel = 0.10f, .light_egt = 150, .light_rise = 60, .light_timeout_s = 15,
	.start_accel = 2000, .starter_cutoff_rpm = 14000, .start_timeout_s = 30,
	.idle_rpm = 30000, .max_rpm = 60000, .overspeed_rpm = 61500, .overspeed_s = 0.05f,
	.underspeed_rpm = 25000, .underspeed_s = 1,
	.accel = 5000, .decel = 5000, .max_slew = 40000, .signal_loss_s = 0.2f,

	.egt_limit_start = 750, .egt_limit_run = 760, .egt_trip = 850, .egt_trip_s = 0.5f,
	.flameout_egt = 120, .flameout_s = 1,

	.kp_speed = 2.0f, .ki_speed = 1.5f, .kp_egt = 1.0f, .ki_egt = 1.0f,
	.setpoint_lead = 2500,
	.fuel = {
		{ 0, 0.05f, 0.20f }, { 6000, 0.05f, 0.22f }, { 14000, 0.06f, 0.28f },
		{ 30000, 0.14f, 0.42f }, { 45000, 0.28f, 0.70f }, { 60000, 0.45f, 0.95f }
	},

	.gen_min_v = 40, .gen_idle_max_v = 70, .gen_trip_v = 95, .gen_trip_s = 0.1f, .gen_timeout_s = 3,
	.start_battery_min_v = 24,

	.cool_rpm = 2000, .cool_done_egt = 100, .cool_max_s = 40, .purge_s = 10,
	.dry_crank_rpm = 8000, .dry_crank_s = 15,
	.link_timeout_s = 1
};
