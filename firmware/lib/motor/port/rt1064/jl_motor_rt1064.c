#include "jl_motor_rt1064.h"
#include "jl_rt1064_regs.h"

#define ALL_LOW ((uint16_t)(PWM_MASK_A(7u) | PWM_MASK_B(7u)))
#define NEVER 0x7FFF                 /* a compare value that the counter does not reach */

typedef struct {
	const jl_rt1064_motor *hw;
	jl_motor *motor;
	jl_motor_output out;
	int16_t half, lead;              /* PWM counts: half a period, sampling lead */
	uint16_t mask;
	bool high_sample, forced, shorted;
	float amps, amps_shown;
	uint32_t amps_n;
	uint16_t aux;
	volatile uint32_t count;
	float ticks_per_s;
	bool (*idle)(const jl_motor_sample *s);
	bool idling;
	volatile bool gates;
} channel;

static channel ch[JL_RT_MOTORS];
static int channels;
static const jl_rt1064_partner *with;

/* ----------------------------------------------------------------- set-up */

void jl_rt1064_xbar(unsigned in, unsigned out)
{
	volatile uint16_t *sel = JL_RT_XBAR1_SEL + out / 2u;
	unsigned shift = (out & 1u) * 8u;
	*sel = (uint16_t)((*sel & ~(0x7Fu << shift)) | (in << shift));
}

void jl_rt1064_trip_pin(unsigned xbar_in, unsigned pwm, unsigned fault)
{
	static const uint8_t own[4] = { 35, 49, 56, 63 };
	*JL_RT_CCGR(2u) |= 3u << 22;
	jl_rt1064_xbar(xbar_in, fault < 2u ? own[(pwm - 1u) & 3u] + fault : 35u + fault);
}

void jl_rt1064_with(const jl_rt1064_partner *p) { with = p; }

/* A quarter of the shortest period from one motor to the next */
int32_t jl_rt1064_shift(const jl_rt1064_motor *hw, int count, int n, uint32_t ipg_hz)
{
	uint32_t least = 0xFFFFFFFFu;
	int k;
	for (k = 0; k < count; k++)
		least = ipg_hz / hw[k].pwm_hz < least ? ipg_hz / hw[k].pwm_hz : least;
	return (int32_t)(least / 4u) * n;
}

jl_motor_board jl_rt1064_board(const jl_rt1064_motor *hw)
{
	jl_motor_board b;
	int k;

	b.pwm_dt = 1.0f / (float)hw->pwm_hz;
	b.dt = b.pwm_dt * (float)hw->divider;
	b.dead_time = 2.0e-9f * (float)((uint32_t)hw->dead_ns + hw->driver_dead_ns);
	b.min_low = 1.0e-9f * (float)hw->sense_settle_ns;
	b.sense_i_max = jl_min(hw->zero_count, 4095.0f - hw->zero_count) * jl_abs(hw->amps_per_count);
	b.has_phase_v = b.only_sum_i = false;
	for (k = 0; k < hw->segments; k++)
		if (hw->adc1[k].role == JL_ADC_VU || hw->adc2[k].role == JL_ADC_VU)
			b.has_phase_v = true;
	for (k = 0; k < hw->segments; k++)
		if (hw->adc1[k].role == JL_ADC_ISUM || hw->adc2[k].role == JL_ADC_ISUM)
			b.only_sum_i = true;
	return b;
}

