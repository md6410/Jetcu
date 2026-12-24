/* What the RT1064 layer calculates: dividers, pins, queues. Its registers are normal memory
 * here. How the units answer is tested in the simulator, see tests/board. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "mcu/rt1064/jl_rt.h"
#include "mcu/rt1064/jl_rt_regs.h"

static int checks, failures;
static int passing;
#define CHECK(x) do { checks++; if (!(x)) { failures++; printf("%s:%d: %s\n", __FILE__, __LINE__, #x); } } while (0)

static _Alignas(16) uint8_t aips[0x400000], scs[0x1000];
uint8_t *jl_rt_fake(uint32_t a)
{
	if (a == 0xE0001004u && passing)
		((uint32_t *)(void *)(scs + 0xFFC))[0] += 1000u;     /* time goes by with every look at the counter */
	if (a >= 0xE0001000u && a < 0xE0002000u)
		return scs + 0xFFC;
	if (a >= 0xE000E000u)
		return scs + (a - 0xE000E000u);
	if (a < 0x40000000u || a >= 0x40400000u) {
		printf("access to unknown address %08x\n", (unsigned)a);
		failures++;
		return scs;
	}
	return aips + (a - 0x40000000u);
}
void SysTick_Handler(void);
static int ticks;
void jl_rt_tick_hook(void) { ticks++; }
static void later(int ms) { while (ms--) SysTick_Handler(); }

static void test_uart(void)
{
	static const uint32_t good[] = { 600, 9600, 19200, 38400, 57600, 100000, 115200, 230400, 420000, 460800, 500000, 921600, 1000000,
		2000000, 5000000 };
	static uint8_t tx[16], rx[16];
	jl_rt_uart u = { 3, tx, rx, 16, 16, 0, 0, 0, 0, 0, 0, false };
	volatile jl_rt_uart_regs *r = UART(3u);
	uint8_t d[32];
	uint32_t o, s;
	unsigned k;

	for (k = 0; k < sizeof good / sizeof *good; k++) {
		CHECK(jl_rt_uart_divisor(good[k], &o, &s));
		CHECK(o >= 4 && o <= 32 && s >= 1 && s <= 8191);
		CHECK(fabs(80e6 / (o * s) / good[k] - 1) < 0.012);
	}
	CHECK(!jl_rt_uart_divisor(100, &o, &s) && !jl_rt_uart_divisor(0, &o, &s) && !jl_rt_uart_divisor(6000000, &o, &s));

	CHECK(!jl_rt_uart_send(&(jl_rt_uart){ 3, tx, rx, 0, 0, 0, 0, 0, 0, 0, 0, false }, d, 1));
	CHECK(jl_rt_uart_start(&u, 115200, 5));
	CHECK((r->CTRL & (UART_CTRL_TE | UART_CTRL_RE | UART_CTRL_RIE)) == (UART_CTRL_TE | UART_CTRL_RE | UART_CTRL_RIE));
	CHECK(!(r->BAUD & 1u << 13) && *JL_RT_NVIC_IPR(22u) == 5u << 4 && *JL_RT_NVIC_ISER(22u) == 1u << 22);
	u.two_stops = true;
	CHECK(jl_rt_uart_start(&u, 9600, 5) && (r->BAUD & 1u << 13));
	CHECK(!jl_rt_uart_start(&u, 10, 5));

	memset(d, 7, sizeof d);
	r->STAT = 0;
	CHECK(jl_rt_uart_send(&u, d, 10) && !jl_rt_uart_send(&u, d, 7) && jl_rt_uart_send(&u, d, 6));    /* all or nothing */
	CHECK(r->CTRL & UART_CTRL_TIE);
	r->STAT = UART_STAT_TDRE;
	for (k = 0; k < 4; k++) {
		CHECK(r->CTRL & UART_CTRL_TIE);
		jl_rt_uart_irq(&u);          /* four bytes each */
	}
	CHECK(!(r->CTRL & UART_CTRL_TIE) && u.tx_out == 16 && r->DATA == 7);

	r->STAT = UART_STAT_RDRF;        /* bytes without end: the buffer fills, the rest is counted */
	r->DATA = 0x5A;
	for (k = 0; k < 3; k++)
		jl_rt_uart_irq(&u);
	CHECK(u.lost == 8);
	CHECK(jl_rt_uart_receive(&u, d, 5) == 5 && jl_rt_uart_receive(&u, d, 32) == 11 && jl_rt_uart_receive(&u, d, 32) == 0);
	CHECK(d[10] == 0x5A);
}

