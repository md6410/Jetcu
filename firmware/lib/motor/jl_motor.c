#include "jl_motor.h"

/* The speed loop and the supervision run at this interval. */
#define SLOW_DT 0.001f

/* --------------------------------------------------------- configuration */

static bool in_range(float v, float low, float high) { return v >= low && v <= high; }

const char *jl_motor_config_error(const jl_motor_config *c, const jl_motor_board *b)
{
	const float *f = (const float *)(const void *)c;
	unsigned i;

	for (i = 0; i < sizeof *c / sizeof *f; i++)
		if (!jl_finite(f[i]))
			return "a value is not a number";
	if (!(b->dt > 0.0f && b->pwm_dt > 0.0f && b->pwm_dt <= 1.01f * b->dt))
		return "board timing";
	if (b->one_shunt && (b->only_sum_i || !in_range(b->window, 0.2e-6f, 0.12f * b->pwm_dt) || !in_range(b->sample_time, 0.0f, b->window)))
		return "one shunt needs a lower PWM frequency or a faster current signal";
	if (!in_range(c->pole_pairs, 1.0f, 40.0f))
		return "pole_pairs";
	if (!in_range(c->i_max, 0.1f, 1000.0f) || !(c->i_max < c->i_trip))
		return "i_max must be below i_trip";
	if (!(c->i_trip <= b->sense_i_max))
		return "i_trip is beyond the current measuring range";
	if (!in_range(c->i_brake, 0.0f, c->i_max))
		return "i_brake";
	if (!(c->v_min > 0.0f && c->v_min < c->v_max))
		return "v_min must be below v_max";
	if (!in_range(c->duty_max, 0.5f, 1.0f - 2.0f * b->dead_time / b->pwm_dt))
		return "duty_max";
	if (!in_range(c->rpm_max, 1.0f, 1.0e6f))
		return "rpm_max";
	/* Fewer than about 7 control steps per electrical turn cannot be controlled. */
	if (c->mode != (float)JL_MODE_SIXSTEP && c->rpm_max * c->pole_pairs / 60.0f * b->dt > 0.15f)
		return "rpm_max is too fast for the control rate";
	if (!(c->i_start > 0.0f && c->i_start <= c->i_max && c->open_accel > 0.0f && c->open_max_s > 0.0f))
		return "start values";
	if (!(c->open_rpm > 0.0f && c->open_rpm < c->rpm_max))
		return "open_rpm must be below rpm_max";
	if (!(c->accel > 0.0f && c->decel > 0.0f && c->speed_bw > 0.0f && c->observer_gain > 0.0f))
		return "control values";
	if (!(c->mode == (float)JL_MODE_FOC || c->mode == (float)JL_MODE_SIXSTEP || c->mode == (float)JL_MODE_AUTO))
		return "mode";
	if (b->only_sum_i && c->mode != (float)JL_MODE_SIXSTEP)
		return "this output is fitted for six-step only, FOC needs the currents of the phases";
	if (c->mode != (float)JL_MODE_FOC) {
		if (!b->has_phase_v)
			return "six-step needs the phase voltages, which this output does not measure";
		if (c->mode == (float)JL_MODE_SIXSTEP && c->rpm_max > jl_sixstep_rpm_max(c, b))
			return "rpm_max is too fast for six-step at this control rate";
		if (!in_range(c->advance_deg, 0.0f, 25.0f))
			return "advance_deg";
		if (!in_range(c->start_duty, 0.01f, 0.5f))
			return "start_duty";
	}
	if (c->r < 0.0f || c->ld < 0.0f || c->lq < 0.0f || c->flux < 0.0f || c->j < 0.0f)
		return "motor data";
	return 0;
}

/* The zero crossing needs samples: five in each step at least */
float jl_sixstep_rpm_max(const jl_motor_config *c, const jl_motor_board *b)
{
	return jl_min(c->rpm_max, 2.0f / (c->pole_pairs * b->dt));
}

static bool have_motor_data(const jl_motor_config *c)
{
	return c->r > 0.0f && c->ld > 0.0f && c->lq > 0.0f && c->flux > 0.0f;
}

void jl_motor_derive(jl_motor *m)
{
	const jl_motor_config *c = &m->cfg;
	float w, bw = c->current_bw > 0.0f ? c->current_bw : 0.05f / m->board.dt;

	bw = jl_min(bw, 0.1f / m->board.dt);
	w = JL_TWO_PI * bw;
	m->kp_d = w * c->ld;                    /* the zero of the controller cancels the pole */
	m->kp_q = w * c->lq;                    /* of the winding */
	m->ki_dt_d = m->ki_dt_q = w * c->r * m->board.dt;
	m->lambda_i = c->flux > 0.0f ? 1.0f / c->flux : 0.0f;
	m->pp_rpm = 60.0f / (JL_TWO_PI * c->pole_pairs);
	m->k_filter = jl_lp_k(m->board.dt, 0.005f);
	/* Phase-locked loop, 80 Hz to 250 Hz wide depending on the control rate */
	w = JL_TWO_PI * jl_clamp(0.01f / m->board.dt, 80.0f, 250.0f);
	m->pll_kp = 1.4f * w;
	m->pll_ki = w * w;
	if (c->speed_kp > 0.0f) {
		m->kp_speed = c->speed_kp;
		m->ki_speed = c->speed_ki;
	} else {
		/* From the inertia: torque = 1.5 p flux i, so i = j dw/dt / (1.5 p flux) */
		float ws = JL_TWO_PI * c->speed_bw, kt = 1.5f * c->pole_pairs * c->flux;
		m->kp_speed = kt > 0.0f && c->j > 0.0f ? ws * c->j / kt * (JL_TWO_PI / 60.0f) :
			0.3f * c->i_max / c->rpm_max * c->speed_bw;
		m->ki_speed = 0.25f * ws * m->kp_speed;
	}
}

