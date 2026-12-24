/*
 * From the reset to main() on the RT1064: boot header for its internal flash, vector
 * table, memory protection, caches, crashes. Needs the symbols of rt1064.ld, or with the
 * compiler of Keil those of rt1064.sct. Uses nothing from a C library.
 */
#include "jl_rt.h"
#include "jl_rt_regs.h"

/* Three linker scripts belong to this file. rt1064.ld: one program and nothing else.
 * rt1064_loader.ld and rt1064_slot.ld: the loader of update/ and a program that it starts.
 * The boot header is only in the first two. rt1064.sct is all three for Keil. */

typedef void (*handler)(void);

/* Addresses from the linker script. The linker of Keil makes names from those in rt1064.sct */
#ifdef __ARMCC_VERSION
#define KEIL(name) __asm__(name)
#else
#define KEIL(name)
#endif
extern void jl_rt_stack_top(void) KEIL("Image$$STACK$$ZI$$Limit");
extern uint32_t jl_rt_vectors_ram[] KEIL("Image$$VECTORS_RAM$$Base");
extern const uint32_t jl_rt_fast_from[] KEIL("Load$$FAST$$Base"), jl_rt_data_from[] KEIL("Load$$DATA$$Base");
extern uint32_t jl_rt_fast_start[] KEIL("Image$$FAST$$Base"), jl_rt_fast_end[] KEIL("Image$$FAST$$Limit");
extern uint32_t jl_rt_data_start[] KEIL("Image$$DATA$$Base"), jl_rt_data_end[] KEIL("Image$$DATA$$Limit");
extern uint32_t jl_rt_bss_start[] KEIL("Image$$ZERO$$ZI$$Base"), jl_rt_bss_end[] KEIL("Image$$ZERO$$ZI$$Limit");
/* weak: 0 for both, if the program has nothing in there and the linker leaves the region out */
extern uint32_t jl_rt_slow_start[] KEIL("Image$$SLOW$$ZI$$Base") __attribute__((weak));
extern uint32_t jl_rt_slow_end[] KEIL("Image$$SLOW$$ZI$$Limit") __attribute__((weak));

void Reset_Handler(void) __attribute__((noreturn));
void crash_entry(void);
void SysTick_Handler(void);

#define WEAK __attribute__((weak))
void LPUART1_IRQHandler(void) WEAK; void LPUART2_IRQHandler(void) WEAK; void LPUART3_IRQHandler(void) WEAK;
void LPUART4_IRQHandler(void) WEAK; void LPUART5_IRQHandler(void) WEAK; void LPUART6_IRQHandler(void) WEAK;
void LPUART7_IRQHandler(void) WEAK; void LPUART8_IRQHandler(void) WEAK;
void CAN1_IRQHandler(void) WEAK; void CAN2_IRQHandler(void) WEAK;
void ADC_ETC_IRQ0_IRQHandler(void) WEAK; void PIT_IRQHandler(void) WEAK;
void PWM1_FAULT_IRQHandler(void) WEAK; void PWM2_FAULT_IRQHandler(void) WEAK;
void PWM3_FAULT_IRQHandler(void) WEAK; void PWM4_FAULT_IRQHandler(void) WEAK;

/* What stays 0 here gets crash_entry() in the copy that is used */
__attribute__((section(".vectors"), used)) static const handler vectors[16u + JL_RT_IRQS] = {
	[0] = jl_rt_stack_top,
	[1] = Reset_Handler,
	[15] = SysTick_Handler,
	[16 + 20] = LPUART1_IRQHandler, [16 + 21] = LPUART2_IRQHandler, [16 + 22] = LPUART3_IRQHandler,
	[16 + 23] = LPUART4_IRQHandler, [16 + 24] = LPUART5_IRQHandler, [16 + 25] = LPUART6_IRQHandler,
	[16 + 26] = LPUART7_IRQHandler, [16 + 27] = LPUART8_IRQHandler,
	[16 + 36] = CAN1_IRQHandler, [16 + 37] = CAN2_IRQHandler,
	[16 + 118] = ADC_ETC_IRQ0_IRQHandler, [16 + 122] = PIT_IRQHandler,
	[16 + 106] = PWM1_FAULT_IRQHandler, [16 + 141] = PWM2_FAULT_IRQHandler,
	[16 + 146] = PWM3_FAULT_IRQHandler, [16 + 151] = PWM4_FAULT_IRQHandler,
};

/* ------------------------------------------------------------- boot header */