const char *jl_rt1064_check(const jl_rt1064_motor *hw, int count, uint32_t ipg_hz)
{
	int n, k, m;

	if (count < 1 || count > JL_RT_MOTORS)
		return "number of motors";
	for (n = 0; n < count; n++) {
		const jl_rt1064_motor *h = &hw[n];
		unsigned have = 0;

		if (h->pwm < 1 || h->pwm > 4 || h->trigger > 3)
			return "PWM unit or ADC trigger";
		if (h->divider < 1 || h->divider > 16 || h->segments < 1 || h->segments > JL_RT_SEGMENTS)
			return "divider or segments";
		if (h->pwm_hz == 0 || ipg_hz / h->pwm_hz / 2u > 30000u || ipg_hz / h->pwm_hz / 2u < 250u)
			return "PWM frequency";
		if (h->commutation_timer != 0xFFu && h->commutation_timer > 3)
			return "commutation timer";
		if (!h->faults)
			return "no trip input is connected to a motor";
		for (m = 0; m < n; m++)
			if (hw[m].pwm == h->pwm || hw[m].trigger == h->trigger ||
			    (h->commutation_timer != 0xFFu && hw[m].commutation_timer == h->commutation_timer))
				return "two motors use the same unit";
		for (k = 0; k < h->segments; k++) {
			if (h->adc1[k].channel > 15 || h->adc2[k].channel > 15)
				return "ADC channel";
			have |= 1u << h->adc1[k].role | 1u << h->adc2[k].role;
		}
		if (have & 1u << JL_ADC_ISUM) {
			if ((have & 0x0Eu) || (have & 0xE0u) != 0xE0u)
				return "with the sum of the currents: three phase voltages and no phase current";
		} else if ((have & 0x0Eu) != 0x0Eu) {
			return "three phase currents are needed";
		}
		if (!(have & 1u << JL_ADC_VBUS) && !h->shared_vbus)
			return "no supply voltage";
	}
	return 0;
}

static uint16_t clocks(uint32_t ns, uint32_t ipg_hz)
{
	return (uint16_t)((ns * (ipg_hz / 1000000u) + 999u) / 1000u);
}

static void adc_setup(unsigned n)
{
	volatile jl_rt_adc *a = JL_RT_ADC(n);
	uint32_t wait = 2000000u;
	int k;

	/* 12 bit, IPG / 4 (33 MHz at 132 MHz, 40 MHz are allowed), high speed, 9 clocks sampling, overwrite old data */
	a->CFG = 1u << 16 | 1u << 10 | 3u << 8 | 2u << 5 | 2u << 2;
	a->GC = 1u << 7;                 /* calibration, needs software trigger mode */
	while ((a->GC & 1u << 7) && --wait)
		;
	a->CFG |= 1u << 13;              /* now by hardware trigger */
	for (k = 0; k < 8; k++)
		a->HC[k] = 16;               /* the channel comes from ADC_ETC */
}

static void etc_setup(const jl_rt1064_motor *h)
{
	volatile jl_rt_etc *e = JL_RT_ETC;
	int adc, k;

	for (adc = 0; adc < 2; adc++) {
		volatile jl_rt_etc_trig *t = &e->TRIG[h->trigger + 4 * adc];
		const jl_adc_slot *slot = adc ? h->adc2 : h->adc1;

		t->COUNTER = 0;
		for (k = 0; k < h->segments; k++) {
			/* back to back, slot k of the ADC; interrupt (DONE0) after the last of ADC2 */
			uint32_t v = 1u << 12 | 1u << (4 + k) | slot[k].channel;
			if (adc == 1 && k == h->segments - 1)
				v |= 1u << 13;
			if (k & 1)
				t->CHAIN[k / 2] = (t->CHAIN[k / 2] & 0xFFFFu) | v << 16;
			else
				t->CHAIN[k / 2] = v;
		}
		t->CTRL = 1u << 16 | (uint32_t)(7 - h->trigger) << 12 | (uint32_t)(h->segments - 1) << 8;
	}
	e->CTRL |= 1u << h->trigger;
}

