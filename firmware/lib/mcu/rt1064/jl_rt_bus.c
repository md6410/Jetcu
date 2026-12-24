#include "jl_rt.h"
#include "jl_rt_regs.h"

#define SPI_CLOCK 132000000u

/* --------------------------------------------------------------------- SPI */

void jl_rt_spi_start(unsigned unit)
{
	volatile jl_rt_spi_regs *r = SPI(unit);

	*JL_RT_CCGR(1u) |= 3u << (2u * (unit - 1u));
	r->CR = 2u;                          /* reset */
	r->CR = 0;
	r->CFGR1 = 1u;                       /* master */
	r->FCR = 0;
	r->CR = 1u;
}

static void spi_clock(uint32_t hz, uint32_t *prescale, uint32_t *div)
{
	uint32_t n;

	for (*prescale = 0; *prescale < 7u; (*prescale)++) {
		n = ((SPI_CLOCK >> *prescale) + hz - 1u) / hz;
		if (n <= 257u)
			break;
	}
	n = ((SPI_CLOCK >> *prescale) + hz - 1u) / hz;
	*div = n < 2u ? 0u : (n > 257u ? 255u : n - 2u);
}

bool jl_rt_spi(const jl_rt_spi_device *d, const uint8_t *tx, uint8_t *rx, uint32_t len)
{
	volatile jl_rt_spi_regs *r = SPI(d->unit);
	uint32_t prescale, div, sent = 0, got = 0, start, limit, delay_us;
	bool ok = true;

	spi_clock(d->hz, &prescale, &div);
	r->CR = 0x300u;                      /* off, both FIFOs empty */
	r->CCR = div | div << 8 | div << 16 | div << 24;
	r->SR = 0x3F00u;
	r->CR = 1u;
	r->TCR = (uint32_t)(d->mode >> 1 & 1u) << 31 | (uint32_t)(d->mode & 1u) << 30 | prescale << 27 | 7u;
	delay_us = 1u + 1000000u / d->hz;
	jl_rt_wait_us(delay_us);             /* the clock line has its idle level before the chip is selected */
	jl_rt_write(d->cs, false);
	jl_rt_wait_us(1u);
	start = jl_rt_cycles();
	limit = (20u + len * (16000000u / d->hz + 2u)) * (jl_rt_core_hz / 1000000u);
	while (got < len) {
		if (sent < len && sent - got < 14u && (r->FSR & 31u) < 15u) {
			r->TDR = tx ? tx[sent] : 0u;
			sent++;
		}
		if (!(r->RSR & 2u)) {
			uint8_t b = (uint8_t)r->RDR;
			if (rx)
				rx[got] = b;
			got++;
		} else if (jl_rt_cycles() - start > limit) {
			ok = false;
			break;
		}
	}
	jl_rt_wait_us(1u);
	jl_rt_write(d->cs, true);
	return ok;
}

bool jl_rt_spi_read(void *ctx, uint8_t reg, uint8_t *data, uint16_t len)
{
	const jl_rt_spi_device *d = ctx;
	uint8_t b[160];
	uint32_t i;

	if (len >= sizeof b)
		return false;
	for (i = 0; i <= len; i++)
		b[i] = 0;
	b[0] = (uint8_t)(reg | d->read_flag);
	if (!jl_rt_spi(d, b, b, len + 1u))   /* the number and the answer are one transfer */
		return false;
	for (i = 0; i < len; i++)
		data[i] = b[i + 1u];
	return true;
}

bool jl_rt_spi_write(void *ctx, uint8_t reg, uint8_t value)
{
	const jl_rt_spi_device *d = ctx;
	uint8_t b[2];

	b[0] = (uint8_t)(reg | d->write_flag);
	b[1] = value;
	return jl_rt_spi(d, b, 0, 2);
}

/* --------------------------------------------------------------------- I2C */

void jl_rt_i2c_start(unsigned unit)
{
	volatile jl_rt_i2c_regs *r = I2C(unit);

	if (unit == 4)
		*JL_RT_CCGR(6u) |= 3u << 24;
	else
		*JL_RT_CCGR(2u) |= 3u << (6u + 2u * (unit - 1u));
	r->MCR = 2u;                         /* reset */
	r->MCR = 0;
	/* 60 MHz / 2: 400 kHz with the values of table 47-5 */
	r->MCFGR0 = 0;
	r->MCFGR1 = 1u;
	r->MCFGR2 = 2u << 24 | 2u << 16 | 120u;
	r->MCFGR3 = 0;
	r->MCCR0 = 0x08u << 24 | 0x11u << 16 | 0x1Fu << 8 | 0x28u;
	r->MFCR = 0;
	r->MCR = 1u;
}

