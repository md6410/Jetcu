#include "board.h"
#include "board_pins.h"

#define VOLT (3.3f / 4096.0f)
#define EGT_GAIN 83.0f                       /* R139 82 k, R138 1 k */
/* As drawn R144 is 284 k: the gain of 285 puts the output at its upper end at every temperature. With 20 k:
 * 1.2 to 2.6 V for 80 to 160 ohm. PT100 parallel to R140 1 k, below 3.3 k and 22 ohm at the 3.3 V of the ADC */
#define CIT_GAIN 21.0f
#define CIT_ABOVE 3322.0f
#define CIT_PARALLEL 1000.0f
#define FULL 4000.0f                         /* counts: at the end of the range. An open thermocouple is pulled there */

static jl_rt_spi_device imu_spi = { 1, PIN_ICM_CS, 3, 20000000u, 0x80, 0 };
static jl_rt_i2c_device power_i2c = { 2, 0x60, PIN_I2C2_SCL, PIN_I2C2_SDA, 3 };
static const jl_reg_bus imu = { &imu_spi, jl_rt_spi_read, jl_rt_spi_write, jl_rt_wait_ms },
	mon = { &power_i2c, jl_rt_i2c_read, jl_rt_i2c_write, jl_rt_wait_ms };

static bool imu_ok, mon_ok, warm;
static float amps, celsius, again, slow[SLOW_COUNT];
static int probe;

static bool monitor_answers(void)
{
	float v, a;
	/* Its address comes from the levels of two pins at power-up, 0x60 to 0x63 */
	power_i2c.address = (uint8_t)(0x60 + (probe++ & 3));
	return jl_acs37800_read(&mon, 1.0f, 90.0f, &v, &a);
}

void sensors_start(void)
{
	int k;

	jl_rt_spi_start(1);
	jl_rt_i2c_start(2);
	imu_ok = jl_icm42688_start(&imu);
	for (k = 0; k < 4 && !mon_ok; k++)
		mon_ok = monitor_answers();
	for (k = 0; k < SLOW_COUNT; k++)
		slow[k] = -1.0f;
}

void sensors_step(ecu_measure *m, const ecu_settings *s, float dt)
{
	static const jc_signal none = { 0.0f, false };
	bool alive = motors_alive();
	float v, a, y;
	int k;

	(void)s;
	again += dt;
	if (again > 2.0f) {
		again = 0.0f;
		/* Starting the chip takes a few ms: only while nothing turns */
		if (!imu_ok && m->rpm.valid && !(m->motor_rpm[PUMP] > 0.0f) && !(m->motor_rpm[SEPARATOR] > 0.0f))
			imu_ok = jl_icm42688_start(&imu);
		if (!mon_ok)
			mon_ok = monitor_answers();
	}
	for (k = 0; k < SLOW_COUNT && alive; k++)
		if (slow[k] < 0.0f)
			slow[k] = motors_slow(k);
		else
			jl_lp(&slow[k], motors_slow(k), jl_lp_k(dt, k == SLOW_THROTTLE ? 0.02f : 0.05f));

	m->battery_v.value = motors_v28(&m->battery_v.valid);
	if (mon_ok) {
		mon_ok = jl_acs37800_read(&mon, 1.0f, 90.0f, &v, &a);
		if (mon_ok)                              /* the momentary values are noisy */
			jl_lp(&amps, a, jl_lp_k(dt, 0.05f));
	}
	m->supply_i.value = amps;
	m->supply_i.valid = mon_ok;

	/* The wires of the thermocouple end on the board. Its temperature comes from the acceleration sensor */
	m->t_board.value = celsius;
	m->t_board.valid = imu_ok && warm;
	m->egt.value = jl_tc_k_celsius(slow[SLOW_EGT] * VOLT * 1000.0f / EGT_GAIN + jl_tc_k_mv(m->t_board.valid ? celsius : 25.0f));
	m->egt.valid = alive && slow[SLOW_EGT] >= 0.0f && slow[SLOW_EGT] < FULL && motors_slow(SLOW_EGT) < FULL;

	y = slow[SLOW_CIT] / 4096.0f / CIT_GAIN;
	y = y < 0.2f ? CIT_ABOVE * y / (1.0f - y) : 0.0f;
	m->r_inlet.value = y < 0.9f * CIT_PARALLEL ? y * CIT_PARALLEL / (CIT_PARALLEL - y) : 0.0f;
	m->r_inlet.valid = alive && slow[SLOW_CIT] < FULL && m->r_inlet.value > 80.0f && m->r_inlet.value < 160.0f;

	m->throttle_v.value = slow[SLOW_THROTTLE] * VOLT * 12.2f / 2.2f;
	m->throttle_v.valid = alive;
	/* Nothing measures these on V6.1 */
	m->air_pa = m->air_c = m->fuel_p_v = m->t_converter = none;
	for (k = 0; k < ECU_MOTORS; k++)
		m->t_motor[k] = none;
}

int sensors_acceleration(float (*g)[3], int room)
{
	float t;
	int n;

	if (!imu_ok)
		return 0;
	n = jl_icm42688_read(&imu, g, room, &t);
	imu_ok = n >= 0;
	if (n > 0) {
		if (!warm)
			celsius = t;
		warm = true;
		jl_lp(&celsius, t, 0.01f);
	}
	return n > 0 ? n : 0;
}

const char *sensors_error(void)
{
	return !mon_ok ? "no answer from the power monitor (ACS37800)" : !imu_ok ? "no answer from the acceleration sensor (ICM-42688)" : 0;
}