/* Two commands of the flash controller in one word */
#define LUT(cmd0, pads0, op0, cmd1, pads1, op1) ((uint32_t)(op0) | (uint32_t)(pads0) << 8 | (uint32_t)(cmd0) << 10 | \
	(uint32_t)(op1) << 16 | (uint32_t)(pads1) << 24 | (uint32_t)(cmd1) << 26)
enum { F_COMMAND = 1, F_ADDRESS = 2, F_WRITE = 8, F_READ = 9, F_DUMMY = 12, F_ONE = 0, F_FOUR = 2 };

/* "FlexSPI configuration block" for the 4 MB flash inside the RT1064. Same values as in
 * the example of NXP for the board EVKMIMXRT1064. */
__attribute__((section(".boot_flash"), used)) static const uint32_t boot_flash[128] = {
	[0] = 0x42464346u,                   /* "FCFB" */
	[1] = 0x56010400u,                   /* version 1.4.0 */
	[3] = 3u << 16 | 3u << 8 | 1u,       /* chip select times, read clock looped back through the DQS pad */
	[16] = 1u << 4,                      /* configure at a safe speed */
	[17] = 7u << 16 | 4u << 8 | 1u,      /* 120 MHz, four data lines, serial NOR */
	[20] = 0x400000u,                    /* 4 MB */
	[32 + 0] = LUT(F_COMMAND, F_ONE, 0xEB, F_ADDRESS, F_FOUR, 24),      /* read */
	[32 + 1] = LUT(F_DUMMY, F_FOUR, 6, F_READ, F_FOUR, 4),
	[32 + 4 * 1] = LUT(F_COMMAND, F_ONE, 0x05, F_READ, F_ONE, 4),       /* status */
	[32 + 4 * 3] = LUT(F_COMMAND, F_ONE, 0x06, 0, 0, 0),                /* write enable */
	[32 + 4 * 5] = LUT(F_COMMAND, F_ONE, 0x20, F_ADDRESS, F_ONE, 24),   /* erase 4 KB */
	[32 + 4 * 8] = LUT(F_COMMAND, F_ONE, 0xD8, F_ADDRESS, F_ONE, 24),   /* erase 64 KB */
	[32 + 4 * 9] = LUT(F_COMMAND, F_ONE, 0x02, F_ADDRESS, F_ONE, 24),   /* program a page */
	[32 + 4 * 9 + 1] = LUT(F_WRITE, F_ONE, 4, 0, 0, 0),
	[32 + 4 * 11] = LUT(F_COMMAND, F_ONE, 0x60, 0, 0, 0),               /* erase all */
	[112] = 256u, [113] = 4096u, [114] = 1u, [116] = 65536u,            /* page, sector, 30 MHz for commands, block */
};

static const struct { const void *start; uint32_t size, plugin, end; } boot_data __attribute__((section(".boot_data"), used)) = {
	(const void *)0x70000000u, 0x400000u, 0, 0xFFFFFFFFu
};

typedef struct { uint32_t header; const void *entry; uint32_t res0, dcd; const void *data, *self; uint32_t csf, res1; } boot_table;
__attribute__((section(".boot_table"), used)) static const boot_table boot = {
	0x412000D1u, vectors, 0, 0, &boot_data, &boot, 0, 0
};

/* ---------------------------------------------------------------- start-up */

static void copy(uint32_t *to, const uint32_t *end, const uint32_t *from)
{
	while (to < end)
		*to++ = *from++;
}

static void clear(uint32_t *to, const uint32_t *end)
{
	while (to < end)
		*to++ = 0;
}

static void region(uint32_t n, uint32_t address, uint32_t size_log2, uint32_t attributes)
{
	MPU_RBAR = address | 1u << 4 | n;
	MPU_RASR = attributes | (size_log2 - 1u) << 1 | 1u;
}

#define RW (3u << 24)
#define RO (6u << 24)
#define NO_CODE (1u << 28)
#define NORMAL (1u << 19 | 1u << 17 | 1u << 16)      /* with write-back caches */
#define DEVICE (1u << 16)

/* Everything that is not named here gives a fault. The processor also reads ahead by
 * itself, and must not do that in address ranges behind which there is no chip. */
static void protect(void)
{
	MPU_CTRL = 0;
	region(0, 0x00000000u, 17, RO | NORMAL);                /* ITCM: vectors, fast code */
	region(1, 0x20000000u, 17, RW | NORMAL | NO_CODE);      /* DTCM. The stack is at its lower end */
	region(2, 0x20200000u, 20, RW | NORMAL | NO_CODE);      /* OCRAM */
	MPU_RBAR = 0x70000000u | 1u << 4 | 3u;                  /* flash. jl_rt_flash.c closes it for a while */
	MPU_RASR = JL_RT_MPU_FLASH;
	region(4, 0x40000000u, 26, RW | DEVICE | NO_CODE);      /* peripherals */
	MPU_CTRL = 1u;
	__asm__ volatile("dsb\n\tisb");
}