void jl_motor_init(jl_motor *m, const jl_motor_config *c, const jl_motor_board *b)
{
	static const jl_motor empty;
	*m = empty;
	m->board = *b;
	m->window = b->one_shunt ? b->window / b->pwm_dt : 0.0f;
	m->i_limit_scale = 1.0f;
	m->os_lo = 1;
	(void)jl_motor_configure(m, c);
}

bool jl_motor_configure(jl_motor *m, const jl_motor_config *c)
{
	if (jl_motor_running(m))
		return false;
	m->cfg = *c;
	m->config_error = jl_motor_config_error(c, &m->board);
	if (m->config_error) {
		m->state = JL_MOTOR_FAULT;
		m->fault = JL_MF_CONFIG;
	} else {
		if (m->fault == JL_MF_CONFIG)
			jl_motor_clear(m);
		jl_motor_derive(m);
	}
	return !m->config_error;
}

/* -------------------------------------------------------------- commands */

static void enter(jl_motor *m, jl_motor_state state)
{
	m->state = state;
	m->t = m->t_ok = m->t_bad = 0.0f;
}

static void reset_control(jl_motor *m)
{
	int i;
	if (m->slow_rpm > 0.0f)
		m->coast_w = m->omega;       /* it does not stop at once */
	m->coast_a = 9.0f;                   /* not known */
	m->xd_i = m->xq_i = m->id_ref = m->iq_ref = m->id_fw = 0.0f;
	m->va1 = m->vb1 = m->va2 = m->vb2 = 0.0f;
	m->theta = m->omega = m->open_theta = m->open_omega = m->open_lag = 0.0f;
	m->speed_ref = m->speed_i = m->slow_time = m->sum_lp = m->ground_time = 0.0f;
	m->clamped = m->tracking = m->os_split = m->os_still = false;
	m->os_ia = m->os_ib = m->os_t[0] = m->os_t[1] = 0.0f;
	m->os_width[0] = m->os_width[1] = m->os_width[2] = 0.0f;     /* no pattern yet */
	m->os_hi = 0;
	m->os_lo = 1;
	m->flux_mag = m->id = m->iq = m->vd = m->vq = m->rpm = m->slow_rpm = m->modulation = 0.0f;
	m->n = 0;
	for (i = 0; i < 6; i++)
		m->acc[i] = 0.0f;
}

static void start(jl_motor *m)
{
	if (m->state != JL_MOTOR_OFF || m->config_error)
		return;
	m->sixstep = m->cfg.mode == (float)JL_MODE_SIXSTEP || (m->cfg.mode == (float)JL_MODE_AUTO && !have_motor_data(&m->cfg));
	if (!m->sixstep && !have_motor_data(&m->cfg)) {
		m->config_error = "r, ld, lq and flux are missing: run the identification";
		jl_motor_trip(m, JL_MF_CONFIG);
		return;
	}
	m->tries = 0;
	m->starts++;
	reset_control(m);
	enter(m, JL_MOTOR_OFFSET);
}

void jl_motor_stop(jl_motor *m)
{
	m->ctrl = JL_CTRL_NONE;
	m->target = 0.0f;
	if (m->ident == JL_ID_RUNNING)
		m->ident = JL_ID_FAILED;
	if (jl_motor_running(m)) {
		reset_control(m);
		enter(m, JL_MOTOR_OFF);
	}
}

static void command(jl_motor *m, jl_motor_ctrl ctrl, float target)
{
	if (!(target > 0.0f) || !jl_finite(target)) {
		if (ctrl == JL_CTRL_CURRENT && jl_finite(target) && m->state == JL_MOTOR_RUN) {
			m->ctrl = ctrl;          /* braking */
			m->target = target;
			return;
		}
		jl_motor_stop(m);
		return;
	}
	if (m->state == JL_MOTOR_IDENT || m->ident == JL_ID_RUNNING)
		return;
	if (ctrl != m->ctrl && m->state == JL_MOTOR_RUN)
		m->speed_ref = m->slow_rpm;
	m->ctrl = ctrl;
	m->target = target;
	start(m);
}

void jl_motor_speed(jl_motor *m, float rpm) { command(m, JL_CTRL_SPEED, rpm); }
void jl_motor_current(jl_motor *m, float amps) { command(m, JL_CTRL_CURRENT, amps); }
void jl_motor_duty(jl_motor *m, float duty) { command(m, JL_CTRL_DUTY, duty); }

