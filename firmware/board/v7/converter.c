#include "board.h"
#include "mcu/rt1064/jl_rt.h"
#include "power/port/rt1064/jl_buck_rt1064.h"

#define COUNT (3.3f / 4096.0f)
#define HOT 95.0f                    /* less current from here on, nothing at TOO_HOT */
#define TOO_HOT 110.0f

/* In the interrupt. The starter is the generator: its three low sides short it */
static void short_generator(bool on) { jl_rt1064_short(STARTER, on); }

static const jl_buck_rt1064 hw = {
	4, 3, 80000, 2, 9500, 120, 100, 200,
	4, 8, 4, 9,                          /* channels: BK_I1 and V_BUS, BK_I2 and V_28 */
	0, 1, 2, 3,                          /* TRIP_BK, TRIP_REV, TRIP_12V, TRIP_OV */
	COUNT / (20.0f * 0.001f), 2048.0f, COUNT * 102.0f / 2.2f, COUNT * 107.68f / 7.68f, short_generator
};

static jl_buck buck;
static jl_buck_config used;
static float trim = 1.0f, fault_s, calm_s;
static jl_buck_mode before;

static jl_buck_board board(void)
{
	jl_buck_board b;

	jl_buck_rt1064_board(&hw, &b);
	b.l = 22e-6f;
	b.c_out = 2.1e-3f;                   /* without the battery, some of the five 470 uF aged */
	b.i_peak = 26.5f;                    /* TRIP_BK: 29 A, at its lowest 26.5 A */
	b.refresh = 2e-6f;
	b.refresh_every = 1e-3f;
	b.charge_s = 0.8e-3f;
	return b;
}

static jl_buck_config config(const ecu_settings *s)
{
	jl_buck_config c;

	c.v_out = s->out_v / trim;
	c.i_max = s->out_i_max;
	c.i_pass_max = 50.0f;
	c.v_in_min = s->engine.gen_min_v;
	c.v_in_max = 105.0f;                 /* TRIP_OV at 110 V */
	c.v_out_max = 30.5f;                 /* TRIP_OV at 33 V */
	c.v_out_min = 14.0f;
	c.soft_s = 0.02f;
	return c;
}

const char *converter_check(const ecu_settings *s, const jl_rt1064_motor *motors)
{
	jl_buck_board b = board();
	jl_buck_config c = config(s);

	c.v_out = s->out_v;
	if (c.v_out < 24.0f || c.v_out > 28.8f)
		return "power.out_v: this board needs 24 to 28.8 V";
	if (c.i_max > 36.0f)                 /* with more, the ripple of a weak inductor reaches TRIP_BK */
		return "power.out_i_max: this board allows up to 36 A";
	return motors ? jl_buck_rt1064_check(&hw, motors, ECU_MOTORS, jl_rt_ipg_hz) : jl_buck_config_error(&c, &b);
}

void converter_init(const ecu_settings *s)
{
	jl_buck_board b = board();

	used = config(s);
	jl_buck_init(&buck, &used, &b);
	jl_buck_rt1064_use(&hw, &buck);
}

bool converter_busy(void) { return buck.state != JL_BUCK_STOPPED && buck.state != JL_BUCK_FAULT; }
bool converter_passing(void) { return jl_buck_passing(&buck); }
float converter_amps(void) { return buck.i_out; }
uint32_t converter_count(void) { return jl_buck_rt1064_count(); }
uint8_t converter_trips(void) { return jl_buck_rt1064_faults(); }

/* A shorted MOSFET does not repair itself. Everything else gets a new try with the next command */
static bool for_good(void) { return buck.fault == JL_BF_CURRENT_OFF || buck.fault == JL_BF_CONFIG; }

const char *converter_error(void)
{
	switch (buck.fault) {
	case JL_BF_NONE: return 0;
	case JL_BF_CURRENT_OFF: return "converter: current although it is off, a MOSFET is broken";
	case JL_BF_OVERCURRENT: return "converter off: too much current";
	case JL_BF_REVERSE: return "converter off: reverse current";
	case JL_BF_OUTPUT_SHORT: return "converter off: short circuit on the 28 V side";
	case JL_BF_OUTPUT_HIGH: return "converter off: the 28 V side is too high";
	case JL_BF_INPUT_HIGH: return "converter off: the generator voltage is too high, the generator is shorted";
	default: return "converter off: wrong settings or signals";
	}
}

bool converter_no_starter(void)
{
	return for_good() || buck.short_input || (buck.fault && before == JL_BUCK_PASS);
}

const char *converter_lock(void)
{
	return for_good() ? converter_error() : buck.short_input ? "start refused: the generator is still shorted" : 0;
}

void converter_step(const ecu_settings *s, bool starter, bool generator, const ecu_measure *m, float dt)
{
	jl_buck_mode want = starter ? JL_BUCK_PASS : generator ? JL_BUCK_DOWN : JL_BUCK_OFF;
	float t = m->t_converter.value, v = buck.v_out, amps = jl_rt1064_short_amps(STARTER);
	jl_buck_config c;
	bool clear = false;
	uint32_t lock;

	/* The battery monitor measures better than the processor: correct the 28 V with it */
	if (m->battery_v.valid && m->battery_v.value > 18.0f && v > 18.0f && want != JL_BUCK_PASS)
		trim += (jl_clamp(m->battery_v.value / v, 0.95f, 1.05f) - trim) * jl_lp_k(dt, 5.0f);

	/* The short ends when the engine has nearly stopped */
	calm_s = buck.short_input && want == JL_BUCK_OFF && amps >= 0.0f && amps < 5.0f ? calm_s + dt : 0.0f;
	if (calm_s > 1.0f)
		clear = !for_good();
	fault_s = buck.fault ? fault_s + dt : 0.0f;
	if (want != before && want != JL_BUCK_OFF && fault_s > 1.0f && !for_good() && !buck.short_input)
		clear = true;
	before = want;

	c = config(s);
	lock = jl_rt_lock();
	if (clear)
		jl_buck_clear(&buck);
	if (c.v_out > used.v_out + 0.02f || c.v_out < used.v_out - 0.02f || c.i_max != used.i_max || c.v_in_min != used.v_in_min)
		if (jl_buck_configure(&buck, &c))
			used = c;
	/* Without the sensor: half */
	jl_buck_derate(&buck, m->t_converter.valid ? (TOO_HOT - t) / (TOO_HOT - HOT) : 0.5f);
	jl_buck_command(&buck, want);
	jl_rt_unlock(lock);
}