static void pwm_setup(channel *c, uint32_t ipg_hz, int16_t shift)
{
	const jl_rt1064_motor *h = c->hw;
	volatile jl_rt_pwm *p = JL_RT_PWM(h->pwm);
	uint16_t dead = clocks(h->dead_ns, ipg_hz);
	unsigned faults = h->faults, level = h->faults_high;
	int k;

	p->MCTRL = PWM_MCTRL_CLDOK(15u);
	p->OUTEN = 0;
	p->MASK = PWM_MASK_NOW | ALL_LOW;
	p->FFILT = 2u << 8 | 25u;        /* 1 us to be recorded; switching off does not wait for it */
	p->FCTRL = (uint16_t)(level << 12 | 0xF0u);     /* cleared by hand, and only if the input is good */
	p->FSTS = 0x00FFu;               /* back on at a full cycle */
	p->FCTRL2 = 0;                   /* direct path from the pin to the outputs */
	p->DTSRCSEL = 0;
	for (k = 0; k < 4; k++) {
		volatile jl_rt_pwm_sm *s = &p->SM[k];
		uint16_t force = k ? PWM_CTRL2_FORCE_MASTER : PWM_CTRL2_FORCE_LOCAL;

		s->CTRL2 = (uint16_t)((k ? PWM_CTRL2_INIT_MASTER_SYNC : PWM_CTRL2_INIT_LOCAL) | force);
		s->CTRL = (uint16_t)(PWM_CTRL_FULL | PWM_CTRL_LDFQ(h->divider - 1));
		s->INIT = (uint16_t)(int16_t)(-c->half + shift);    /* the first period is shorter */
		s->VAL0 = 0;
		s->VAL1 = (uint16_t)(c->half - 1);
		s->VAL2 = NEVER;
		s->VAL3 = 0;
		s->VAL4 = (uint16_t)(c->half - c->lead);
		s->VAL5 = NEVER;
		s->OCTRL = 0;                /* active high, low after a trip */
		s->DTCNT0 = s->DTCNT1 = dead;
		s->DISMAP0 = (uint16_t)(0xF000u | faults << 8 | faults << 4 | faults);
		s->TCTRL = k == 3 ? (uint16_t)(PWM_TCTRL_VAL4 | PWM_TCTRL_TRGFRQ) : 0;
	}
	p->MCTRL = PWM_MCTRL_LDOK(15u);
	p->OUTEN = (uint16_t)(PWM_OUTEN_A(7u) | PWM_OUTEN_B(7u));
	c->mask = ALL_LOW;
}

static void first_loaded(volatile jl_rt_pwm *p)      /* the first values are taken over */
{
#ifndef JL_RT_FAKE
	uint32_t wait = 100000u;
	while ((p->MCTRL & 15u) && --wait)
		;
#else
	(void)p;
#endif
}

bool jl_rt1064_start(const jl_rt1064_motor *hw, jl_motor *const *motors, int count, uint32_t ipg_hz,
	uint8_t irq_priority)
{
	int n;

	if (jl_rt1064_check(hw, count, ipg_hz))
		return false;
	*JL_RT_NVIC_ICER(JL_RT_IRQ_ADC_ETC0) = 1u << (JL_RT_IRQ_ADC_ETC0 % 32u);
	*JL_RT_CCGR(1u) |= 3u << 16 | 3u << 8;       /* ADC1, ADC2 */
	*JL_RT_CCGR(2u) |= 3u << 22;                 /* XBAR1 */
	*JL_RT_CCGR(6u) |= 3u << 30;                 /* QTimer3 */
	for (n = 0; n < count; n++)
		*JL_RT_CCGR(4u) |= 3u << (16 + 2 * (hw[n].pwm - 1));

	JL_RT_ETC->CTRL = 1u << 31;                  /* reset, then ADC2 for us and not for the touch screen */
	JL_RT_ETC->CTRL = 0;
	adc_setup(1);
	adc_setup(2);

	channels = 0;
	for (n = 0; n < count; n++) {
		channel *c = &ch[n];
		static const channel empty;

		*c = empty;
		c->hw = &hw[n];
		c->motor = motors[n];
		c->half = (int16_t)(ipg_hz / hw[n].pwm_hz / 2u);
		c->lead = (int16_t)clocks(hw[n].sample_lead_ns, ipg_hz);
		c->ticks_per_s = (float)ipg_hz;
		c->out.commutate_in = -1.0f;
		pwm_setup(c, ipg_hz, (int16_t)jl_rt1064_shift(hw, count, n, ipg_hz));
		etc_setup(&hw[n]);
		jl_rt1064_xbar(XBAR_IN_PWM_TRIG(hw[n].pwm, 3u), XBAR_OUT_ADC_ETC_TRIG(hw[n].trigger));
		if (hw[n].commutation_timer != 0xFFu) {
			static const uint8_t ext_force[4] = { 39, 51, 58, 65 };
			jl_rt1064_xbar(XBAR_IN_QTIMER3(hw[n].commutation_timer), ext_force[hw[n].pwm - 1]);
			JL_RT_TMR(3u)->CH[0].ENBL |= (uint16_t)(1u << hw[n].commutation_timer);
		}
	}
	if (with)
		with->setup(ipg_hz);
	channels = count;
	JL_RT_ETC->DONE0_1_IRQ = 0xFFFFFFFFu;
	*JL_RT_NVIC_IPR(JL_RT_IRQ_ADC_ETC0) = (uint8_t)(irq_priority << 4);
	*JL_RT_NVIC_ISER(JL_RT_IRQ_ADC_ETC0) = 1u << (JL_RT_IRQ_ADC_ETC0 % 32u);

	/* The counters of all units run from one clock: started together, they keep
	 * their distance for ever. */
	for (n = 0; n < count; n++)
		JL_RT_PWM(hw[n].pwm)->MCTRL = PWM_MCTRL_RUN(15u) | PWM_MCTRL_LDOK(15u);
	if (with)
		JL_RT_PWM(with->pwm)->MCTRL = PWM_MCTRL_RUN(15u) | PWM_MCTRL_LDOK(15u);
	for (n = 0; n < count; n++) {
		volatile jl_rt_pwm *p = JL_RT_PWM(hw[n].pwm);
		int k;

		first_loaded(p);
		for (k = 0; k < 4; k++)
			p->SM[k].INIT = (uint16_t)(int16_t)-ch[n].half;
		p->MCTRL = PWM_MCTRL_RUN(15u) | PWM_MCTRL_LDOK(15u);
	}
	if (with) {
		first_loaded(JL_RT_PWM(with->pwm));
		with->started();
	}
	return true;
}