static void test_can(void)
{
	static const uint32_t good[] = { 10, 20, 50, 100, 125, 250, 500, 800, 1000 };
	static jl_rt_can_frame t0[4], t1[2], rx[4];
	jl_rt_can c;
	jl_rt_can_frame f = { 0x123, 0, 3, { 1, 2, 3, 0, 0, 0, 0, 0 } }, g = { 0x1ABCDEF0, 1, 8, { 1, 2, 3, 4, 5, 6, 7, 8 } };
	volatile jl_rt_can_box *b = &CAN(1u)->MB[9];
	unsigned k;

	for (k = 0; k < sizeof good / sizeof *good; k++) {
		uint32_t v = jl_rt_can_timing(good[k]), pre = (v >> 24) + 1, jump = (v >> 22 & 3) + 1, seg1 = (v >> 19 & 7) + 1,
			seg2 = (v >> 16 & 7) + 1, prop = (v & 7) + 1, n = 1 + prop + seg1 + seg2;
		CHECK(v && 24000 == good[k] * pre * n);
		CHECK(n >= 8 && seg2 >= 2 && jump <= seg2 && (v & 0xFFF8u) == 0);
		CHECK((double)(n - seg2) / n >= 0.74 && (double)(n - seg2) / n <= 0.88);
	}
	CHECK(!jl_rt_can_timing(0) && !jl_rt_can_timing(5) && !jl_rt_can_timing(333) && !jl_rt_can_timing(2000));

	/* the queues, behind a unit that never answers */
	memset(&c, 0, sizeof c);
	c.unit = 1; c.tx[0] = t0; c.tx[1] = t1; c.rx = rx; c.tx_size[0] = 4; c.tx_size[1] = 2; c.rx_size = 4;
	CHECK(!jl_rt_can_send(&c, 0, &f));               /* not started */
	c.kbit = 500;
	CHECK(jl_rt_can_send(&c, 0, &f));
	CHECK(b->ID == 0x123u << 18 && b->WORD[0] == 0x01020300u && b->CS == (0x0C000000u | 3u << 16));
	for (k = 0; k < 4; k++)
		CHECK(jl_rt_can_send(&c, 0, &g));
	CHECK(!jl_rt_can_send(&c, 0, &g) && b->ID == 0x123u << 18);
	CHECK(jl_rt_can_send(&c, 1, &g) && b[1].ID == 0x1ABCDEF0u && b[1].WORD[1] == 0x05060708u);
	CHECK((b[1].CS & 0x0F600000u) == 0x0C600000u);   /* the other queue does not wait */
	CHECK(!jl_rt_can_send(&c, 2, &f) && !jl_rt_can_send(&c, -1, &f));
	f.len = 9;
	CHECK(!jl_rt_can_send(&c, 1, &f));
	later(400);
	jl_rt_can_step(&c);
	CHECK(c.lost == 0);
	later(200);
	jl_rt_can_step(&c);              /* nobody on the bus: old frames are of no use */
	CHECK(c.lost == 6 && (b->CS & 0x0F000000u) == CAN_CS_ABORT && jl_rt_can_send(&c, 0, &g));
	CAN(1u)->IFLAG1 = 1u << 9;
	jl_rt_can_irq(&c);
	CHECK(c.sent == 0 && b->ID == 0x1ABCDEF0u);      /* thrown away is not sent; the new one goes on */
	CAN(1u)->IFLAG1 = 1u << 9;
	jl_rt_can_irq(&c);
	CHECK(c.sent == 1 && !c.tx_busy[0]);
}

static void test_pins(void)
{
	unsigned pad;
	/* first pad of every group: port and bit from chapter 10 of the reference manual */
	static const struct { uint8_t pad, port, bit; } at[] = { { JL_PAD_EMC(0), 4, 0 }, { JL_PAD_EMC(31), 4, 31 }, { JL_PAD_EMC(32), 3, 18 },
		{ JL_PAD_EMC(41), 3, 27 }, { JL_PAD_AD_B0(0), 1, 0 }, { JL_PAD_AD_B1(0), 1, 16 }, { JL_PAD_B0(0), 2, 0 }, { JL_PAD_B1(15), 2, 31 },
		{ JL_PAD_SD_B0(0), 3, 12 }, { JL_PAD_SD_B1(0), 3, 0 } };
	for (pad = 0; pad < sizeof at / sizeof *at; pad++) {
		jl_rt_pin p = { at[pad].pad, JL_PIN_GPIO, 0, 0, 1, JL_PIN_OUT };
		memset(aips, 0, sizeof aips);
		jl_rt_pins(&p, 1);
		CHECK(GPIO((unsigned)at[pad].port)->GDIR == 1u << at[pad].bit);
		CHECK(GPIO((unsigned)at[pad].port)->SET == 1u << at[pad].bit || GPIO((unsigned)at[pad].port)->DR == 1u << at[pad].bit);
		GPIO((unsigned)at[pad].port)->PSR = 1u << at[pad].bit;
		CHECK(jl_rt_read(at[pad].pad));
		GPIO((unsigned)at[pad].port)->PSR = ~(1u << at[pad].bit);
		CHECK(!jl_rt_read(at[pad].pad));
	}
}

