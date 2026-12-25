/* The board has no main switch and no precharge. Only the 10 V for all gate drivers can be switched,
 * and nothing measures them. */
#include "board.h"
#include "board_pins.h"

/* What differs from the table in ecu_params.c. The amplifiers end at 16.5 A, and the gates of pump and separator
 * are slow (H18 in docs/REVIEW.md) */
#define PER_MOTOR(m) { m ".i_max", 12.0f }, { m ".i_trip", 15.0f }, { m ".i_start", 6.0f }, { m ".ident_i", 6.0f }, \
	{ m ".pwm_khz", 25.0f }, { m ".dead_ns", 700.0f }, { m ".duty_max", 0.9f }, { m ".v_min", 10.0f }
const ecu_standard board_standards[] = { PER_MOTOR("pump"), PER_MOTOR("separator"), { 0, 0.0f } };

static bool on;
static float t, low_t;

bool supply_step(const ecu_measure *m, float dt)
{
	float v;
	bool valid;

	(void)m;
	v = motors_v28(&valid);
	if (!on) {
		t = valid && v > 11.5f ? t + dt : 0.0f;
		if (t > 0.2f) {
			on = true;
			t = low_t = 0.0f;
		}
	} else {
		t += dt;
		low_t = !valid || v < 9.5f ? low_t + dt : 0.0f;      /* the 10 V go down with it */
		if (low_t > 0.03f) {
			on = false;
			t = 0.0f;
		}
	}
	jl_rt_write(PIN_GATE_10V_EN, on);
	return on && t > 0.1f;
}

const char *supply_error(void)
{
	bool valid;
	float v = motors_v28(&valid);

	return on ? 0 : !valid ? "the voltage of the 28 V bus cannot be measured" : v < 11.5f ? "battery voltage too low" : 0;
}

void board_texts(const char *text[BOARD_TEXTS], bool power_good)
{
	text[0] = power_good && !jl_rt_read(PIN_FUSE_FP) ? "the fuses of the pump are blown" : 0;
	text[1] = power_good && !jl_rt_read(PIN_FUSE_SP) ? "the fuses of the separator are blown" : 0;
	text[2] = power_good && !jl_rt_read(PIN_FUSE_VALVE) ? "the fuel valve has no voltage" : 0;
	text[3] = power_good && !jl_rt_read(PIN_FUSE_IGN) ? "the igniter has no voltage" : 0;
	text[4] = motors_late() ? "the motor control is not ready in time" : 0;
}