/* -------------------------------------------------------------- interrupt */

static uint16_t leg_mask(const jl_leg leg[3])
{
	unsigned off = 0;
	int k;
	for (k = 0; k < 3; k++)
		if (leg[k] == JL_LEG_OFF)
			off |= 1u << k;
	return (uint16_t)(PWM_MASK_A(off) | PWM_MASK_B(off));
}

/* Switch-over at a planned time: compare 1 sets the output of the timer, compare 2
 * takes it back 32 clocks later and the timer stops. */
JL_FAST static void plan_commutation(channel *c, float seconds, uint16_t next)
{
	volatile jl_rt_pwm *p = JL_RT_PWM(c->hw->pwm);
	volatile jl_rt_tmr_ch *t = &JL_RT_TMR(3u)->CH[c->hw->commutation_timer];
	float ticks = seconds * c->ticks_per_s;
	uint32_t source = 8;             /* IPG / 1 */

	while (ticks > 60000.0f && source < 15) {
		ticks *= 0.5f;
		source++;
	}
	t->CTRL = 0;
	t->SCTRL = 1u << 2;              /* force the output low */
	if (!c->forced) {
		p->SM[0].CTRL2 = PWM_CTRL2_INIT_LOCAL | PWM_CTRL2_FORCE_EXT;
		c->forced = true;
	}
	p->MASK = next;                  /* waits for the FORCE event */
	t->LOAD = 0;
	t->CNTR = 0;
	t->COMP1 = (uint16_t)jl_clamp(ticks, 2.0f, 65535.0f);
	t->COMP2 = 32;
	t->SCTRL = 0;
	t->CTRL = (uint16_t)(1u << 13 | source << 9 | 1u << 6 | 1u << 5 | 4u);
}

JL_FAST static void write_output(channel *c)
{
	volatile jl_rt_pwm *p = JL_RT_PWM(c->hw->pwm);
	const jl_motor_output *o = &c->out;
	uint16_t mask = leg_mask(o->leg);
	int k;

	p->MCTRL = PWM_MCTRL_RUN(15u) | PWM_MCTRL_CLDOK(15u);
	for (k = 0; k < 3; k++) {
		int16_t d = (int16_t)(o->duty[k] * (float)c->half + 0.5f);
		p->SM[k].VAL2 = d > 0 ? (uint16_t)(int16_t)-d : (uint16_t)NEVER;
		p->SM[k].VAL3 = (uint16_t)d;
	}
	if (o->sample_high != c->high_sample) {
		c->high_sample = o->sample_high;
		p->SM[3].VAL4 = (uint16_t)(int16_t)((o->sample_high ? 0 : c->half) - c->lead);
	}
	if (o->commutate_in >= 0.0f && c->hw->commutation_timer != 0xFFu) {
		if (mask != c->mask)         /* the last switch-over happened already, or must now */
			p->MASK = PWM_MASK_NOW | mask;
		plan_commutation(c, o->commutate_in, leg_mask(o->next));
	} else {
		if (c->forced) {             /* cancel what was planned */
			JL_RT_TMR(3u)->CH[c->hw->commutation_timer].CTRL = 0;
			p->SM[0].CTRL2 = PWM_CTRL2_INIT_LOCAL | PWM_CTRL2_FORCE_LOCAL;
			c->forced = false;
		}
		p->MASK = PWM_MASK_NOW | mask;
	}
	c->mask = mask;
	p->MCTRL = PWM_MCTRL_RUN(15u) | PWM_MCTRL_LDOK(15u);
}

