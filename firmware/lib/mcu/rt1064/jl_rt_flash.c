/*
 * Erasing and writing the internal flash of the RT1064 while the program runs from it.
 * While the flash works nobody may read from it. So this file is in the fast memory (see the
 * linker script), nothing interrupts it, and the flash is closed for the processor, which
 * would otherwise read ahead by itself.
 */
#include "jl_rt.h"
#include "jl_rt_regs.h"

#define FLASH 0x70000000u
#define FLASH_SIZE 0x400000u

/* Places in the command table, the same as in jl_rt_start.c. 0 is reading and is not touched */
enum { S_STATUS = 1, S_ENABLE = 3, S_ERASE_4K = 5, S_ERASE_64K = 8, S_PAGE = 9 };

#define LUT(cmd0, op0, cmd1, op1) ((uint32_t)(op0) | (uint32_t)(cmd0) << 10 | (uint32_t)(op1) << 16 | (uint32_t)(cmd1) << 26)
enum { F_COMMAND = 1, F_ADDRESS = 2, F_WRITE = 8, F_READ = 9 };

/* Short waits for the controller itself. It is out of order if one of them is too short. */
static bool until(volatile uint32_t *reg, uint32_t mask, uint32_t value)
{
	uint32_t start = DWT_CYCCNT, limit = jl_rt_core_hz / 100u;   /* 10 ms */

	while ((*reg & mask) != value)
		if (DWT_CYCCNT - start > limit)
			return false;
	return true;
}

static bool command(uint32_t sequence, uint32_t offset, uint32_t len)
{
	FLEXSPI2_INTR = FSPI_DONE | FSPI_ERRORS;
	FLEXSPI2_FLSHCR2A1 |= 1u << 31;      /* start with the first step of the sequence */
	FLEXSPI2_IPCR0 = offset;
	FLEXSPI2_IPCR1 = sequence << 16 | len;
	FLEXSPI2_IPCMD = 1u;
	if (!until(&FLEXSPI2_INTR, FSPI_DONE, FSPI_DONE))
		return false;
	return !(FLEXSPI2_INTR & FSPI_ERRORS);
}

static void table(uint32_t sequence, uint32_t w0, uint32_t w1)
{
	FLEXSPI2_LUT(4u * sequence) = w0;
	FLEXSPI2_LUT(4u * sequence + 1u) = w1;
	FLEXSPI2_LUT(4u * sequence + 2u) = 0;
	FLEXSPI2_LUT(4u * sequence + 3u) = 0;
}

static bool status(uint32_t *value)
{
	uint32_t start;

	FLEXSPI2_IPRXFCR = 1u;               /* empty */
	if (!command(S_STATUS, 0, 1))
		return false;
	start = DWT_CYCCNT;
	while (!(FLEXSPI2_IPRXFSTS & 0xFFu))
		if (DWT_CYCCNT - start > jl_rt_core_hz / 100u)
			return false;
	*value = FLEXSPI2_RFDR(0) & 0xFFu;
	FLEXSPI2_IPRXFCR = 1u;
	return true;
}

