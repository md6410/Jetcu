#include "jl_sensors.h"

bool jl_icm42688_start(const jl_reg_bus *b)
{
	uint8_t id = 0;

	if (!b->write(b->ctx, 0x76, 0) || !b->write(b->ctx, 0x11, 1))    /* bank 0, reset */
		return false;
	b->wait_ms(b->ctx, 2);
	if (!b->read(b->ctx, 0x75, &id, 1) || id != 0x47)
		return false;
	return b->write(b->ctx, 0x4C, 0x30) &&   /* count in bytes, big endian */
		b->write(b->ctx, 0x50, 0x03) &&      /* +-16 g, 8 kHz */
		b->write(b->ctx, 0x52, 0x01) &&      /* widest filter: half the rate */
		b->write(b->ctx, 0x5F, 0x05) &&      /* acceleration and temperature into the FIFO */
		b->write(b->ctx, 0x16, 0x40) &&      /* stream */
		b->write(b->ctx, 0x4E, 0x03);        /* accelerometer on, low noise */
}

int jl_icm42688_read(const jl_reg_bus *b, float (*g)[3], int room, float *temperature)
{
	uint8_t d[JL_ICM_PACKET * 16];
	int have, done = 0, k, a;

	if (!b->read(b->ctx, 0x2E, d, 2))
		return -1;
	have = (d[0] << 8 | d[1]) / JL_ICM_PACKET;
	if (have > room)
		have = room;
	while (done < have) {
		int n = have - done > 16 ? 16 : have - done;
		if (!b->read(b->ctx, 0x30, d, (uint16_t)(n * JL_ICM_PACKET)))
			return -1;
		for (k = 0; k < n; k++) {
			const uint8_t *p = d + k * JL_ICM_PACKET;
			if (p[0] & 0x80u)                /* the FIFO is empty */
				return done;
			for (a = 0; a < 3; a++)
				g[done][a] = (float)(int16_t)(uint16_t)(p[1 + 2 * a] << 8 | p[2 + 2 * a]) * (16.0f / 32768.0f);
			*temperature = (float)(int8_t)p[7] / 2.07f + 25.0f;
			done++;
		}
	}
	return done;
}

static uint32_t le(const uint8_t *d, int n)
{
	uint32_t v = 0;
	while (n--)
		v = v << 8 | d[n];
	return v;
}

/* Constants of the data sheet, chapter 8.4: divided by powers of two */
void jl_bmp390_calibration(jl_bmp390 *c, const uint8_t r[21])
{
	c->t1 = (float)le(r, 2) * 256.0f;
	c->t2 = (float)le(r + 2, 2) / 1073741824.0f;
	c->t3 = (float)(int8_t)r[4] / 281474976710656.0f;
	c->p1 = ((float)(int16_t)le(r + 5, 2) - 16384.0f) / 1048576.0f;
	c->p2 = ((float)(int16_t)le(r + 7, 2) - 16384.0f) / 536870912.0f;
	c->p3 = (float)(int8_t)r[9] / 4294967296.0f;
	c->p4 = (float)(int8_t)r[10] / 137438953472.0f;
	c->p5 = (float)le(r + 11, 2) * 8.0f;
	c->p6 = (float)le(r + 13, 2) / 64.0f;
	c->p7 = (float)(int8_t)r[15] / 256.0f;
	c->p8 = (float)(int8_t)r[16] / 32768.0f;
	c->p9 = (float)(int16_t)le(r + 17, 2) / 281474976710656.0f;
	c->p10 = (float)(int8_t)r[19] / 281474976710656.0f;
	c->p11 = (float)(int8_t)r[20] / 36893488147419103232.0f;
}

void jl_bmp390_convert(const jl_bmp390 *c, uint32_t raw_p, uint32_t raw_t, float *pascal, float *celsius)
{
	float d = (float)raw_t - c->t1, p = (float)raw_p, t, a, b, e;

	t = d * c->t2 + d * d * c->t3;
	a = c->p5 + t * (c->p6 + t * (c->p7 + t * c->p8));
	b = c->p1 + t * (c->p2 + t * (c->p3 + t * c->p4));
	e = p * p * (c->p9 + c->p10 * t) + p * p * p * c->p11;
	*pascal = a + p * b + e;
	*celsius = t;
}

