/*
 * jl_rt: the NXP i.MX RT1064 without vendor files. Start-up, clocks, pins, time, watchdog,
 * serial ports, CAN, SPI and I2C. Works for the RT1060 too if the program sits in the
 * internal flash of an RT1064 (jl_rt_start.c and rt1064.ld are for that).
 *
 * Serial ports and CAN work with interrupts and ring buffers. SPI and I2C are short, wait
 * for the end and have a time limit; call them from the main program only. No DMA, so no
 * trouble with the caches.
 *
 * NOT TRIED on a real processor yet. Tested against registers in normal memory and in the
 * simulator Renode, see tests/.
 */
#ifndef JL_RT_H
#define JL_RT_H

#include <stdbool.h>
#include <stdint.h>

/* ---------------------------------------------------------------- start-up */

/* For large variables that are not used often: OCRAM, 768 KB. They start with 0. Everything else
 * is in the DTCM, 128 KB. */
#define JL_RT_SLOW __attribute__((section(".bss.jl_slow")))

/* The program's main(). Everything before it, from the reset on, is in jl_rt_start.c. */
int main(void);

/* Runs in place of every interrupt that nobody uses, and after a crash. Has to bring the
 * machine to a safe state with a few register writes; the processor restarts after it. */
void jl_rt_crash_hook(void);

typedef struct { uint32_t code, pc, lr, cfsr; } jl_rt_crash;
enum { JL_RT_CRASH_FAULT = 1, JL_RT_CRASH_INTERRUPT = 2, JL_RT_CRASH_PROGRAM = 3 };
bool jl_rt_last_crash(jl_rt_crash *c);       /* true once after a restart by a crash */
void jl_rt_panic(uint32_t code);             /* crash on purpose. Does not return */
void jl_rt_restart(void) __attribute__((noreturn));      /* the same without a crash to tell about */
void jl_rt_start_program(uint32_t table) __attribute__((noreturn));      /* for a loader: another program, by its vector table */

typedef enum { JL_RT_RESET_POWER = 0, JL_RT_RESET_PIN, JL_RT_RESET_WATCHDOG, JL_RT_RESET_PROGRAM } jl_rt_reset;
jl_rt_reset jl_rt_reset_cause(void);

/* ------------------------------------------------------------------ clocks */

/* Core at 528 MHz, the most that the industrial version may do, or at 600 MHz with the
 * consumer version. IPG gets a quarter. The other clocks stay what the boot program made
 * of them, because the flash that this program runs from depends on them. False: a clock
 * did not start. */
bool jl_rt_clocks(uint32_t core_hz);
extern uint32_t jl_rt_core_hz, jl_rt_ipg_hz;

/* -------------------------------------------------------------------- time */

void jl_rt_time_start(uint8_t priority);     /* 1 kHz interrupt */
uint32_t jl_rt_ms(void);
uint32_t jl_rt_cycles(void);                 /* of the core, wraps after 8 s */
void jl_rt_wait_us(uint32_t us);
void jl_rt_wait_ms(void *unused, uint32_t ms);
void jl_rt_tick_hook(void);                  /* write this: called every millisecond in the interrupt */

/* Nothing interrupts the program between these two. Keep it to a few microseconds. */
static inline uint32_t jl_rt_lock(void)
{
	uint32_t s = 0;
#if defined(__arm__) && !defined(JL_RT_FAKE)
	__asm__ volatile("mrs %0, primask\n\tcpsid i" : "=r"(s) : : "memory");
#endif
	return s;
}
static inline void jl_rt_unlock(uint32_t s)
{
#if defined(__arm__) && !defined(JL_RT_FAKE)
	__asm__ volatile("msr primask, %0" : : "r"(s) : "memory");
#else
	(void)s;
#endif
}
static inline void jl_rt_sleep(void)         /* until the next interrupt */
{
#if defined(__arm__) && !defined(JL_RT_FAKE)
	__asm__ volatile("dsb\n\twfi");
#endif
}

/* Watchdog 1: restarts the processor and pulls the pin WDOG_B if it is not fed in time.
 * half_seconds: 1 to 128. Cannot be stopped again. */