void jl_motor_clear(jl_motor *m)
{
	if (m->state != JL_MOTOR_FAULT)
		return;
	m->config_error = jl_motor_config_error(&m->cfg, &m->board);
	if (m->config_error)
		return;
	m->fault = JL_MF_NONE;
	m->ctrl = JL_CTRL_NONE;
	m->target = 0.0f;
	reset_control(m);
	enter(m, JL_MOTOR_OFF);
}

bool jl_motor_identify(jl_motor *m)
{
	if (m->board.only_sum_i || m->state != JL_MOTOR_OFF || !(m->cfg.ident_i > 0.0f && m->cfg.ident_i <= m->cfg.i_max &&
	    m->cfg.ident_rpm > 0.0f && m->cfg.ident_rpm <= m->cfg.rpm_max))
		return false;
	reset_control(m);
	m->ident = JL_ID_RUNNING;
	m->sixstep = false;
	m->ctrl = JL_CTRL_NONE;
	m->tries = 1000;                 /* no silent repetition */
	m->id_step = 0;
	m->id_v = 0.0f;
	enter(m, JL_MOTOR_OFFSET);
	return true;
}

void jl_motor_trip(jl_motor *m, jl_motor_fault f)
{
	bool lost = f == JL_MF_START || f == JL_MF_STALL, retry = lost && (float)m->tries < m->cfg.retries &&
		m->ident != JL_ID_RUNNING;

	/* A short circuit stops the motor in six-step too, and then for good */
	if (m->cfg.mode == (float)JL_MODE_AUTO && !m->sixstep && (lost || f == JL_MF_OVERCURRENT) && m->ident != JL_ID_RUNNING) {
		m->sixstep = true;
		m->fallbacks++;
		m->tries = -1;
		retry = true;
	}

	m->trips++;
	if (m->ident == JL_ID_RUNNING)
		m->ident = JL_ID_FAILED;
	reset_control(m);
	if (retry) {
		m->tries++;
		enter(m, JL_MOTOR_WAIT);
	} else {
		m->fault = f;
		enter(m, JL_MOTOR_FAULT);
	}
}

const char *jl_motor_fault_name(jl_motor_fault f)
{
	static const char *const name[] = {
		"none", "configuration", "hardware trip", "overcurrent", "ground fault", "supply too low",
		"supply too high", "current sensor", "phase open", "start failed", "stall", "identification",
		"bad input"
	};
	return (unsigned)f < sizeof name / sizeof *name ? name[f] : "?";
}

/* ----------------------------------------------------------------- slow */

static float current_limit(const jl_motor *m)
{
	float limit = m->cfg.i_max * m->i_limit_scale;

	if (m->cfg.ibus_max > 0.0f && m->vq > 0.05f * m->vbus)
		limit = jl_min(limit, (m->cfg.ibus_max * m->vbus / 1.5f - m->vd * m->id) / m->vq);
	return jl_max(limit, 0.0f);
}

/* Speed loop, field weakening and heating, once per millisecond. */
void jl_motor_slow(jl_motor *m, float dt)
{
	const jl_motor_config *c = &m->cfg;
	float limit = current_limit(m), brake, i, i2 = m->id * m->id + m->iq * m->iq;

	if (c->i_cont > 0.0f && c->i_cont_s > 0.0f) {
		/* 0 cold, 1 at the temperature that the continuous current gives */
		jl_lp(&m->heat, i2 / (c->i_cont * c->i_cont), dt / c->i_cont_s);
		m->i_limit_scale = jl_clamp(jl_max(c->i_cont / c->i_max, (1.05f - m->heat) * 10.0f), 0.0f, 1.0f);
	}
	brake = c->i_brake;
	if (c->v_brake > 0.0f)
		brake *= jl_clamp((c->v_brake - m->vbus) / (0.05f * c->v_brake), 0.0f, 1.0f);

	jl_lp(&m->slow_rpm, m->omega * m->pp_rpm, 0.3f);
	m->power = 1.5f * (m->vd * m->id + m->vq * m->iq);
	m->ibus = m->vbus > 1.0f ? m->power / m->vbus : 0.0f;
	m->efficiency = m->power > 0.01f ? jl_clamp(1.0f - 1.5f * c->r * i2 / m->power, 0.0f, 1.0f) : 0.0f;

	if (m->state != JL_MOTOR_RUN)
		return;
	jl_ident_run(m, dt);
	if (m->state != JL_MOTOR_RUN)
		return;

	if (m->ctrl == JL_CTRL_CURRENT) {
		i = jl_clamp(m->target, -brake, limit);
		if (m->slow_rpm > c->rpm_max)            /* the load is gone */
			i = jl_min(i, jl_clamp((c->rpm_max * 1.03f - m->slow_rpm) / (0.03f * c->rpm_max), 0.0f, 1.0f) * limit);
	} else {
		float want = m->target, error, p;
		if (m->ctrl == JL_CTRL_DUTY)             /* the speed at which this voltage is needed */
			want = jl_min(m->target, 1.0f) * c->duty_max * m->vbus * JL_1_SQRT3 * m->lambda_i * m->pp_rpm;
		want = jl_clamp(want, c->open_rpm, c->rpm_max);
		m->speed_ref = want > m->speed_ref ? jl_min(m->speed_ref + c->accel * dt, want) :
			jl_max(m->speed_ref - c->decel * dt, want);
		error = m->speed_ref - m->omega * m->pp_rpm;
		p = m->kp_speed * error;
		i = jl_clamp(p + m->speed_i, -brake, limit);
		/* Integrate only toward the inside of the limits */
		if (i == p + m->speed_i || (error > 0.0f) == (i < 0.0f))
			m->speed_i += m->ki_speed * error * dt;
		m->speed_i = jl_clamp(m->speed_i, -brake, limit);
		/* Do not let the ramp run away from a motor that cannot follow */
		if (i >= limit && error > 0.05f * c->rpm_max)
			m->speed_ref = m->omega * m->pp_rpm + 0.05f * c->rpm_max;
	}

	/* The share of the current that uses the reluctance torque */
	{
		float id = 0.0f, dl = c->lq - c->ld;
		if (c->mtpa > 0.0f && dl > 0.05f * c->lq && i > 0.0f)
			id = (c->flux - jl_sqrt(c->flux * c->flux + 8.0f * dl * dl * i * i)) / (4.0f * dl);
		if (c->ifw_max > 0.0f) {
			/* Close to the end of the voltage: weaken the field */
			m->id_fw += (0.95f - m->modulation) * 20.0f * c->ifw_max * dt;
			m->id_fw = jl_clamp(m->id_fw, -c->ifw_max, 0.0f);
		}
		id = jl_max(id + m->id_fw, -0.9f * c->i_max);
		m->id_ref = jl_ramp(m->id_ref, id, c->i_max * dt * 50.0f);
		if (i * i + id * id > limit * limit && limit > 0.0f) {
			float rest = jl_sqrt(limit * limit - jl_min(id * id, limit * limit));
			i = i > 0.0f ? rest : -rest;
		}
		m->iq_ref = i;
	}
}

