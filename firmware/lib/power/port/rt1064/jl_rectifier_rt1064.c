#include "jl_rectifier_rt1064.h"
#include "../../../motor/port/rt1064/jl_rt1064_regs.h"

#define ALL_LOW ((uint16_t)(PWM_MASK_A(7u) | PWM_MASK_B(7u)))
#define NEVER 0x7FFF

static jl_rectifier *rect;
static const jl_motor *motor;
static uint8_t unit;
static float half;
static bool apart, loaded;           /* A and B of a leg are independent; the first pulses are in the registers */

void jl_rectifier_rt1064_times(const jl_rt1064_motor *hw, jl_rectifier_config *c)
{
	c->dt = 1.0f / (float)hw->pwm_hz;
	c->lead = c->dt + 1.0e-9f * (float)hw->sample_lead_ns;      /* loaded at the next start of a period */
	c->margin = 1.0e-6f;
	c->min_pulse = 1.0e-6f;
}

JL_FAST static void separate(volatile jl_rt_pwm *p, bool on)
{
	unsigned k;

	p->MASK = PWM_MASK_NOW | ALL_LOW;
	for (k = 0; k < 3; k++)
		p->SM[k].CTRL2 = (uint16_t)((k ? PWM_CTRL2_INIT_MASTER_SYNC | PWM_CTRL2_FORCE_MASTER :
			PWM_CTRL2_INIT_LOCAL | PWM_CTRL2_FORCE_LOCAL) | (on ? PWM_CTRL2_INDEP : 0u));
	apart = on;
	loaded = false;
}

/* on = 0 goes on from the last period, off = 1 into the next one */
JL_FAST static uint16_t rise(float on, float off)
{
	return on < off ? (uint16_t)(int16_t)(2.0f * half * on - half) : (uint16_t)NEVER;
}

JL_FAST static uint16_t fall(float on, float off)
{
	return on < off && off >= 1.0f ? (uint16_t)NEVER : (uint16_t)(int16_t)(2.0f * half * (on < off ? off : 0.0f) - half);
}

JL_FAST static bool step(const jl_motor_sample *s)
{
	volatile jl_rt_pwm *p = JL_RT_PWM(unit);
	jl_rectifier_output o;
	float turn = motor->cfg.reverse > 0.0f ? -1.0f : 1.0f;
	int k;

	o.active = false;
	if (!s) {                        /* something else needs the bridge: begin anew after it */
		bool want = rect->want;
		jl_rectifier_enable(rect, false);
		jl_rectifier_enable(rect, want);
	} else if (s->hw_trip) {
		jl_rectifier_stop(rect);
	} else {
		jl_rectifier_step(rect, s->i, turn * motor->coast_a, turn * motor->coast_w * (1.0f / JL_TWO_PI), &o);
	}
	if (!o.active) {
		if (apart)
			separate(p, false);
		return false;
	}
	if (!apart)
		separate(p, true);
	else if (loaded)
		p->MASK = PWM_MASK_NOW;
	p->MCTRL = PWM_MCTRL_RUN(15u) | PWM_MCTRL_CLDOK(15u);
	for (k = 0; k < 3; k++) {
		const float gap = 0.02f;     /* of a period: 1 us at 20 kHz */
		if (o.low_on[k] < o.high_off[k] + gap && o.high_on[k] < o.low_off[k] + gap && o.low_off[k] > 0.0f && o.high_off[k] > 0.0f)
			o.low_on[k] = o.low_off[k] = o.high_on[k] = o.high_off[k] = 0.0f;
		p->SM[k].VAL2 = rise(o.high_on[k], o.high_off[k]);
		p->SM[k].VAL3 = fall(o.high_on[k], o.high_off[k]);
		p->SM[k].VAL4 = rise(o.low_on[k], o.low_off[k]);
		p->SM[k].VAL5 = fall(o.low_on[k], o.low_off[k]);
	}
	p->MCTRL = PWM_MCTRL_RUN(15u) | PWM_MCTRL_LDOK(15u);
	loaded = true;
	return true;
}

bool jl_rectifier_rt1064_use(jl_rectifier *r, const jl_rt1064_motor *hw, const jl_motor *m, int n, uint32_t ipg_hz)
{
	apart = loaded = false;
	if (hw->divider != 1 || !m->board.has_phase_v || m->board.only_sum_i) {
		jl_rt1064_idle(n, 0);
		return false;
	}
	rect = r;
	motor = m;
	unit = hw->pwm;
	half = 0.5f * (float)(ipg_hz / hw->pwm_hz);
	jl_rt1064_idle(n, step);
	return true;
}

bool jl_rectifier_rt1064_active(void) { return apart; }
