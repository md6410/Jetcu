#include "power.h"

#define LOWEST 13.6f                 /* the driver of the switch does not start below this */

static void enter(power *p, power_state s)
{
	p->state = s;
	p->t = p->t_ok = p->t_bad = p->slow_t = p->last_bus = 0.0f;
	p->steady = false;
}

static void failed(power *p, const char *why)
{
	p->error = why;
	enter(p, ++p->tries < 3 ? POWER_PAUSE : POWER_FAILED);
}

static bool held(float *t, bool now, float dt, float limit)
{
	*t = now ? *t + dt : 0.0f;
	return *t >= limit;
}

bool power_step(power *p, const power_in *in, float dt)
{
	bool battery = in->battery.valid && in->battery.value > 5.0f, bus = in->bus.valid, full;

	p->t += dt;
	switch (p->state) {
	case POWER_CHARGE:
		p->slow_t += dt;
		if (p->slow_t >= 0.2f) {
			float rise = in->bus.value - p->last_bus;
			p->steady = rise < 0.2f && rise > -0.2f;
			p->last_bus = in->bus.value;
			p->slow_t = 0.0f;
		}
		/* It must not rise any more even if the battery monitor agrees: that can be wrong */
		full = bus && in->bus.value > LOWEST && p->steady && (!battery || in->bus.value > in->battery.value - 1.0f);
		if (held(&p->t_ok, full, dt, 0.05f)) {
			enter(p, POWER_CLOSE);
		} else if (p->t > 3.0f) {
			failed(p, !bus ? "the voltage of the 28 V bus cannot be measured" :
				battery && in->battery.value < LOWEST + 1.0f ? "battery voltage too low" :
				"the 28 V bus does not charge: short circuit or overload");
		}
		break;
	case POWER_CLOSE:                    /* the resistors stay on until the switch has closed */
		if (p->t > 0.1f)
			enter(p, POWER_GATE);
		break;
	case POWER_GATE:
		if (held(&p->t_ok, in->gate_good && in->gate.valid && in->gate.value > 11.0f && in->gate.value < 13.5f, dt, 0.02f)) {
			p->error = 0;
			enter(p, POWER_READY);
		} else if (p->t > 1.0f) {
			failed(p, "the 12 V supply of the gate drivers is not good");
		}
		break;
	case POWER_READY:
		if (p->t > 60.0f)
			p->tries = 0;
		if (held(&p->t_ok, !in->gate_good, dt, 0.02f))
			failed(p, "the 12 V supply of the gate drivers has failed");
		else if (held(&p->t_bad, battery && bus && in->bus.value < in->battery.value - 2.0f, dt, 0.05f))
			failed(p, "the main switch has opened");
		break;
	case POWER_PAUSE:
		if (p->t > 10.0f)
			enter(p, POWER_CHARGE);
		break;
	default:
		break;
	}
	p->precharge = p->state == POWER_CHARGE || p->state == POWER_CLOSE;
	p->main_switch = p->state == POWER_CLOSE || p->state == POWER_GATE || p->state == POWER_READY;
	p->gate_12v = p->state == POWER_GATE || p->state == POWER_READY;
	return p->state == POWER_READY;
}