/* ----------------------------------------------------------------- fast */

/* Flux observer. The rotor flux is the integral of the voltage behind R, minus
 * L i, and its size is known: that knowledge holds the integrator in place.
 * Works from a few percent of the rated speed up, without any tuning per motor. */
JL_FAST static void observe(jl_motor *m, float ia, float ib)
{
	const jl_motor_config *c = &m->cfg;
	float dt = m->board.dt, l = c->lq, flux = c->flux + (c->ld - c->lq) * m->id;
	float ea, eb, err, gain, mag, s, co, q;

	flux = jl_max(flux, 0.3f * c->flux);
	/* The voltage that was on the motor between the last two samples was
	 * calculated two steps ago. */
	m->xa += (m->va2 - c->r * ia) * dt;
	m->xb += (m->vb2 - c->r * ib) * dt;
	ea = m->xa - l * ia;
	eb = m->xb - l * ib;
	err = 1.0f - (ea * ea + eb * eb) / (flux * flux);
	gain = c->observer_gain * (50.0f + 0.25f * jl_abs(m->omega)) * dt;
	err = jl_clamp(err * jl_min(gain, 0.3f), -0.5f, 0.5f);
	m->xa += ea * err;
	m->xb += eb * err;
	ea = m->xa - l * ia;
	eb = m->xb - l * ib;

	mag = jl_sqrt(ea * ea + eb * eb);
	jl_lp(&m->flux_mag, mag, 10.0f * m->k_filter > 1.0f ? 1.0f : 10.0f * m->k_filter);
	jl_sincos(m->theta + m->omega * dt, &s, &co);
	q = mag > 1.0e-9f ? (eb * co - ea * s) / mag : 0.0f;
	m->omega += m->pll_ki * q * dt;
	m->theta = jl_wrap(m->theta + (m->omega + m->pll_kp * q) * dt);
}

/* Voltage vector (stationary frame) to three duty cycles. */
JL_FAST static void modulate(jl_motor *m, float va, float vb, const float i[3], bool compensate, jl_motor_output *o)
{
	float inv = m->vbus > 1.0f ? 1.0f / m->vbus : 0.0f, d[3], hi, lo, offset, span, top = m->cfg.duty_max;
	int k;

	d[0] = va * inv;
	d[1] = (-0.5f * va + 0.5f * JL_SQRT3 * vb) * inv;
	d[2] = (-0.5f * va - 0.5f * JL_SQRT3 * vb) * inv;
	if (compensate && m->board.dead_time > 0.0f) {
		/* During the dead time the current decides on the voltage, not the PWM */
		float lost = 0.5f * m->board.dead_time / m->board.pwm_dt, soft = 1.0f / (0.02f * m->cfg.i_max + 0.05f);
		for (k = 0; k < 3; k++)
			d[k] += lost * jl_clamp(i[k] * soft, -1.0f, 1.0f);
	}
	hi = jl_max(d[0], jl_max(d[1], d[2]));
	lo = jl_min(d[0], jl_min(d[1], d[2]));
	span = hi - lo;
	if (m->cfg.pwm_mode == (float)JL_PWM_CONTINUOUS)
		m->clamped = false;
	else if (m->cfg.pwm_mode == (float)JL_PWM_CLAMPED)
		m->clamped = true;
	else
		m->clamped = span > (m->clamped ? 0.35f : 0.45f);
	/* Clamping to the low side keeps the shunts conducting, so the measurement stays good */
	offset = m->clamped ? -lo : 0.5f - 0.5f * (hi + lo);
	if (m->board.one_shunt) {
		top = jl_oneshunt_duty_max(m);
		offset = jl_oneshunt_offset(m, d, hi, lo, offset);
	}
	for (k = 0; k < 3; k++) {
		o->duty[k] = jl_clamp(d[k] + offset, 0.0f, top);
		o->leg[k] = JL_LEG_PWM;
	}
	if (m->board.one_shunt)
		jl_oneshunt_pattern(m, o);
}