static void caches_on(void)
{
	uint32_t set, way, sets, ways;

	__asm__ volatile("dsb\n\tisb");
	SCB_ICIALLU = 0;
	__asm__ volatile("dsb\n\tisb");
	SCB_CCR |= 1u << 17;
	__asm__ volatile("dsb\n\tisb");
	if (!(SCB_CCR & 1u << 16)) {
		SCB_CSSELR = 0;
		__asm__ volatile("dsb");
		sets = SCB_CCSIDR >> 13 & 0x7FFFu;
		ways = SCB_CCSIDR >> 3 & 0x3FFu;
		for (set = 0; set <= sets; set++)
			for (way = 0; way <= ways; way++)
				SCB_DCISW = set << 5 | way << 30;
		__asm__ volatile("dsb");
		SCB_CCR |= 1u << 16;
		__asm__ volatile("dsb\n\tisb");
	}
}

/* No floating point and no function from the fast memory in here before the copies are done */
void Reset_Handler(void)
{
	uint32_t i;

	__asm__ volatile("cpsid i");
	MPU_CTRL = 0;                        /* a loader may have been here before */
	SCB_VTOR = (uint32_t)vectors;
	SCB_CPACR |= 15u << 20;              /* floating point unit */
	__asm__ volatile("dsb\n\tisb");
	if (WDOG3_CS & 1u << 7) {            /* this one runs after a reset */
		WDOG3_CNT = 0xD928C520u;
		WDOG3_TOVAL = 0xFFFFu;
		WDOG3_CS = (WDOG3_CS & ~(1u << 7)) | 1u << 5;
	}
	*JL_RT_CCGR(3u) |= 3u << 16;
	*JL_RT_CCGR(5u) |= 3u << 10;
	WDOG1_WMCR = 0;
	WDOG2_WMCR = 0;

	copy(jl_rt_fast_start, jl_rt_fast_end, jl_rt_fast_from);
	copy(jl_rt_data_start, jl_rt_data_end, jl_rt_data_from);
	clear(jl_rt_bss_start, jl_rt_bss_end);
	clear(jl_rt_slow_start, jl_rt_slow_end);
	for (i = 0; i < 16u + JL_RT_IRQS; i++)
		jl_rt_vectors_ram[i] = (uint32_t)(vectors[i] ? vectors[i] : crash_entry);
	__asm__ volatile("dsb");
	SCB_VTOR = (uint32_t)jl_rt_vectors_ram;
	SCB_SHCSR |= 7u << 16;               /* separate faults for memory, bus, instructions */
	protect();
	caches_on();
	__asm__ volatile("cpsie i");
	(void)main();
	jl_rt_panic(JL_RT_CRASH_PROGRAM);
	for (;;)
		;
}

/* ----------------------------------------------------------------- crashes */

#define CRASH_MAGIC 0x4A4C4352u
static struct { uint32_t magic; jl_rt_crash c; } record __attribute__((section(".bss.jl_noinit")));

WEAK void jl_rt_crash_hook(void) { }

__attribute__((noreturn)) static void restart(void)
{
	jl_rt_crash_hook();
	record.magic = CRASH_MAGIC;
	__asm__ volatile("dsb");
	SCB_AIRCR = 0x05FA0004u;
	for (;;)
		;
}

void jl_rt_restart(void)
{
	(void)jl_rt_lock();
	jl_rt_crash_hook();
	jl_rt_barrier();
	SCB_AIRCR = 0x05FA0004u;
	for (;;)
		;
}

void jl_rt_start_program(uint32_t table)
{
	const uint32_t *t = (const uint32_t *)table;
	uint32_t i;

	(void)jl_rt_lock();
	SYST_CSR = 0;
	for (i = 0; i < JL_RT_IRQS; i += 32u)
		*JL_RT_NVIC_ICER(i) = 0xFFFFFFFFu;
	SCB_ICSR = 1u << 25;                 /* no tick is waiting */
	MPU_CTRL = 0;
	SCB_VTOR = table;
	jl_rt_barrier();
	__asm__ volatile("movs r3, #0\n\tmsr control, r3\n\tmsr msp, %0\n\tisb\n\tbx %1" : : "r"(t[0]), "r"(t[1]) : "r3");
	for (;;)
		;
}

