#include "board.h"
#include "board_pins.h"

#define VOLT (3.3f / 4096.0f)
enum { IN_T_STARTER = 0, IN_T_CONVERTER, IN_T_PUMP, IN_THROTTLE, IN_FUEL_P, IN_GROUND, IN_12V, IN_5V };

/* Three chips with different speeds on the same lines */
static jl_rt_spi_device imu_spi = { 1, PIN_ICM_CS, 3, 20000000u, 0x80, 0 }, tc_spi = { 2, PIN_TC_CS, 1, 4000000u, 0, 0x80 },
	rtd_spi = { 2, PIN_RTD_CS, 1, 4000000u, 0, 0x80 };
static const jl_rt_spi_device adc_spi = { 2, PIN_ADC_CS, 3, 10000000u, 0, 0 };
static jl_rt_i2c_device power_i2c = { 2, 0x60, PIN_I2C2_SCL, PIN_I2C2_SDA, 3 }, air_i2c = { 2, 0x76, PIN_I2C2_SCL, PIN_I2C2_SDA, 3 };

static const jl_reg_bus imu = { &imu_spi, jl_rt_spi_read, jl_rt_spi_write, jl_rt_wait_ms },
	tc = { &tc_spi, jl_rt_spi_read, jl_rt_spi_write, jl_rt_wait_ms },
	rtd = { &rtd_spi, jl_rt_spi_read, jl_rt_spi_write, jl_rt_wait_ms },
	mon = { &power_i2c, jl_rt_i2c_read, jl_rt_i2c_write, jl_rt_wait_ms },
	air = { &air_i2c, jl_rt_i2c_read, jl_rt_i2c_write, jl_rt_wait_ms };

typedef struct { bool ok; float value, age; } reading;       /* age since the last good value, s */

static bool imu_ok, tc_ok, air_ok, mon_ok, adc_ok;
static jl_bmp390 air_c;
static jl_max31865 rtd_state;
static float slow[8], rtd_seen;
static reading egt, pascal, celsius, volts, amps;
static float tc_t, air_t, again;
static int probe;

static void got(reading *r, float v) { r->value = v; r->age = 0.0f; r->ok = true; }

static jc_signal fresh(reading *r, float dt, float limit)
{
	jc_signal s;
	r->age += dt;
	r->ok = r->ok && r->age < limit;
	s.value = r->value;
	s.valid = r->ok;
	return s;
}

static bool monitor_answers(void)
{
	float v, a;
	/* Its address comes from the levels of two pins at power-up, 0x60 to 0x63 */
	power_i2c.address = (uint8_t)(0x60 + (probe++ & 3));
	return jl_acs37800_read(&mon, 1.0f, 90.0f, &v, &a);
}

static void start_missing(void)
{
	if (!imu_ok)
		imu_ok = jl_icm42688_start(&imu);
	if (!tc_ok)
		tc_ok = jl_max31856_start(&tc, JL_TC_K);
	if (!air_ok)
		air_ok = jl_bmp390_start(&air, &air_c);
}

void sensors_start(void)
{
	int k;

	jl_rt_spi_start(1);
	jl_rt_spi_start(2);
	jl_rt_i2c_start(2);
	start_missing();
	for (k = 0; k < 4 && !mon_ok; k++)
		mon_ok = monitor_answers();
	for (k = 0; k < 8; k++)
		slow[k] = -1.0f;
}

static void read_slow(float dt)
{
	uint8_t tx[JL_ADC128_LEN], rx[JL_ADC128_LEN];
	uint16_t v[8];
	int k;

	jl_adc128_request(tx);
	adc_ok = jl_rt_spi(&adc_spi, tx, rx, sizeof rx) && jl_adc128_result(rx, v) &&
		v[IN_GROUND] < 40 && v[IN_T_STARTER] + v[IN_T_CONVERTER] + v[IN_T_PUMP] > 100;
	if (!adc_ok)
		return;
	for (k = 0; k < 8; k++)
		if (slow[k] < 0.0f)
			slow[k] = (float)v[k];
		else
			jl_lp(&slow[k], (float)v[k], jl_lp_k(dt, k == IN_THROTTLE ? 0.02f : 0.1f));
}

