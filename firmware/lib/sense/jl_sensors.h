/*
 * Drivers without hardware access of their own: ICM-42688-P (acceleration, SPI) and
 * BMP390 / BMP390L (air pressure, I2C or SPI). The program gives two functions that
 * read and write registers. Written from the data sheets, NOT TRIED on real parts.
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

/* -------------------------------------------------------------------- air */
/* Holds the last good value, and says whether it can be trusted. */
typedef struct { float pascal, celsius; bool good; float age_s; } jl_air;
void jl_air_update(jl_air *a, bool valid, float pascal, float celsius, float dt);
static inline float jl_air_altitude(float pascal) { return 44330.0f * (1.0f - jl_pow(pascal / 101325.0f, 0.1903f)); }
static inline float jl_air_delta(float pascal) { return pascal / 101325.0f; }
static inline float jl_air_theta(float celsius) { return (celsius + 273.15f) / 288.15f; }

#endif
