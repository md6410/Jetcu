#include "../jetcu_core.h"

/*
 * A hobby engine of about 100 N: no separator, oil switch or generator.
 * NOT CONFIRMED: an example that shows how simple a profile can be. All numbers
 * are guesses that suit the simulator, not the data of any product.
 */
const jc_profile jc_profile_small = {
	.name = "Small example", .confirmed = false,

	.crank_rpm = 9000, .crank_timeout_s = 8,
	.light_fuel = 0.10f, .light_egt = 150, .light_rise = 60, .light_timeout_s = 12,
	.start_accel = 5000, .starter_cutoff_rpm = 32000, .start_timeout_s = 30,
	.idle_rpm = 45000, .max_rpm = 150000, .overspeed_rpm = 155000, .overspeed_s = 0.05f,
	.underspeed_rpm = 37000, .underspeed_s = 1,
	.accel = 20000, .decel = 20000, .max_slew = 150000, .signal_loss_s = 0.2f,

	.egt_limit_start = 750, .egt_limit_run = 760, .egt_trip = 850, .egt_trip_s = 0.5f,
	.flameout_egt = 120, .flameout_s = 1,

	.kp_speed = 2.0f, .ki_speed = 1.5f, .kp_egt = 1.0f, .ki_egt = 1.0f,
	.setpoint_lead = 6000,
	.fuel = {
		{ 0, 0.05f, 0.20f }, { 15000, 0.05f, 0.22f }, { 35000, 0.06f, 0.28f },
		{ 75000, 0.14f, 0.42f }, { 112500, 0.28f, 0.70f }, { 150000, 0.45f, 0.95f }
	},

	.start_battery_min_v = 9,

	.cool_rpm = 5000, .cool_done_egt = 100, .cool_max_s = 60, .purge_s = 8,
	.dry_crank_rpm = 9000, .dry_crank_s = 10,
	.link_timeout_s = 1
};