static jc_signal ntc(int input, const ecu_settings *s)
{
	jc_signal t = { 0.0f, false };
	if (adc_ok)
		t.valid = jl_ntc_celsius(slow[input] / 4096.0f, s->ntc_pullup, s->ntc_r25, s->ntc_beta, &t.value);
	return t;
}

void sensors_step(ecu_measure *m, const ecu_settings *s, float dt)
{
	float v, a;

	again += dt;
	if (again > 2.0f) {
		again = 0.0f;
		/* Starting a chip takes a few ms: not while the engine turns */
		if (!(m->rpm.valid && m->rpm.value > 100.0f))
			start_missing();
		if (!mon_ok)
			mon_ok = monitor_answers();
	}

	read_slow(dt);
	m->t_motor[STARTER] = ntc(IN_T_STARTER, s);
	m->t_motor[PUMP] = m->t_motor[SEPARATOR] = ntc(IN_T_PUMP, s);
	m->t_converter = ntc(IN_T_CONVERTER, s);
	m->throttle_v.value = slow[IN_THROTTLE] * VOLT * 12.2f / 2.2f;
	m->fuel_p_v.value = slow[IN_FUEL_P] * VOLT * 25.0f / 15.0f;
	m->throttle_v.valid = adc_ok;
	v = slow[IN_5V] * VOLT * 2.0f;       /* the supply of the pressure sensor */
	m->fuel_p_v.valid = adc_ok && v > 4.5f && v < 5.5f;

	if (mon_ok) {
		mon_ok = jl_acs37800_read(&mon, 1006.2f / 6.2f, 90.0f, &v, &a);
		if (mon_ok) {                    /* the momentary values are noisy */
			float k = volts.ok ? jl_lp_k(dt, 0.05f) : 1.0f;
			got(&volts, volts.value + k * (v - volts.value));
			got(&amps, amps.value + k * (a - amps.value));
		}
	}
	m->battery_v = fresh(&volts, dt, 0.5f);
	m->supply_i = fresh(&amps, dt, 0.5f);
	if (!m->battery_v.valid)             /* behind the main switch it is nearly the same */
		m->battery_v.value = motors_v28(&m->battery_v.valid);

	tc_t += dt;
	if (tc_t >= 0.1f) {
		jl_tc_state state;
		float cold;
		tc_t = 0.0f;
		tc_ok = tc_ok && jl_max31856_read(&tc, JL_TC_K, &state, &v, &cold);
		if (tc_ok && state == JL_TC_GOOD)
			got(&egt, v);
	}
	m->egt = fresh(&egt, dt, 0.25f);

	if (jl_max31865_step(&rtd, &rtd_state, 1000.0f, 0.5f, dt))
		rtd_seen = 0.0f;
	rtd_seen += dt;
	m->r_inlet.value = rtd_state.ohm;
	m->r_inlet.valid = rtd_state.good && rtd_seen < 1.5f;

	air_t += dt;
	if (air_t >= 0.05f) {
		air_t = 0.0f;
		air_ok = air_ok && jl_bmp390_read(&air, &air_c, &v, &a);
		if (air_ok) {
			got(&pascal, v);
			got(&celsius, a);
		}
	}
	m->air_pa = fresh(&pascal, dt, 0.5f);
	m->air_c = m->t_board = fresh(&celsius, dt, 0.5f);
}

float sensors_12v(bool *valid)
{
	*valid = adc_ok;
	return slow[IN_12V] * VOLT * 4.9f;
}

int sensors_acceleration(float (*g)[3], int room)
{
	float t;
	int n;

	if (!imu_ok)
		return 0;
	n = jl_icm42688_read(&imu, g, room, &t);
	imu_ok = n >= 0;
	return n > 0 ? n : 0;
}

const char *sensors_error(void)
{
	return !adc_ok ? "no answer from the converter for slow signals (ADC128S102)" :
		!tc_ok ? "no answer from the thermocouple converter (MAX31856)" :
		!mon_ok ? "no answer from the power monitor (ACS37800)" :
		!air_ok ? "no answer from the pressure sensor (BMP390)" :
		!imu_ok ? "no answer from the acceleration sensor (ICM-42688)" : 0;
}