static float voltage_limit(const jl_motor *m)
{
	float d = m->board.one_shunt ? jl_oneshunt_duty_max(m) : m->cfg.duty_max;
	if (m->cfg.pwm_mode == (float)JL_PWM_CONTINUOUS)
		d = 2.0f * d - 1.0f;
	return d * m->vbus * JL_1_SQRT3;
}

/* Current controllers in the frame at angle th. Returns the voltage in the
 * stationary frame, turned forward to the middle of the period in which it acts. */
JL_FAST static void control_current(jl_motor *m, float ia, float ib, float th, float w, bool feed_forward,
	float *va, float *vb)
{
	const jl_motor_config *c = &m->cfg;
	float s, co, id, iq, ed, eq, vd, vq, limit, sat_d, sat_q, rest;

	jl_sincos(th, &s, &co);
	id = ia * co + ib * s;
	iq = ib * co - ia * s;
	ed = m->id_ref - id;
	eq = m->iq_ref - iq;
	vd = m->kp_d * ed + m->xd_i;
	vq = m->kp_q * eq + m->xq_i;
	if (feed_forward) {
		vd -= w * c->lq * m->iq_ref;
		vq += w * (c->ld * m->id_ref + c->flux);
	}
	limit = voltage_limit(m);
	sat_d = jl_clamp(vd, -0.95f * limit, 0.95f * limit);
	rest = jl_sqrt(limit * limit - sat_d * sat_d);
	sat_q = jl_clamp(vq, -rest, rest);
	/* The integrators see the voltage that was really possible */
	m->xd_i += m->ki_dt_d * ed + (sat_d - vd) * 0.1f;
	m->xq_i += m->ki_dt_q * eq + (sat_q - vq) * 0.1f;

	jl_lp(&m->id, id, m->k_filter);
	jl_lp(&m->iq, iq, m->k_filter);
	jl_lp(&m->vd, sat_d, m->k_filter);
	jl_lp(&m->vq, sat_q, m->k_filter);
	if (limit > 0.0f)
		jl_lp(&m->modulation, jl_sqrt(sat_d * sat_d + sat_q * sat_q) / limit, m->k_filter);

	jl_sincos(th + 1.5f * w * m->board.dt, &s, &co);
	*va = sat_d * co - sat_q * s;
	*vb = sat_d * s + sat_q * co;
}

/* From the forced frame to the rotor's frame, without a step in the voltage. */
static void hand_over(jl_motor *m, float ia, float ib)
{
	const jl_motor_config *c = &m->cfg;
	float s, co, id, iq, vd, vq;

	jl_sincos(m->theta, &s, &co);
	id = ia * co + ib * s;
	iq = ib * co - ia * s;
	jl_sincos(m->theta + 1.5f * m->omega * m->board.dt, &s, &co);
	vd = m->va1 * co + m->vb1 * s;
	vq = m->vb1 * co - m->va1 * s;
	m->id_ref = id;
	m->iq_ref = jl_clamp(iq, 0.0f, c->i_max);
	m->xd_i = vd + m->omega * c->lq * m->iq_ref;
	m->xq_i = vq - m->omega * (c->ld * m->id_ref + c->flux);
	m->id = id;
	m->iq = iq;
	m->speed_i = m->iq_ref;
	m->speed_ref = m->slow_rpm = m->omega * m->pp_rpm;
	enter(m, JL_MOTOR_RUN);
}

static void seed_observer(jl_motor *m, float th, float ia, float ib)
{
	float s, co;
	jl_sincos(th, &s, &co);
	m->xa = m->cfg.flux * co + m->cfg.lq * ia;
	m->xb = m->cfg.flux * s + m->cfg.lq * ib;
	m->theta = th;
	m->flux_mag = m->cfg.flux;
}

/* Two shunts are enough. The third checks for a ground fault, and replaces a
 * phase whose low side conducts too briefly for its amplifier to settle. */