/* A chip that was interrupted while it answered holds the data line low until it has seen
 * enough clocks. */
static void free_bus(const jl_rt_i2c_device *d)
{
	jl_rt_pin p[2];
	int i;

	p[0].pad = d->scl; p[1].pad = d->sda;
	for (i = 0; i < 2; i++) {
		p[i].alt = JL_PIN_GPIO | JL_PIN_SION;
		p[i].daisy = 0;
		p[i].select = 0;
		p[i].level = 1;
		p[i].config = JL_PIN_OPEN_DRAIN;
	}
	jl_rt_pins(p, 2);
	for (i = 0; i < 9; i++) {
		jl_rt_write(d->scl, false);
		jl_rt_wait_us(5);
		jl_rt_write(d->scl, true);
		jl_rt_wait_us(5);
	}
	jl_rt_write(d->scl, false);          /* and a stop */
	jl_rt_write(d->sda, false);
	jl_rt_wait_us(5);
	jl_rt_write(d->scl, true);
	jl_rt_wait_us(5);
	jl_rt_write(d->sda, true);
	jl_rt_wait_us(5);
	p[0].alt = p[1].alt = (uint8_t)(d->alt | JL_PIN_SION);
	jl_rt_pins(p, 2);
	jl_rt_i2c_start(d->unit);
}

static bool command(volatile jl_rt_i2c_regs *r, uint32_t c, uint32_t start, uint32_t limit)
{
	while ((r->MFSR & 7u) >= 4u)
		if ((r->MSR & I2C_MSR_ERRORS) || jl_rt_cycles() - start > limit)
			return false;
	r->MTDR = c;
	return true;
}

bool jl_rt_i2c(const jl_rt_i2c_device *d, const uint8_t *out, uint32_t n_out, uint8_t *in, uint32_t n_in)
{
	volatile jl_rt_i2c_regs *r = I2C(d->unit);
	uint32_t i, start = jl_rt_cycles();
	uint32_t limit = (200u + 40u * (n_out + n_in)) * (jl_rt_core_hz / 1000000u);
	bool ok = true;

	if (n_in > 256u)
		return false;
	r->MCR = 0x301u;                     /* empty the FIFOs */
	r->MSR = I2C_MSR_CLEAR;
	if (n_out || !n_in) {
		ok = command(r, I2C_CMD_START | (uint32_t)d->address << 1, start, limit);
		for (i = 0; ok && i < n_out; i++)
			ok = command(r, I2C_CMD_SEND | out[i], start, limit);
	}
	if (ok && n_in) {
		ok = command(r, I2C_CMD_START | (uint32_t)d->address << 1 | 1u, start, limit) &&
			command(r, I2C_CMD_RECEIVE | (n_in - 1u), start, limit);
		for (i = 0; ok && i < n_in; ) {
			uint32_t v = r->MRDR;
			if (!(v & 0x4000u))
				in[i++] = (uint8_t)v;
			else if ((r->MSR & I2C_MSR_ERRORS) || jl_rt_cycles() - start > limit)
				ok = false;
		}
	}
	ok = ok && command(r, I2C_CMD_STOP, start, limit);
	while (ok && !(r->MSR & I2C_MSR_SDF))
		if ((r->MSR & I2C_MSR_ERRORS) || jl_rt_cycles() - start > limit)
			ok = false;
	if (ok && !(r->MSR & I2C_MSR_ERRORS))
		return true;

	if ((r->MSR & I2C_MSR_ERRORS) == I2C_MSR_NDF) {
		/* Nobody answered. The unit sends a stop as soon as something is in its FIFO */
		if (!(r->MSR & I2C_MSR_SDF) && (r->MFSR & 7u) == 0)
			r->MTDR = I2C_CMD_STOP;
		start = jl_rt_cycles();
		while (!(r->MSR & I2C_MSR_SDF) && jl_rt_cycles() - start < limit)
			;
		if (r->MSR & I2C_MSR_SDF) {
			r->MCR = 0x301u;
			r->MSR = I2C_MSR_CLEAR;
			return false;
		}
	}
	free_bus(d);
	return false;
}

bool jl_rt_i2c_read(void *ctx, uint8_t reg, uint8_t *data, uint16_t len)
{
	return jl_rt_i2c(ctx, &reg, 1, data, len);
}

bool jl_rt_i2c_write(void *ctx, uint8_t reg, uint8_t value)
{
	uint8_t b[2];
	b[0] = reg;
	b[1] = value;
	return jl_rt_i2c(ctx, b, 2, 0, 0);
}
