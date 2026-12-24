#include "jl_rt.h"
#include "jl_rt_regs.h"

uint32_t jl_rt_core_hz = 396000000u, jl_rt_ipg_hz = 132000000u;
static volatile uint32_t now_ms;

/* ------------------------------------------------------------------ clocks */

static bool wait_for(volatile uint32_t *reg, uint32_t mask, uint32_t value)
{
	uint32_t n = 4000000u;               /* some 50 ms at the slowest clock */
	while ((*reg & mask) != value)
		if (--n == 0)
			return false;
	return true;
}

/* The boot program has normally started these two. They are not touched then: the flash
 * takes its clock from one of them. */
static bool pll_running(volatile uint32_t *pll, uint32_t setting)
{
	if ((*pll & (PLL_LOCK | PLL_ENABLE | PLL_BYPASS)) == (PLL_LOCK | PLL_ENABLE))
		return true;
	*pll = PLL_BYPASS | PLL_ENABLE | setting;
	if (!wait_for(pll, PLL_LOCK, PLL_LOCK))
		return false;
	*pll &= ~PLL_BYPASS;
	return true;
}

bool jl_rt_clocks(uint32_t core_hz)
{
	uint32_t loops = core_hz / 6000000u; /* PLL = 24 MHz * loops / 2, the core gets half of it */
	bool ok;

	/* After a reset the chip goes to its WAIT mode when the core sleeps, and then the PWM units
	 * switch their outputs off. It has to stay in RUN mode */
	CCM_CLPCR &= ~3u;
	if (loops < 54u || loops > 108u || core_hz > 600000000u)
		return false;

	/* Core voltage first: 1.2 V, from 528 MHz on 1.275 V. At least 1.15 and 1.25 V are needed */
	DCDC_REG3 = (DCDC_REG3 & ~0x4000001Fu) | (core_hz > 528000000u ? 0x13u : 0x10u);
	ok = wait_for(&DCDC_REG0, 0x80000000u, 0x80000000u);

	ok = pll_running(&PLL_USB1, PLL_BIT12) && ok;      /* 480 MHz: serial, I2C */
	ok = pll_running(&PLL_SYS, 1u) && ok;              /* 528 MHz: SPI */
	if (!ok)
		return false;

	/* The core runs from 480 MHz / 2 while its PLL changes */
	CCM_CBCMR &= ~(3u << 12);
	CCM_CBCDR = (CCM_CBCDR & ~(7u << 27)) | 1u << 27;
	CCM_CBCDR |= 1u << 25;
	ok = wait_for(&CCM_CDHIPR, 1u << 5, 0);
	CCM_CBCDR = (CCM_CBCDR & ~(7u << 10)) | 3u << 8;         /* AHB / 1, IPG / 4 */
	ok = wait_for(&CCM_CDHIPR, 1u << 1, 0) && ok;

	PLL_ARM = PLL_BYPASS | PLL_ENABLE | loops;
	ok = wait_for(&PLL_ARM, PLL_LOCK, PLL_LOCK) && ok;
	PLL_ARM &= ~PLL_BYPASS;
	CCM_CACRR = 1u;                      /* / 2 */
	ok = wait_for(&CCM_CDHIPR, 1u << 16, 0) && ok;
	CCM_CBCMR |= 3u << 18;               /* the core's PLL */
	if (!ok)
		return false;
	CCM_CBCDR &= ~(1u << 25);
	ok = wait_for(&CCM_CDHIPR, 1u << 5, 0);

	/* Timers PIT: 24 MHz. Serial: 480 / 6 = 80 MHz. I2C: 60 MHz. CAN: 24 MHz from the crystal */
	*JL_RT_CCGR(1u) &= ~(3u << 12 | 0xFFu);
	*JL_RT_CCGR(0u) &= ~(0xFFu << 14);
	*JL_RT_CCGR(2u) &= ~(15u << 6);
	CCM_CSCMR1 = (CCM_CSCMR1 & ~0x7Fu) | 1u << 6;
	CCM_CSCDR1 &= ~0x7Fu;
	CCM_CSCDR2 &= ~(0x3Fu << 19 | 1u << 18);
	CCM_CSCMR2 = (CCM_CSCMR2 & ~(3u << 8 | 0x3Fu << 2)) | 1u << 8;
	/* SPI: 528 / 4 = 132 MHz */
	CCM_CBCMR = (CCM_CBCMR & ~(7u << 26 | 3u << 4)) | 3u << 26 | 2u << 4;

	jl_rt_core_hz = loops * 6000000u;
	jl_rt_ipg_hz = jl_rt_core_hz / 4u;
	return ok;
}

/* -------------------------------------------------------------------- time */

void jl_rt_time_start(uint8_t priority)
{
	DEMCR |= 1u << 24;
	DWT_LAR = 0xC5ACCE55u;
	DWT_CYCCNT = 0;
	DWT_CTRL |= 1u;
	SYST_RVR = jl_rt_core_hz / 1000u - 1u;
	SYST_CVR = 0;
	SCB_SHPR3 = (SCB_SHPR3 & 0x00FFFFFFu) | (uint32_t)priority << 28;
	SYST_CSR = 7u;
}

uint32_t jl_rt_ms(void) { return now_ms; }
uint32_t jl_rt_cycles(void) { return DWT_CYCCNT; }

void SysTick_Handler(void);
void SysTick_Handler(void)
{
	now_ms++;
	jl_rt_tick_hook();
}

void jl_rt_wait_us(uint32_t us)
{
#ifdef JL_RT_FAKE
	(void)us;
#else
	uint32_t start = DWT_CYCCNT, n = us * (jl_rt_core_hz / 1000000u);
	while (DWT_CYCCNT - start < n)
		;
#endif
}