JL_FAST static bool read_currents(jl_motor *m, const jl_motor_sample *s, const float last[3], float i[3])
{
	float worst = 1.0f - m->board.min_low / m->board.pwm_dt, sum;
	int k, bad = -1, n_bad = 0;

	for (k = 0; k < 3; k++) {
		i[k] = s->i[k] - m->offset[k];
		if (last[k] > worst) {
			if (bad < 0 || last[k] > last[bad])
				bad = k;
			n_bad++;
		}
	}
	if (n_bad) {
		i[bad] = -i[(bad + 1) % 3] - i[(bad + 2) % 3];
	} else {
		sum = i[0] + i[1] + i[2];
		m->sum_lp += (sum - m->sum_lp) * 0.05f;
		for (k = 0; k < 3; k++)
			i[k] -= sum / 3.0f;
		if (m->cfg.i_ground_trip > 0.0f && jl_abs(m->sum_lp) > m->cfg.i_ground_trip)
			m->ground_time += m->board.dt;
		else
			m->ground_time = 0.0f;
	}
	m->i_peak = jl_max(jl_max(jl_abs(i[0]), jl_abs(i[1])), jl_abs(i[2]));
	return m->i_peak <= m->cfg.i_trip;
}

static void bridge_off(jl_motor_output *o)
{
	int k;
	for (k = 0; k < 3; k++) {
		o->duty[k] = 0.0f;
		o->leg[k] = o->next[k] = JL_LEG_OFF;
		o->shift[k] = 0.0f;
	}
	o->sample[0] = JL_ONESHUNT_IDLE;
	o->sample[1] = 0.0f;
	o->commutate_in = -1.0f;
	o->sample_high = false;
}

/* Speed of a motor that turns with the bridge off, from the angle of its voltage. The
 * common part of the three wires does not matter. The average over a turn is exact even
 * if a rectifier cuts the tops off. */
JL_FAST static void coast(jl_motor *m, const float v[3])
{
	float a = (2.0f * v[0] - v[1] - v[2]) * (1.0f / 3.0f), b = (v[1] - v[2]) * JL_1_SQRT3, w = 0.0f, angle;
	/* The diodes cut a part of low voltages away, so the angle moves unevenly: average over 3 turns */
	float t = jl_clamp(3.0f * JL_TWO_PI / (jl_abs(m->coast_w) + 1.0f), 0.004f, 0.05f);

	if (a * a + b * b > 0.25f) {
		angle = jl_atan2(b, a);
		w = m->coast_a > 4.0f ? m->coast_w : jl_wrap(angle - m->coast_a) / m->board.dt;
		m->coast_a = angle;
	}
	jl_lp(&m->coast_w, w, m->board.dt / t);
	m->rpm = jl_abs(m->coast_w) * m->pp_rpm;
}

static void swap_bc(float v[3]) { float t = v[1]; v[1] = v[2]; v[2] = t; }