void jl_rt_watchdog_start(unsigned half_seconds);
void jl_rt_watchdog_feed(void);

/* ------------------------------------------------------------------- flash */

/* The internal flash, 4 MB, while the program runs from it. Nothing else happens until such
 * a function is finished: a page of 256 bytes takes 0.4 to 3 ms, erasing 4 KB up to 0.4 s, erasing
 * 64 KB up to 2 s. The watchdog is fed meanwhile. data must not be in the flash itself.
 * offset: from the start of the flash. The boot header and what is behind it up to
 * JL_RT_FLASH_FIRST is refused. Needs jl_rt_time_start(). False: refused or gone wrong. */
#define JL_RT_FLASH_FIRST 0x10000u
bool jl_rt_flash_erase(void *unused, uint32_t offset, uint32_t size);        /* size: 4096 or 65536 */
bool jl_rt_flash_write(void *unused, uint32_t offset, const uint8_t *data, uint32_t len);    /* within one page, after erasing */

/* -------------------------------------------------------------------- pins */

/* A pad is counted in the order of the reference manual: JL_PAD_EMC(0) is the first. */
#define JL_PAD_EMC(n) (n)                    /* 0..41, GPIO4 and GPIO3 */
#define JL_PAD_AD_B0(n) (42 + (n))           /* 0..15, GPIO1 */
#define JL_PAD_AD_B1(n) (58 + (n))           /* 0..15, GPIO1 */
#define JL_PAD_B0(n) (74 + (n))              /* 0..15, GPIO2 */
#define JL_PAD_B1(n) (90 + (n))              /* 0..15, GPIO2 */
#define JL_PAD_SD_B0(n) (106 + (n))          /* 0..5, GPIO3 */
#define JL_PAD_SD_B1(n) (112 + (n))          /* 0..11, GPIO3 */
#define JL_PADS 124

/* Electrical settings of a pad */
#define JL_PIN_OUT 0x00000070u               /* medium strength, slow edges */
#define JL_PIN_IN 0x00010000u                /* hysteresis, no resistor */
#define JL_PIN_IN_UP 0x0001B000u             /* 100 kohm to 3.3 V */
#define JL_PIN_IN_DOWN 0x00013000u           /* 100 kohm to ground */
#define JL_PIN_OPEN_DRAIN 0x00010860u        /* I2C, needs resistors on the board */
#define JL_PIN_ANALOG 0x00000000u
#define JL_PIN_SION 0x10u                    /* add to alt: the input works too while the pin is an output */
#define JL_PIN_GPIO 5u                       /* alt of the GPIO function, for every pad */

typedef struct {
	uint8_t pad, alt;
	uint16_t daisy;                          /* 0, or offset of the input selection register in IOMUXC */
	uint8_t select;
	int8_t level;                            /* GPIO: -1 input, 0 or 1 output with this level */
	uint32_t config;
} jl_rt_pin;

/* Outputs get their level before the pin is switched over, so there is no wrong pulse. */
void jl_rt_pins(const jl_rt_pin *p, int count);
void jl_rt_write(uint8_t pad, bool high);
bool jl_rt_read(uint8_t pad);

/* A signal of any frequency at a GPIO, 50 % duty: made in an interrupt, for up to some kHz.
 * hz = 0 stops. channel: one of the four timers of the PIT. */
void jl_rt_square(unsigned channel, uint8_t pad, float hz, uint8_t priority);

/* ------------------------------------------------------------ serial ports */

typedef struct {
	uint8_t unit;                            /* LPUART 1..8 */
	uint8_t *tx, *rx;                        /* buffers, sizes are powers of two */
	uint32_t tx_size, rx_size;
	volatile uint32_t tx_in, tx_out, rx_in, rx_out;
	volatile uint32_t errors, lost;          /* bad bytes; bytes without room */
	bool two_stops;                          /* 8N2 */
} jl_rt_uart;