JL_FAST static void run_channel(channel *c)
{
	const jl_rt1064_motor *h = c->hw;
	volatile jl_rt_etc *e = JL_RT_ETC;
	volatile jl_rt_pwm *p = JL_RT_PWM(h->pwm);
	jl_motor_sample s;
	float v[JL_ADC_ISUM + 1];
	int k;
	uint16_t status;

	v[JL_ADC_VBUS] = 0.0f;
	v[JL_ADC_VU] = v[JL_ADC_VV] = v[JL_ADC_VW] = 0.0f;
	v[JL_ADC_IU] = v[JL_ADC_IV] = v[JL_ADC_IW] = 0.0f;
	for (k = 0; k < h->segments; k += 2) {       /* one read brings two results */
		uint32_t a = e->TRIG[h->trigger].RESULT[k / 2], b = e->TRIG[h->trigger + 4].RESULT[k / 2];
		v[h->adc1[k].role] = (float)(a & 0xFFFu);
		v[h->adc2[k].role] = (float)(b & 0xFFFu);
		if (k + 1 < h->segments) {
			v[h->adc1[k + 1].role] = (float)(a >> 16 & 0xFFFu);
			v[h->adc2[k + 1].role] = (float)(b >> 16 & 0xFFFu);
		}
		if (h->adc1[k].role == JL_ADC_AUX)
			c->aux = (uint16_t)(a & 0xFFFu);
		else if (h->adc2[k].role == JL_ADC_AUX)
			c->aux = (uint16_t)(b & 0xFFFu);
		else if (k + 1 < h->segments && h->adc1[k + 1].role == JL_ADC_AUX)
			c->aux = (uint16_t)(a >> 16 & 0xFFFu);
		else if (k + 1 < h->segments && h->adc2[k + 1].role == JL_ADC_AUX)
			c->aux = (uint16_t)(b >> 16 & 0xFFFu);
	}
	for (k = 0; k < 3; k++) {
		/* Low-side shunt: current from ground into the bridge is current into the motor */
		s.i[k] = (v[JL_ADC_IU + k] - h->zero_count) * h->amps_per_count;
		s.v[k] = v[JL_ADC_VU + k] * h->volts_per_count_phase;
	}
	if (c->motor->board.only_sum_i)  /* belongs to the phase whose low side is on, six-step takes that one */
		s.i[0] = s.i[1] = s.i[2] = 3.0f * (v[JL_ADC_ISUM] - h->zero_count) * h->amps_per_count;
	s.vbus = h->shared_vbus ? *h->shared_vbus : v[JL_ADC_VBUS] * h->volts_per_count_bus;

	status = p->FSTS;
	s.hw_trip = (status & h->faults) != 0;
	jl_motor_step(c->motor, &s, &c->out);
	c->count++;
	if (c->shorted) {
		for (k = 0; k < 3; k++)
			c->amps = jl_max(c->amps, jl_abs(s.i[k]));
		if (++c->amps_n >= 1000u) {  /* 50 ms at 20 kHz: a turn at 1200 RPM and one pole pair */
			c->amps_shown = c->amps;
			c->amps = 0.0f;
			c->amps_n = 0;
		}
		return;
	}
	if (c->gates) {
		if (s.hw_trip || c->motor->state != JL_MOTOR_OFF)
			c->gates = false;
		else
			for (k = 0; k < 3; k++) {
				c->out.duty[k] = 0.5f;
				c->out.leg[k] = JL_LEG_PWM;
			}
	}
	if (c->idle && c->motor->state == JL_MOTOR_OFF && !c->gates) {
		c->idling = c->idle(&s);
	} else if (c->idling) {
		(void)c->idle(0);
		c->idling = false;
	}
	if (!c->idling)
		write_output(c);

	/* After a trip the outputs stay off by hardware until the motor is stopped and
	 * its fault cleared, and the trip input is good again. */
	if (s.hw_trip && c->motor->state == JL_MOTOR_OFF && !(status >> 8 & h->faults))
		p->FSTS = (uint16_t)(0x00F0u | h->faults);
}