bool jl_bmp390_start(const jl_reg_bus *b, jl_bmp390 *c)
{
	uint8_t id = 0, raw[21];

	if (!b->write(b->ctx, 0x7E, 0xB6))       /* reset */
		return false;
	b->wait_ms(b->ctx, 10);
	if (!b->read(b->ctx, 0x00, &id, 1) || id != 0x60 || !b->read(b->ctx, 0x31, raw, 21))
		return false;
	jl_bmp390_calibration(c, raw);
	return b->write(b->ctx, 0x1C, 0x03) &&   /* pressure 8 times, temperature once */
		b->write(b->ctx, 0x1D, 0x02) &&      /* 50 Hz */
		b->write(b->ctx, 0x1F, 0x04) &&      /* filter 3 */
		b->write(b->ctx, 0x1B, 0x33);        /* both on, continuous */
}

bool jl_bmp390_read(const jl_reg_bus *b, const jl_bmp390 *c, float *pascal, float *celsius)
{
	uint8_t d[6];
	if (!b->read(b->ctx, 0x04, d, 6))
		return false;
	jl_bmp390_convert(c, le(d, 3), le(d + 3, 3), pascal, celsius);
	return *pascal > 25000.0f && *pascal < 125000.0f;
}

void jl_air_update(jl_air *a, bool valid, float pascal, float celsius, float dt)
{
	if (a->pascal == 0.0f) {                 /* standard air until the first value */
		a->pascal = 101325.0f;
		a->celsius = 15.0f;
	}
	if (valid && pascal > 25000.0f && pascal < 125000.0f) {
		float k = a->good ? jl_lp_k(dt, 0.5f) : 1.0f;
		jl_lp(&a->pascal, pascal, k);
		jl_lp(&a->celsius, jl_clamp(celsius, -60.0f, 80.0f), k);
		a->good = true;
		a->age_s = 0.0f;
	} else {
		a->age_s += dt;
		if (a->age_s > 2.0f)
			a->good = false;
	}
}

/* --------------------------------------------------------------- MAX31865 */
#define RTD_IDLE 0x11u           /* three wires, 50 Hz filter, no current */
#define RTD_BIAS 0x80u
#define RTD_ONCE 0x20u
#define RTD_CLEAR 0x02u

bool jl_max31865_step(const jl_reg_bus *b, jl_max31865 *m, float rref, float period_s, float dt)
{
	uint8_t d[2], c = 0;
	uint32_t raw;
	bool ok = true, got = false;

	m->t += dt;
	m->age_s += dt;
	switch (m->step) {
	case 0:                                  /* current on */
		ok = b->write(b->ctx, 0x00, RTD_IDLE | RTD_CLEAR | RTD_BIAS);
		m->t = 0.0f;
		m->step = 1;
		break;
	case 1:
		if (m->t < 0.010f)
			break;
		ok = b->write(b->ctx, 0x00, RTD_IDLE | RTD_BIAS | RTD_ONCE);
		m->t = 0.0f;
		m->step = 2;
		break;
	case 2:
		if (m->t < 0.070f)
			break;
		ok = b->read(b->ctx, 0x00, &c, 1) && b->read(b->ctx, 0x01, d, 2);
		ok = b->write(b->ctx, 0x00, RTD_IDLE) && ok;
		ok = ok && c == (RTD_IDLE | RTD_BIAS);   /* finished, and the chip was not reset */
		if (ok) {
			raw = (uint32_t)d[0] << 8 | d[1];
			ok = !(raw & 1u) && raw > 0x0100u && raw < 0xFE00u;    /* fault, short circuit, broken wire */
			if (ok) {
				m->ohm = (float)(raw >> 1) * rref / 32768.0f;
				m->age_s = 0.0f;
				got = true;
			}
			m->good = ok;
		} else {
			m->good = false;
		}
		m->t = 0.0f;
		m->step = 3;
		return got;
	default:
		if (m->t >= period_s - 0.080f)
			m->step = 0;
		break;
	}
	if (!ok) {
		m->good = false;
		m->t = 0.0f;
		m->step = 3;
	}
	return false;
}

float jl_rtd_celsius(float ohm, float r0, float a, float b)
{
	float c = ohm / r0 - 1.0f, root = a * a + 4.0f * b * c;

	return 2.0f * c / (a + jl_sqrt(jl_max(root, 0.0f)));
}