/* The interrupt handler LPUARTn_IRQHandler of the program has to call jl_rt_uart_irq(). */
bool jl_rt_uart_start(jl_rt_uart *u, uint32_t baud, uint8_t priority);
bool jl_rt_uart_send(jl_rt_uart *u, const uint8_t *data, uint32_t len);     /* all or nothing */
uint32_t jl_rt_uart_receive(jl_rt_uart *u, uint8_t *data, uint32_t room);
void jl_rt_uart_irq(jl_rt_uart *u);
/* Divisors for a baud rate from 80 MHz. False: more than 2 % off */
bool jl_rt_uart_divisor(uint32_t baud, uint32_t *osr, uint32_t *sbr);

/* --------------------------------------------------------------------- CAN */

typedef struct { uint32_t id; uint8_t extended, len, data[8]; } jl_rt_can_frame;

#define JL_RT_CAN_QUEUES 2
typedef struct {
	uint8_t unit;                            /* FlexCAN 1 or 2 */
	/* Two queues, so that a long message in the second does not hold up the first.
	 * Sizes are powers of two. */
	jl_rt_can_frame *tx[JL_RT_CAN_QUEUES], *rx;
	uint32_t tx_size[JL_RT_CAN_QUEUES], rx_size;
	volatile uint32_t tx_in[JL_RT_CAN_QUEUES], tx_out[JL_RT_CAN_QUEUES], rx_in, rx_out;
	volatile uint32_t tx_since[JL_RT_CAN_QUEUES];     /* when the frame in the mailbox went in */
	volatile bool tx_busy[JL_RT_CAN_QUEUES];
	volatile uint32_t lost, sent, received;
	uint32_t kbit;
} jl_rt_can;

/* 24 MHz from the crystal. kbit: 10 to 1000. The program calls jl_rt_can_irq() from
 * CANn_IRQHandler, and jl_rt_can_step() now and then: frames that nobody has acknowledged
 * for half a second are thrown away with all that wait behind them. */
bool jl_rt_can_start(jl_rt_can *c, uint32_t kbit, uint8_t priority);
void jl_rt_can_stop(jl_rt_can *c);
bool jl_rt_can_send(jl_rt_can *c, int queue, const jl_rt_can_frame *f);
bool jl_rt_can_receive(jl_rt_can *c, jl_rt_can_frame *f);
void jl_rt_can_irq(jl_rt_can *c);
void jl_rt_can_step(jl_rt_can *c);
bool jl_rt_can_bus_off(const jl_rt_can *c);
uint32_t jl_rt_can_timing(uint32_t kbit);    /* value of CTRL1, 0: not possible */

/* --------------------------------------------------------------------- SPI */

typedef struct {
	uint8_t unit;                            /* LPSPI 1..4 */
	uint8_t cs;                              /* pad of the chip select, a GPIO output that is high */
	uint8_t mode;                            /* 0..3 */
	uint32_t hz;                             /* at most this fast */
	uint8_t read_flag, write_flag;           /* set in the register number to read or to write */
} jl_rt_spi_device;

void jl_rt_spi_start(unsigned unit);
/* tx or rx may be 0. False: no end within the time that it should take */
bool jl_rt_spi(const jl_rt_spi_device *d, const uint8_t *tx, uint8_t *rx, uint32_t len);
/* For jl_reg_bus of sense/jl_sensors.h, ctx is a jl_rt_spi_device */
bool jl_rt_spi_read(void *ctx, uint8_t reg, uint8_t *data, uint16_t len);
bool jl_rt_spi_write(void *ctx, uint8_t reg, uint8_t value);

/* --------------------------------------------------------------------- I2C */

typedef struct {
	uint8_t unit, address;                   /* LPI2C 1..4, address without the read bit */
	uint8_t scl, sda;                        /* pads, to free a bus that a chip holds */
	uint8_t alt;                             /* I2C function of both pads */
} jl_rt_i2c_device;

void jl_rt_i2c_start(unsigned unit);         /* 400 kHz */
/* Writes n_out bytes, then reads n_in bytes with a repeated start. Either may be 0. */
bool jl_rt_i2c(const jl_rt_i2c_device *d, const uint8_t *out, uint32_t n_out, uint8_t *in, uint32_t n_in);
bool jl_rt_i2c_read(void *ctx, uint8_t reg, uint8_t *data, uint16_t len);
bool jl_rt_i2c_write(void *ctx, uint8_t reg, uint8_t value);

#endif