void jl_rt_wait_ms(void *unused, uint32_t ms)
{
	(void)unused;
	while (ms--) {
		jl_rt_wait_us(1000u);
		jl_rt_watchdog_feed();
	}
}

/* ---------------------------------------------------------------- watchdog */

void jl_rt_watchdog_start(unsigned half_seconds)
{
	*JL_RT_CCGR(3u) |= 3u << 16;
	WDOG1_WMCR = 0;                      /* else it acts by itself 16 s after a reset */
	WDOG1_WCR = (uint16_t)((half_seconds - 1u) << 8 | 1u << 5 | 1u << 4 | 1u << 3 | 1u << 2 | 1u << 1);
	jl_rt_watchdog_feed();
}

void jl_rt_watchdog_feed(void)
{
	uint32_t s = jl_rt_lock();
	WDOG1_WSR = 0x5555u;
	WDOG1_WSR = 0xAAAAu;
	jl_rt_unlock(s);
}

jl_rt_reset jl_rt_reset_cause(void)
{
	static uint32_t seen;
	uint32_t s = SRC_SRSR;

	if (s) {
		seen = s;
		SRC_SRSR = s;                    /* else the next one is added to it */
	}
	if (seen & 0x90u)
		return JL_RT_RESET_WATCHDOG;
	if (seen & 0x02u)
		return JL_RT_RESET_PROGRAM;
	return seen & 0x08u ? JL_RT_RESET_PIN : JL_RT_RESET_POWER;
}

/* -------------------------------------------------------------------- pins */

static volatile jl_rt_gpio_regs *port_of(uint8_t pad, uint32_t *bit)
{
	unsigned port, n;

	if (pad < 32) { port = 4; n = pad; }
	else if (pad < 42) { port = 3; n = pad - 32u + 18u; }
	else if (pad < 74) { port = 1; n = pad - 42u; }
	else if (pad < 106) { port = 2; n = pad - 74u; }
	else if (pad < 112) { port = 3; n = pad - 106u + 12u; }
	else { port = 3; n = pad - 112u; }
	*bit = 1u << n;
	return GPIO(port);
}

void jl_rt_write(uint8_t pad, bool high)
{
	uint32_t bit;
	volatile jl_rt_gpio_regs *g = port_of(pad, &bit);
	if (high)
		g->SET = bit;
	else
		g->CLR = bit;
}

bool jl_rt_read(uint8_t pad)
{
	uint32_t bit;
	volatile jl_rt_gpio_regs *g = port_of(pad, &bit);
	return (g->PSR & bit) != 0;
}

void jl_rt_pins(const jl_rt_pin *p, int count)
{
	*JL_RT_CCGR(0u) |= 3u << 30;         /* GPIO2 */
	*JL_RT_CCGR(1u) |= 3u << 26;         /* GPIO1 */
	*JL_RT_CCGR(2u) |= 3u << 26;         /* GPIO3 */
	*JL_RT_CCGR(3u) |= 3u << 12;         /* GPIO4 */
	*JL_RT_CCGR(4u) |= 15u << 2;         /* IOMUXC */
	GPR(26u) = GPR(27u) = GPR(28u) = GPR(29u) = 0;           /* the ports of the peripheral bus */
	for (; count > 0; count--, p++) {
		if ((p->alt & 15u) == JL_PIN_GPIO) {
			uint32_t bit, s = jl_rt_lock();
			volatile jl_rt_gpio_regs *g = port_of(p->pad, &bit);
			if (p->level >= 0) {
				jl_rt_write(p->pad, p->level > 0);
				g->GDIR |= bit;
			} else {
				g->GDIR &= ~bit;
			}
			jl_rt_unlock(s);
		}
		R32(0x401F8204u + 4u * p->pad) = p->config;
		if (p->daisy)
			R32(0x401F8000u + p->daisy) = p->select;
		R32(0x401F8014u + 4u * p->pad) = p->alt;
	}
}

static struct { uint8_t pad; bool on, high; } square[4];

void jl_rt_square(unsigned channel, uint8_t pad, float hz, uint8_t priority)
{
	if (hz < 0.1f || !(hz < 100000.0f)) {
		if (square[channel].on) {
			PIT_TCTRL(channel) = 0;
			square[channel].on = square[channel].high = false;
			jl_rt_write(pad, false);
		}
		return;
	}
	square[channel].pad = pad;
	if (!square[channel].on) {
		*JL_RT_CCGR(1u) |= 3u << 12;
		PIT_MCR = 1u;                    /* on, but not while the debugger stops the core */
		PIT_LDVAL(channel) = (uint32_t)(12.0e6f / hz);
		PIT_TFLG(channel) = 1u;
		square[channel].on = true;
		PIT_TCTRL(channel) = 3u;
		*JL_RT_NVIC_IPR(IRQ_PIT) = (uint8_t)(priority << 4);
		*JL_RT_NVIC_ISER(IRQ_PIT) = 1u << (IRQ_PIT % 32u);
	} else {
		uint32_t load = (uint32_t)(12.0e6f / hz);
		PIT_LDVAL(channel) = load;       /* from the next edge on */
		if (PIT_CVAL(channel) > load) {  /* which could be seconds away after a very slow start */
			PIT_TCTRL(channel) = 0;
			PIT_TCTRL(channel) = 3u;
		}
	}
}

void PIT_IRQHandler(void);
void PIT_IRQHandler(void)
{
	unsigned n;
	for (n = 0; n < 4; n++)
		if (PIT_TFLG(n) & 1u) {
			PIT_TFLG(n) = 1u;
			if (square[n].on) {
				square[n].high = !square[n].high;
				jl_rt_write(square[n].pad, square[n].high);
			}
		}
	(void)PIT_TFLG(0);                   /* the write has arrived before the interrupt ends */
}