static void test_square(void)
{
	memset(aips, 0, sizeof aips);
	jl_rt_square(1, JL_PAD_AD_B0(3), 0.0f, 3);
	CHECK(PIT_TCTRL(1) == 0);
	jl_rt_square(1, JL_PAD_AD_B0(3), 0.2f, 3);
	CHECK(PIT_TCTRL(1) == 3 && PIT_LDVAL(1) == 60000000u);
	/* 2.5 s to the next edge: too long to wait for when the speed is known now */
	PIT_CVAL(1) = 59000000u;
	PIT_TFLG(1) = 0;
	jl_rt_square(1, JL_PAD_AD_B0(3), 1000.0f, 3);
	CHECK(PIT_TCTRL(1) == 3 && PIT_LDVAL(1) == 12000u);
	PIT_CVAL(1) = 5000u;
	jl_rt_square(1, JL_PAD_AD_B0(3), 2000.0f, 3);
	CHECK(PIT_LDVAL(1) == 6000u);
	jl_rt_square(1, JL_PAD_AD_B0(3), 0.0f, 3);
	CHECK(PIT_TCTRL(1) == 0);
}

/* What works is tested in the simulator. Here: what is refused, and a controller that is dead */
static void test_flash(void)
{
	static uint8_t d[256];
	uint32_t *mpu = (uint32_t *)(void *)(scs + 0xD94);
	passing = 1;
	CHECK(!jl_rt_flash_erase(0, 0, 4096) && !jl_rt_flash_erase(0, 0xF000, 4096) && !jl_rt_flash_erase(0, 0x10000, 8192));
	CHECK(!jl_rt_flash_erase(0, 0x11000, 65536) && !jl_rt_flash_erase(0, 0x10800, 4096) && !jl_rt_flash_erase(0, 0x400000, 4096));
	CHECK(!jl_rt_flash_write(0, 0xFF00, d, 256) && !jl_rt_flash_write(0, 0x10080, d, 129) && !jl_rt_flash_write(0, 0x10000, d, 0));
	CHECK(!jl_rt_flash_write(0, 0x400000, d, 16) && !jl_rt_flash_write(0, 0x10000, d, 257));
	CHECK(mpu[4] == 0 && *(uint32_t *)(void *)jl_rt_fake(0x402A40B0u) == 0);       /* nothing touched so far */
	mpu[0] = 1;
	CHECK(!jl_rt_flash_erase(0, 0x10000, 4096) && !jl_rt_flash_write(0, 0x10000, d, 256));
	CHECK(*(uint32_t *)(void *)jl_rt_fake(0x402A40B0u) == 0);      /* it was never idle: no command */
	CHECK(mpu[0] == 1 && mpu[2] == 0x70000013u && mpu[3] == JL_RT_MPU_FLASH && JL_RT_MPU_FLASH == 0x060B002Bu);     /* open again */
	*(uint32_t *)(void *)jl_rt_fake(0x402A40E0u) = 3;
	CHECK(!jl_rt_flash_erase(0, 0x10000, 4096));                   /* idle, but no command ends */
	CHECK(*(uint32_t *)(void *)jl_rt_fake(0x402A4200u + 16 * 5) == 0x08180420u && *(uint32_t *)(void *)jl_rt_fake(0x402A4200u) == 0);
	passing = 0;
}

int main(void)
{
	uint32_t t = jl_rt_ms();
	test_uart();
	test_can();
	test_pins();
	test_square();
	test_flash();
	later(10);
	CHECK(jl_rt_ms() - t == 610 && ticks == 610);
	printf("RT1064 layer: %d checks, %d failures\n", checks, failures);
	return failures != 0;
}