/* One operation with all that it needs around it. limit_ms: from the data sheet and more */
static bool work(uint32_t sequence, uint32_t offset, const uint8_t *data, uint32_t len, uint32_t limit_ms)
{
	uint32_t lock = jl_rt_lock(), mpu = MPU_CTRL, i, k, s = 0, ms = 0, since;
	bool ok;

	MPU_CTRL = 0;
	MPU_RBAR = FLASH | 1u << 4 | 3u;
	MPU_RASR = 0;
	MPU_CTRL = mpu;
	jl_rt_barrier();

	ok = until(&FLEXSPI2_STS0, 3u, 3u);      /* idle */
	if (ok) {
		FLEXSPI2_LUTKEY = 0x5AF05AF0u;
		FLEXSPI2_LUTCR = 2u;
		table(S_STATUS, LUT(F_COMMAND, 0x05, F_READ, 4), 0);
		table(S_ENABLE, LUT(F_COMMAND, 0x06, 0, 0), 0);
		table(S_ERASE_4K, LUT(F_COMMAND, 0x20, F_ADDRESS, 24), 0);
		table(S_ERASE_64K, LUT(F_COMMAND, 0xD8, F_ADDRESS, 24), 0);
		table(S_PAGE, LUT(F_COMMAND, 0x02, F_ADDRESS, 24), LUT(F_WRITE, 4, 0, 0));
		FLEXSPI2_LUTKEY = 0x5AF05AF0u;
		FLEXSPI2_LUTCR = 1u;
	}
	ok = ok && status(&s) && !(s & 1u) && command(S_ENABLE, 0, 0) && status(&s) && (s & 2u);
	if (ok && data) {                        /* the controller takes a whole page before it starts */
		FLEXSPI2_IPTXFCR = 1u;
		for (i = 0; ok && i < len; i += 8u) {
			uint32_t w[2] = { 0xFFFFFFFFu, 0xFFFFFFFFu };
			for (k = 0; k < 8u && i + k < len; k++)
				w[k / 4u] = (w[k / 4u] & ~(0xFFu << 8u * (k % 4u))) | (uint32_t)data[i + k] << 8u * (k % 4u);
			ok = until(&FLEXSPI2_INTR, FSPI_ROOM, FSPI_ROOM);
			FLEXSPI2_TFDR(0) = w[0];
			FLEXSPI2_TFDR(1) = w[1];
			FLEXSPI2_INTR = FSPI_ROOM;       /* this moves both words into the queue */
		}
	}
	ok = ok && command(sequence, offset, len);
	since = DWT_CYCCNT;
	while (ok && (ok = status(&s)) && (s & 1u)) {
		volatile uint32_t n = 1500;      /* some 20 us between two questions */
		while (n)
			n = n - 1u;
		if (DWT_CYCCNT - since > jl_rt_core_hz / 1000u) {
			since += jl_rt_core_hz / 1000u;
			ok = ++ms <= limit_ms;
			jl_rt_watchdog_feed();
		}
	}
	FLEXSPI2_IPTXFCR = 1u;

	/* What was read before is wrong now: in the controller, and in both caches */
	FLEXSPI2_MCR0 |= 1u;
	(void)until(&FLEXSPI2_MCR0, 1u, 0);
	k = sequence == S_ERASE_64K ? 65536u : 4096u;
	jl_rt_barrier();
	for (i = 0; i < k; i += 32u)
		SCB_DCIMVAC = FLASH + (offset & ~(k - 1u)) + i;
	jl_rt_barrier();
	SCB_ICIALLU = 0;
	MPU_CTRL = 0;
	MPU_RBAR = FLASH | 1u << 4 | 3u;
	MPU_RASR = JL_RT_MPU_FLASH;
	MPU_CTRL = mpu;
	jl_rt_barrier();
	jl_rt_unlock(lock);
	return ok;
}

bool jl_rt_flash_erase(void *unused, uint32_t offset, uint32_t size)
{
	(void)unused;
	if ((size != 4096u && size != 65536u) || (offset & (size - 1u)) || offset < JL_RT_FLASH_FIRST || offset > FLASH_SIZE - size)
		return false;
	return size == 4096u ? work(S_ERASE_4K, offset, 0, 0, 1000u) : work(S_ERASE_64K, offset, 0, 0, 4000u);
}

bool jl_rt_flash_write(void *unused, uint32_t offset, const uint8_t *data, uint32_t len)
{
	(void)unused;
	if (!len || len > 256u || (offset & 255u) + len > 256u || offset < JL_RT_FLASH_FIRST || offset > FLASH_SIZE - 256u)
		return false;
#ifndef JL_RT_FAKE
	if ((uint32_t)data - FLASH < FLASH_SIZE)
		return false;
#endif
	return work(S_PAGE, offset, data, len, 20u);
}
