#include "jetcu_core.h"

/* False for NaN and infinity as well. */
static bool positive(float v)
{
	return v > 0.0f && v < 1.0e9f;
}

const char *jc_profile_error(const jc_profile *p)
{
	int i;

	if (!p)
		return "no profile";

	{
		const float must_be_positive[] = {
			p->crank_rpm, p->crank_timeout_s, p->light_fuel, p->light_egt, p->light_rise,
			p->light_timeout_s, p->start_accel, p->starter_cutoff_rpm, p->start_timeout_s,
			p->idle_rpm, p->max_rpm, p->overspeed_rpm, p->overspeed_s, p->underspeed_rpm,
			p->underspeed_s, p->accel, p->decel, p->max_slew, p->signal_loss_s,
			p->egt_limit_start, p->egt_limit_run, p->egt_trip, p->egt_trip_s, p->flameout_egt,
			p->flameout_s, p->kp_speed, p->ki_speed, p->kp_egt, p->ki_egt, p->setpoint_lead,
			p->start_battery_min_v, p->cool_rpm, p->cool_done_egt, p->cool_max_s, p->purge_s,
			p->dry_crank_rpm, p->dry_crank_s, p->link_timeout_s
		};
		for (i = 0; i < (int)(sizeof must_be_positive / sizeof must_be_positive[0]); i++)
			if (!positive(must_be_positive[i]))
				return "a value is missing or not positive";
	}

	if (!(p->crank_rpm < p->starter_cutoff_rpm && p->starter_cutoff_rpm < p->idle_rpm &&
	      p->idle_rpm < p->max_rpm && p->max_rpm < p->overspeed_rpm))
		return "speeds must rise: crank, starter cutoff, idle, maximum, overspeed";
	if (!(p->starter_cutoff_rpm < p->underspeed_rpm && p->underspeed_rpm < p->idle_rpm))
		return "underspeed must be between starter cutoff and idle";
	if (!(p->cool_rpm < p->starter_cutoff_rpm && p->dry_crank_rpm < p->starter_cutoff_rpm))
		return "cooling and dry crank must be below starter cutoff";
	if (!(p->overspeed_s <= 0.1f && p->signal_loss_s <= 0.5f && p->egt_trip_s <= 2.0f))
		return "a trip time is too long to protect the engine";
	if (!(p->max_slew > p->accel && p->max_slew > p->decel && p->max_slew > p->start_accel))
		return "max_slew must be above every normal rate";
	if (!(p->cool_done_egt < p->light_egt && p->flameout_egt <= p->light_egt &&
	      p->light_egt < p->egt_limit_run && p->light_egt < p->egt_limit_start &&
	      p->egt_limit_run < p->egt_trip && p->egt_limit_start < p->egt_trip))
		return "temperatures must rise: cooled, light, limits, trip";
	if (!(p->purge_s < p->cool_max_s))
		return "purge must be shorter than cooling";

	for (i = 0; i < JC_FUEL_POINTS; i++) {
		const jc_fuel_point *f = &p->fuel[i];
		if (!(f->rpm >= 0.0f && f->min_fuel >= 0.0f && f->min_fuel < f->max_fuel && f->max_fuel <= 1.0f))
			return "fuel table: need 0 <= min < max <= 1";
		if (i > 0 && !(f->rpm > p->fuel[i - 1].rpm))
			return "fuel table: speeds must rise";
	}
	if (!(p->light_fuel <= 1.0f))
		return "light fuel must not exceed 1";

	if (!(p->preheat_s >= 0.0f && p->preheat_s <= 60.0f))
		return "preheating time";
	if (!(p->air_gain >= 0.0f && p->air_gain <= 1.0f))
		return "air gain must be 0 to 1";
	if (!(p->avoid_dwell_s >= 0.0f && p->avoid_dwell_s < 1000.0f))
		return "time inside a speed band";
	for (i = 0; i < JC_AVOID_BANDS; i++) {
		const jc_band *b = &p->avoid[i];
		int k;
		if (b->low == 0.0f && b->high == 0.0f)
			continue;
		if (!(b->low > 0.0f && b->low < b->high && b->high < 1.0e9f))
			return "speed band: low must be below high";
		if (b->low <= p->idle_rpm && b->high >= p->max_rpm)
			return "a speed band covers everything from idle to maximum";
		for (k = 0; k < i; k++)
			if (p->avoid[k].high > 0.0f && b->low <= p->avoid[k].high && p->avoid[k].low <= b->high)
				return "speed bands overlap";
	}

	if (p->has_separator && !(positive(p->separator_rpm) && positive(p->separator_timeout_s)))
		return "separator values missing";
	if ((p->has_separator || p->has_oil_switch) && !positive(p->oil_loss_s))
		return "oil loss time missing";
	if (p->has_oil_switch && !positive(p->oil_timeout_s))
		return "oil switch values missing";
	if (p->has_generator &&
	    !(positive(p->gen_min_v) && p->gen_min_v < p->gen_idle_max_v && p->gen_idle_max_v < p->gen_trip_v &&
	      positive(p->gen_trip_v) && positive(p->gen_trip_s) && positive(p->gen_timeout_s)))
		return "generator values missing or not rising";
	return 0;
}