JL_FAST void jl_rt1064_irq(void)
{
	volatile jl_rt_etc *e = JL_RT_ETC;
	uint32_t done = e->DONE0_1_IRQ;
	int n;

	if (with && (done & with->done)) {
		e->DONE0_1_IRQ = with->done;
		with->step();
	}
	for (n = 0; n < channels; n++) {
		uint32_t bit = 1u << (ch[n].hw->trigger + 4);
		if (done & bit) {
			e->DONE0_1_IRQ = bit;
			run_channel(&ch[n]);
		}
	}
#if defined(__arm__) && !defined(JL_RT_FAKE)
	__asm__ volatile("dsb");         /* the flag is gone before the interrupt returns */
#endif
}

JL_FAST void jl_rt1064_short(int motor, bool on)
{
	channel *c = &ch[motor >= 0 && motor < channels ? motor : 0];
	const jl_rt1064_motor *h = c->hw;
	volatile jl_rt_pwm *p;
	unsigned faults;
	int k;

	if (motor < 0 || motor >= channels || c->shorted == on)
		return;
	p = JL_RT_PWM(h->pwm);
	if (c->idling) {
		(void)c->idle(0);
		c->idling = false;
	}
	faults = on ? 0u : h->faults;
	p->MASK = PWM_MASK_NOW | ALL_LOW;
	if (c->forced) {                 /* cancel a planned switch-over */
		JL_RT_TMR(3u)->CH[h->commutation_timer].CTRL = 0;
		p->SM[0].CTRL2 = PWM_CTRL2_INIT_LOCAL | PWM_CTRL2_FORCE_LOCAL;
		c->forced = false;
	}
	for (k = 0; k < 3; k++)
		p->SM[k].DISMAP0 = (uint16_t)(0xF000u | faults << 8 | faults << 4 | faults);
	/* High sides from SWCOUT, which is 0: then the low sides are on. No waiting for the next period */
	p->SWCOUT = 0;
	p->DTSRCSEL = on ? 0x0888u : 0u;
	p->SM[0].CTRL2 = PWM_CTRL2_INIT_LOCAL | PWM_CTRL2_FORCE_LOCAL | PWM_CTRL2_FORCE;
	if (on)
		p->MASK = PWM_MASK_NOW | PWM_MASK_A(7u);
	else
		p->FSTS = (uint16_t)(0x00F0u | (p->FSTS & ~(unsigned)(p->FSTS >> 8) & h->faults));
	c->mask = ALL_LOW;
	c->amps = c->amps_shown = 0.0f;
	c->amps_n = 0;
	c->shorted = on;
}

float jl_rt1064_short_amps(int motor)
{
	const channel *c = &ch[motor >= 0 && motor < channels ? motor : 0];
	return c->shorted ? jl_max(c->amps, c->amps_shown) : -1.0f;
}

uint32_t jl_rt1064_count(int motor) { return motor >= 0 && motor < channels ? ch[motor].count : 0; }

void jl_rt1064_all_off(void)
{
	unsigned n;

	*JL_RT_NVIC_ICER(JL_RT_IRQ_ADC_ETC0) = 1u << (JL_RT_IRQ_ADC_ETC0 % 32u);
	*JL_RT_CCGR(4u) |= 0xFFu << 16;
	for (n = 1; n <= 4; n++)
		JL_RT_PWM(n)->OUTEN = 0;
}

void jl_rt1064_idle(int motor, bool (*step)(const jl_motor_sample *s))
{
	if (motor >= 0 && motor < channels)
		ch[motor].idle = step;
}

void jl_rt1064_gates(int motor, bool on)
{
	if (motor >= 0 && motor < channels)
		ch[motor].gates = on;
}

bool jl_rt1064_gates_on(int motor) { return motor >= 0 && motor < channels && ch[motor].gates; }

uint16_t jl_rt1064_aux(int motor) { return motor >= 0 && motor < channels ? ch[motor].aux : 0; }

uint8_t jl_rt1064_faults(int motor)
{
	return motor >= 0 && motor < channels ? (uint8_t)(JL_RT_PWM(ch[motor].hw->pwm)->FSTS >> 8 & 15u) : 0;
}