void jl_rt_crash_c(const uint32_t *frame, uint32_t number);
__attribute__((noreturn, used)) void jl_rt_crash_c(const uint32_t *frame, uint32_t number)
{
	uint32_t a = (uint32_t)frame;

	record.c.code = number < 16u ? JL_RT_CRASH_FAULT : JL_RT_CRASH_INTERRUPT | (number - 16u) << 8;
	record.c.cfsr = SCB_CFSR;
	record.c.pc = record.c.lr = 0;
	if (a >= 0x20000000u && a <= 0x20020000u - 32u && !(a & 3u)) {
		record.c.lr = frame[5];
		record.c.pc = frame[6];
	}
	restart();
}

/* The stack may be what went wrong, so start with an empty one: its address is the first vector */
__attribute__((naked)) void crash_entry(void)
{
	__asm__ volatile("cpsid i\n\tmrs r0, msp\n\tmrs r1, ipsr\n\tmovs r2, #0\n\tldr r2, [r2]\n\tmsr msp, r2\n\tb jl_rt_crash_c");
}

void jl_rt_panic(uint32_t code)
{
	(void)jl_rt_lock();
	record.c.code = code;
	record.c.pc = (uint32_t)__builtin_return_address(0);
	record.c.lr = record.c.cfsr = 0;
	restart();
}

bool jl_rt_last_crash(jl_rt_crash *c)
{
	bool was = record.magic == CRASH_MAGIC;

	record.magic = 0;
	*c = record.c;
	return was;
}

/* --------------------------- what the compiler calls without being asked */

void *memcpy(void *to, const void *from, __SIZE_TYPE__ n);
void *memmove(void *to, const void *from, __SIZE_TYPE__ n);
void *memset(void *to, int value, __SIZE_TYPE__ n);
int memcmp(const void *a, const void *b, __SIZE_TYPE__ n);

void *memcpy(void *to, const void *from, __SIZE_TYPE__ n)
{
	uint8_t *t = to;
	const uint8_t *f = from;

	if (!(((uint32_t)t | (uint32_t)f) & 3u))
		for (; n >= 4; n -= 4, t += 4, f += 4)
			*(uint32_t *)(void *)t = *(const uint32_t *)(const void *)f;
	while (n--)
		*t++ = *f++;
	return to;
}

void *memmove(void *to, const void *from, __SIZE_TYPE__ n)
{
	uint8_t *t = to;
	const uint8_t *f = from;

	if (t <= f || t >= f + n)
		return memcpy(to, from, n);
	while (n--)
		t[n] = f[n];
	return to;
}

void *memset(void *to, int value, __SIZE_TYPE__ n)
{
	uint8_t *t = to;
	uint32_t w = (uint32_t)(uint8_t)value * 0x01010101u;

	if (!((uint32_t)t & 3u))
		for (; n >= 4; n -= 4, t += 4)
			*(uint32_t *)(void *)t = w;
	while (n--)
		*t++ = (uint8_t)value;
	return to;
}

int memcmp(const void *a, const void *b, __SIZE_TYPE__ n)
{
	const uint8_t *x = a, *y = b;

	for (; n--; x++, y++)
		if (*x != *y)
			return *x - *y;
	return 0;
}

#ifdef __clang__                             /* the compiler of Keil too: the names of the Arm ABI, no C library needed */
#define COPIES(name) \
	void __aeabi_mem##name(void *to, const void *from, __SIZE_TYPE__ n); \
	void __aeabi_mem##name(void *to, const void *from, __SIZE_TYPE__ n)
COPIES(cpy) { (void)memcpy(to, from, n); }
COPIES(cpy4) { (void)memcpy(to, from, n); }
COPIES(cpy8) { (void)memcpy(to, from, n); }
COPIES(move) { (void)memmove(to, from, n); }
COPIES(move4) { (void)memmove(to, from, n); }
COPIES(move8) { (void)memmove(to, from, n); }

#define FILLS(size) \
	void __aeabi_memset##size(void *to, __SIZE_TYPE__ n, int value); \
	void __aeabi_memclr##size(void *to, __SIZE_TYPE__ n); \
	void __aeabi_memset##size(void *to, __SIZE_TYPE__ n, int value) { (void)memset(to, value, n); } \
	void __aeabi_memclr##size(void *to, __SIZE_TYPE__ n) { (void)memset(to, 0, n); }
FILLS() FILLS(4) FILLS(8)
#endif

#ifdef __ARMCC_VERSION                       /* the linker of Keil looks for it as soon as there is a main() */
void __main(void);
void __main(void) { Reset_Handler(); }
#endif
