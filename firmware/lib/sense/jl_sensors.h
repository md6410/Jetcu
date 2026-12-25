/*
 * Drivers without hardware access of their own: ICM-42688-P (acceleration, SPI),
 * BMP390 / BMP390L (air pressure, I2C or SPI), MAX31865 (PT100 and other resistance
 * temperature sensors, SPI), MAX31856 (thermocouple, SPI), ACS37800 (supply voltage and
 * current, I2C), ADC128S102 (8 analog inputs, SPI) and NTC resistors. The program gives
 * two functions that read and write registers. Written from the data sheets, NOT TRIED on
 * real parts.
 */
#ifndef JL_SENSORS_H
#define JL_SENSORS_H

#include "../base/jl_math.h"

typedef struct {
	void *ctx;
	bool (*read)(void *ctx, uint8_t reg, uint8_t *data, uint16_t len);
	bool (*write)(void *ctx, uint8_t reg, uint8_t value);
	void (*wait_ms)(void *ctx, uint32_t ms);
} jl_reg_bus;

/* ------------------------------------------------------------ ICM-42688-P */
#define JL_ICM_PACKET 8

/* +-16 g, 8 kHz, FIFO with acceleration and temperature. False: no answer. */
bool jl_icm42688_start(const jl_reg_bus *bus);

/* Reads up to room samples out of the FIFO, in g. Returns their number, -1 on error. */
int jl_icm42688_read(const jl_reg_bus *bus, float (*g)[3], int room, float *temperature);

/* ----------------------------------------------------------------- BMP390 */
typedef struct { float t1, t2, t3, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11; } jl_bmp390;

bool jl_bmp390_start(const jl_reg_bus *bus, jl_bmp390 *c);
void jl_bmp390_calibration(jl_bmp390 *c, const uint8_t raw[21]);
void jl_bmp390_convert(const jl_bmp390 *c, uint32_t raw_p, uint32_t raw_t, float *pascal, float *celsius);
bool jl_bmp390_read(const jl_reg_bus *bus, const jl_bmp390 *c, float *pascal, float *celsius);

/* --------------------------------------------------------------- MAX31865 */
/* The sensor gets current only during a measurement, about 80 ms, so that it does not
 * warm itself. Never waits. Always the three-wire setting; a sensor with two wires has
 * both "force" and "sense +" at the same wire. SPI mode 1 or 3, write address = 0x80 + register.
 * A sensor against ground cannot be told from a good one. */
typedef struct { uint8_t step; float t, ohm, age_s; bool good; } jl_max31865;

/* rref: reference resistor in ohm. period_s: from one measurement to the next.
 * True when a new value was read. good: the value can be used, age_s is its age. */
bool jl_max31865_step(const jl_reg_bus *bus, jl_max31865 *m, float rref, float period_s, float dt);

/* R = r0 * (1 + a T + b T^2); b = 0 for a linear sensor. PT100: 100, 3.9083e-3, -5.775e-7 */
float jl_rtd_celsius(float ohm, float r0, float a, float b);

/* --------------------------------------------------------------- MAX31856 */
/* Thermocouple with cold junction and detection of a broken wire. Measures about 10 times
 * per second. SPI mode 1 or 3, at most 5 MHz, write address = 0x80 + register. */
typedef enum { JL_TC_B = 0, JL_TC_E, JL_TC_J, JL_TC_K, JL_TC_N, JL_TC_R, JL_TC_S, JL_TC_T } jl_tc_type;
typedef enum { JL_TC_GOOD = 0, JL_TC_OPEN, JL_TC_VOLTAGE, JL_TC_RANGE, JL_TC_NO_ANSWER } jl_tc_state;
bool jl_max31856_start(const jl_reg_bus *bus, jl_tc_type type);
/* False after NO_ANSWER: the chip is not there or was reset, start it again */
bool jl_max31856_read(const jl_reg_bus *bus, jl_tc_type type, jl_tc_state *state, float *celsius, float *cold);

/* Thermocouple type K at an amplifier and an ADC, -200 to 1372 C within 0.1 C:
 * T = jl_tc_k_celsius(mv + jl_tc_k_mv(temperature where the wires end)) */
float jl_tc_k_celsius(float mv);
float jl_tc_k_mv(float celsius);

/* --------------------------------------------------------------- ACS37800 */
/* Momentary voltage and current. divider: input voltage / voltage at the chip.
 * range: 30 or 90 A, by the version of the chip. I2C, address 0x60 to 0x63. */
bool jl_acs37800_read(const jl_reg_bus *bus, float divider, float range, float *volt, float *amp);

/* ------------------------------------------------------------- ADC128S102 */
/* All 8 inputs in one SPI transfer of 18 bytes, mode 3, 8 to 16 MHz */
#define JL_ADC128_LEN 18
void jl_adc128_request(uint8_t tx[JL_ADC128_LEN]);
bool jl_adc128_result(const uint8_t rx[JL_ADC128_LEN], uint16_t value[8]);     /* 0 to 4095. False: no chip */

/* --------------------------------------------------------------------- NTC */
/* ratio: voltage at the NTC / supply of its resistor. The NTC is at ground. False: open or shorted */
bool jl_ntc_celsius(float ratio, float pullup, float r25, float beta, float *celsius);

/* -------------------------------------------------------------------- air */
/* Holds the last good value, and says whether it can be trusted. */
typedef struct { float pascal, celsius; bool good; float age_s; } jl_air;
void jl_air_update(jl_air *a, bool valid, float pascal, float celsius, float dt);
static inline float jl_air_altitude(float pascal) { return 44330.0f * (1.0f - jl_pow(pascal / 101325.0f, 0.1903f)); }
static inline float jl_air_delta(float pascal) { return pascal / 101325.0f; }
static inline float jl_air_theta(float celsius) { return (celsius + 273.15f) / 288.15f; }

#endif