JL_FAST void jl_motor_step(jl_motor *m, const jl_motor_sample *in, jl_motor_output *o)
{
	const jl_motor_config *c = &m->cfg;
	jl_motor_sample s = *in;
	float dt = m->board.dt, i[3], last[3], ia, ib, va = 0.0f, vb = 0.0f;
	bool reverse = c->reverse > 0.0f, compensate = true, current_ok;
	int k;

	if (reverse) {
		swap_bc(s.i);
		swap_bc(s.v);
	}
	for (k = 0; k < 3; k++)
		last[k] = m->state == JL_MOTOR_OFF || m->state == JL_MOTOR_OFFSET ? 0.0f : jl_max(m->acc[k], m->acc[k + 3]);
	bridge_off(o);

	if (m->board.one_shunt) {
		s.i[0] = s.dc[0];
		s.i[1] = s.dc[1];
		s.i[2] = 0.0f;
	}
	if (!jl_finite(s.i[0] + s.i[1] + s.i[2] + s.vbus)) {
		if (jl_motor_running(m))
			jl_motor_trip(m, JL_MF_SIGNAL);
		return;
	}
	if (m->n == 0 && m->state <= JL_MOTOR_OFFSET)
		m->vbus = s.vbus;
	jl_lp(&m->vbus, s.vbus, jl_lp_k(dt, 0.0002f));
	if (m->board.has_phase_v && (m->state <= JL_MOTOR_OFFSET || m->state >= JL_MOTOR_WAIT) && jl_finite(s.v[0] + s.v[1] + s.v[2]))
		coast(m, s.v);

	if (m->state == JL_MOTOR_OFF || m->state == JL_MOTOR_FAULT) {
		m->i_peak = m->ibus = m->power = 0.0f;
		m->heat *= 1.0f - (c->i_cont_s > 0.0f ? dt / c->i_cont_s : 1.0f);
		return;
	}
	if (s.hw_trip) {
		jl_motor_trip(m, JL_MF_HARDWARE);
		return;
	}
	if (m->vbus > c->v_max) {
		jl_motor_trip(m, JL_MF_OVERVOLTAGE);
		return;
	}
	if (m->vbus < c->v_min && m->state != JL_MOTOR_WAIT) {
		m->t_bad += dt;
		if (m->t_bad > 0.002f) {
			jl_motor_trip(m, JL_MF_UNDERVOLTAGE);
			return;
		}
	} else {
		m->t_bad = 0.0f;
	}
	m->t += dt;

	if (m->state == JL_MOTOR_WAIT) {
		if (m->t > (m->tries > 0 ? 0.3f : 0.05f))     /* the change to six-step has to be quick */
			enter(m, JL_MOTOR_OFFSET);
		return;
	}
	if (m->state == JL_MOTOR_OFFSET) {
		/* Bridge off, no current: what the amplifiers show now is their error */
		for (k = 0; k < 3; k++)
			m->acc[k] += s.i[k];
		m->n++;
		/* Nearly equal high voltages at all three wires: not a motor that turns, but the
		 * currents instead of the voltages at these inputs, or a shorted high side. */
		if (m->sixstep) {
			float hi = jl_max(jl_max(s.v[0], s.v[1]), s.v[2]), lo = jl_min(jl_min(s.v[0], s.v[1]), s.v[2]);
			if (lo > 0.3f * m->vbus && hi - lo < 0.05f * m->vbus)
				m->t_ok += dt;
		}
		if (m->t < 0.02f)
			return;
		if (m->t_ok > 0.018f) {
			jl_motor_trip(m, JL_MF_OFFSET);
			return;
		}
		m->t_ok = 0.0f;
		for (k = 0; k < 3; k++) {
			m->offset[k] = m->acc[k] / (float)m->n;
			m->acc[k] = m->acc[k + 3] = 0.0f;
		}
		for (k = 0; k < 3; k++)
			if (jl_abs(m->offset[k]) > 0.05f * m->board.sense_i_max) {
				jl_motor_trip(m, JL_MF_OFFSET);
				return;
			}
		if (m->ident == JL_ID_RUNNING) {
			enter(m, JL_MOTOR_IDENT);
		} else if (m->sixstep) {
			enter(m, JL_MOTOR_ALIGN);
			jl_sixstep_start(m);
		} else {
			enter(m, c->catch_spinning > 0.0f ? JL_MOTOR_CATCH : JL_MOTOR_ALIGN);
		}
		return;
	}

	if (m->sixstep && m->state != JL_MOTOR_IDENT) {
		jl_sixstep_step(m, &s, o);
		if (reverse) {
			jl_leg l = o->leg[1];
			swap_bc(o->duty);
			swap_bc(o->shift);
			o->leg[1] = o->leg[2];
			o->leg[2] = l;
			l = o->next[1];
			o->next[1] = o->next[2];
			o->next[2] = l;
		}
		return;
	}

	if (m->board.one_shunt) {
		jl_oneshunt_read(m, &s, m->state == JL_MOTOR_RUN || m->state == JL_MOTOR_CATCH ? m->omega : m->open_omega, i);
		m->i_peak = jl_max(jl_max(jl_abs(i[0]), jl_abs(i[1])), jl_abs(i[2]));
		current_ok = m->i_peak <= c->i_trip && (s.late || jl_max(jl_abs(s.dc[0] - m->offset[0]), jl_abs(s.dc[1] - m->offset[1])) <= c->i_trip);
	} else {
		current_ok = read_currents(m, &s, last, i);
	}
	if (!current_ok) {
		jl_motor_trip(m, JL_MF_OVERCURRENT);
		return;
	}
	if (m->ground_time > 0.002f) {
		jl_motor_trip(m, JL_MF_GROUND);
		return;
	}
	ia = i[0];
	ib = (i[1] - i[2]) * JL_1_SQRT3;

	/* A fast motor on a slow controller: at 0 the observer rests, else it follows */
	if (m->state != JL_MOTOR_IDENT && m->state != JL_MOTOR_ALIGN)
		observe(m, ia, ib);
	m->tracking = m->flux_mag > 0.6f * c->flux && m->flux_mag < 1.5f * c->flux;

	m->slow_time += dt;
	if (m->slow_time >= SLOW_DT) {
		jl_motor_slow(m, m->slow_time);
		m->slow_time = 0.0f;
		if (m->state == JL_MOTOR_OFF)    /* the identification has finished */
			return;
	}

	switch (m->state) {
	case JL_MOTOR_CATCH:
		/* Zero current: the voltage that this takes is the back-EMF */
		if (m->t <= 1.5f * dt)
			seed_observer(m, 0.0f, 0.0f, 0.0f);
		m->id_ref = m->iq_ref = 0.0f;
		control_current(m, ia, ib, m->theta, m->omega, false, &va, &vb);
		if (m->tracking && m->omega * m->pp_rpm > c->open_rpm)
			m->t_ok += dt;
		else
			m->t_ok = 0.0f;
		if (m->t_ok > 0.03f) {
			hand_over(m, ia, ib);
		} else if (m->t > 0.08f) {
			m->xd_i = m->xq_i = 0.0f;
			enter(m, JL_MOTOR_ALIGN);
		}
		break;

	case JL_MOTOR_ALIGN: {
		/* From two sides, because a rotor that stands exactly opposite feels no
		 * pull. Only the current is ramped by the controller; across it the winding
		 * is shorted, which brakes the swinging of the rotor. */
		float w = 150.0f * dt * (c->r + 1.0e-4f), s1, c1;
		m->id_ref = c->i_start * jl_min(m->t / (0.25f * c->align_s + dt), 1.0f);
		jl_sincos(m->t < 0.4f * c->align_s ? -0.5f * JL_PI : 0.0f, &s1, &c1);
		jl_lp(&m->id, ia * c1 + ib * s1, m->k_filter);
		m->xd_i = jl_clamp(m->xd_i + w * (m->id_ref - m->id), 0.0f, voltage_limit(m));
		va = m->xd_i * c1;
		vb = m->xd_i * s1;
		if (m->t >= c->align_s) {
			if (m->id < 0.5f * c->i_start) {
				jl_motor_trip(m, JL_MF_PHASE);   /* voltage and no current */
				bridge_off(o);
				return;
			}
			m->open_theta = m->open_omega = m->omega = 0.0f;
			m->open_lag = 0.0f;
			seed_observer(m, 0.0f, ia, ib);
			enter(m, JL_MOTOR_OPEN);
		}
		break;
	}

	case JL_MOTOR_OPEN: {
		float top = c->open_rpm / m->pp_rpm, lag, emf = m->open_omega * c->flux;
		m->open_omega = jl_min(m->open_omega + c->open_accel / m->pp_rpm * dt, top);
		/* The back-EMF along the current shows how far the rotor lags. Giving way to
		 * a changing lag damps the swinging about the turning field. */
		lag = emf > 0.0f ? jl_clamp((m->vd - c->r * c->i_start) / jl_max(emf, 0.02f * m->vbus), -1.0f, 1.0f) : 0.0f;
		jl_lp(&m->open_lag, lag, jl_lp_k(dt, 0.1f));
		m->open_theta = jl_wrap(m->open_theta + (m->open_omega -
			jl_clamp(120.0f * (lag - m->open_lag), -0.3f * m->open_omega, 0.3f * m->open_omega)) * dt);
		m->id_ref = c->i_start;
		m->iq_ref = 0.0f;
		control_current(m, ia, ib, m->open_theta, m->open_omega, false, &va, &vb);
		if (m->open_omega >= top && m->tracking && jl_abs(m->omega - m->open_omega) < 0.2f * top)
			m->t_ok += dt;
		else
			m->t_ok = 0.0f;
		if (m->t_ok > 0.02f) {
			hand_over(m, ia, ib);
		} else if (m->t > c->open_max_s + c->open_rpm / c->open_accel) {
			jl_motor_trip(m, JL_MF_START);
			bridge_off(o);
			return;
		}
		break;
	}

	case JL_MOTOR_RUN: {
		bool lost = !m->tracking || m->omega * m->pp_rpm < 0.3f * c->open_rpm;
		control_current(m, ia, ib, m->theta, m->omega, true, &va, &vb);
		/* a lost observer may swing through good values for a moment */
		m->t_ok = lost ? m->t_ok + dt : jl_max(m->t_ok - 0.25f * dt, 0.0f);
		if (m->t_ok > 0.03f) {
			jl_motor_trip(m, JL_MF_STALL);
			bridge_off(o);
			return;
		}
		if (m->t > 2.0f)
			m->tries = 0;
		break;
	}

	case JL_MOTOR_IDENT:
		compensate = false;
		jl_ident_step(m, ia, ib, &va, &vb);
		if (m->state != JL_MOTOR_IDENT && m->state != JL_MOTOR_OPEN)
			return;
		break;

	default:
		return;
	}
	/* Before the observer is right, something else knows the speed better */
	m->rpm = m->state == JL_MOTOR_OPEN ? m->open_omega * m->pp_rpm :
		(m->state == JL_MOTOR_CATCH ? jl_max(m->slow_rpm, jl_abs(m->coast_w) * m->pp_rpm) : m->slow_rpm);

	modulate(m, va, vb, i, compensate, o);
	m->va2 = m->va1;
	m->vb2 = m->vb1;
	m->va1 = va;
	m->vb1 = vb;
	for (k = 0; k < 3; k++) {
		m->acc[k + 3] = m->acc[k];
		m->acc[k] = o->duty[k];
	}
	if (reverse) {
		swap_bc(o->duty);
		swap_bc(o->shift);
	}
	m->n++;
}

/* ----------------------------------------------------------- servo input */

float jl_servo_update(jl_servo_in *in, float pulse_us, bool fresh, float dt)
{
	float x;

	if (!fresh || !(pulse_us > 500.0f && pulse_us < 2500.0f)) {
		in->age_s += dt;
		if (in->age_s > in->timeout_s) {
			in->armed = false;           /* signal lost: stop, and arm again */
			in->low_s = 0.0f;
			in->value = 0.0f;
		}
		return in->armed ? in->value : 0.0f;
	}
	in->age_s = 0.0f;
	x = jl_clamp((pulse_us - in->min_us) / (in->max_us - in->min_us), 0.0f, 1.0f);
	if (!in->armed) {
		in->low_s = x < 0.02f ? in->low_s + dt : 0.0f;
		in->armed = in->low_s >= 1.0f;
	}
	in->value = x < 0.02f ? 0.0f : x;
	return in->armed ? in->value : 0.0f;
}
