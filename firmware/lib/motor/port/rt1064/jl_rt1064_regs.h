/*
 * The few registers of the i.MX RT1060/RT1064 that this port uses, written from
 * the reference manual (rev. 3), so that the library needs no vendor files.
 * A test can move them to normal memory with -DJL_RT_FAKE.
 */
#ifndef JL_RT1064_REGS_H
#define JL_RT1064_REGS_H

#include <stdint.h>

#ifdef JL_RT_FAKE
extern uint8_t *jl_rt_fake(uint32_t address);
#define JL_RT_AT(type, address) ((volatile type *)(void *)jl_rt_fake(address))
#else
#define JL_RT_AT(type, address) ((volatile type *)(address))
#endif

/* ------------------------------------------------------------- FlexPWM, 55 */
typedef struct {
	uint16_t CNT, INIT, CTRL2, CTRL, RES0, VAL0, FRACVAL1, VAL1, FRACVAL2, VAL2, FRACVAL3, VAL3,
		FRACVAL4, VAL4, FRACVAL5, VAL5, FRCTRL, OCTRL, STS, INTEN, DMAEN, TCTRL, DISMAP0, DISMAP1,
		DTCNT0, DTCNT1, RES1[22];
} jl_rt_pwm_sm;

typedef struct {
	jl_rt_pwm_sm SM[4];
	uint16_t OUTEN, MASK, SWCOUT, DTSRCSEL, MCTRL, MCTRL2, FCTRL, FSTS, FFILT, FTST, FCTRL2;
} jl_rt_pwm;

#define JL_RT_PWM(n) JL_RT_AT(jl_rt_pwm, 0x403DC000u + 0x4000u * ((n) - 1u))

#define PWM_CTRL2_DBGEN 0x8000u       /* left at 0: outputs off while the debugger stops the core */
#define PWM_CTRL2_INIT_LOCAL 0x0000u
#define PWM_CTRL2_INIT_MASTER_SYNC 0x0200u
#define PWM_CTRL2_FORCE_LOCAL 0x0000u
#define PWM_CTRL2_FORCE_MASTER 0x0008u
#define PWM_CTRL2_FORCE_EXT 0x0030u
#define PWM_CTRL2_FORCE 0x0040u
#define PWM_CTRL_FULL 0x0400u
#define PWM_CTRL_LDFQ(n) ((uint16_t)((uint32_t)(n) << 12))
#define PWM_TCTRL_VAL4 0x0010u
#define PWM_TCTRL_TRGFRQ 0x1000u
#define PWM_MCTRL_LDOK(n) ((uint16_t)(n))
#define PWM_MCTRL_CLDOK(n) ((uint16_t)((uint32_t)(n) << 4))
#define PWM_MCTRL_RUN(n) ((uint16_t)((uint32_t)(n) << 8))
#define PWM_MASK_A(n) ((uint16_t)((uint32_t)(n) << 8))
#define PWM_MASK_B(n) ((uint16_t)((uint32_t)(n) << 4))
#define PWM_MASK_NOW 0xF000u
#define PWM_OUTEN_A(n) ((uint16_t)((uint32_t)(n) << 8))
#define PWM_OUTEN_B(n) ((uint16_t)((uint32_t)(n) << 4))

/* ------------------------------------------------------------- ADC_ETC, 67 */
typedef struct { uint32_t CTRL, COUNTER, CHAIN[4], RESULT[4]; } jl_rt_etc_trig;
typedef struct { uint32_t CTRL, DONE0_1_IRQ, DONE2_ERR_IRQ, DMA_CTRL; jl_rt_etc_trig TRIG[8]; } jl_rt_etc;
#define JL_RT_ETC JL_RT_AT(jl_rt_etc, 0x403B0000u)

/* ----------------------------------------------------------------- ADC, 66 */
typedef struct { uint32_t HC[8], HS, R[8], CFG, GC, GS, CV, OFS, CAL; } jl_rt_adc;
#define JL_RT_ADC(n) JL_RT_AT(jl_rt_adc, 0x400C4000u + 0x4000u * ((n) - 1u))

/* --------------------------------------------------------------- XBAR1, 61 */
#define JL_RT_XBAR1_SEL JL_RT_AT(uint16_t, 0x403BC000u)

/* --------------------------------------------------------------- QTimer, 54 */
typedef struct {
	uint16_t COMP1, COMP2, CAPT, LOAD, HOLD, CNTR, CTRL, SCTRL, CMPLD1, CMPLD2, CSCTRL, FILT, DMA, RES[2], ENBL;
} jl_rt_tmr_ch;
typedef struct { jl_rt_tmr_ch CH[4]; } jl_rt_tmr;
#define JL_RT_TMR(n) JL_RT_AT(jl_rt_tmr, 0x401DC000u + 0x4000u * ((n) - 1u))

/* ---------------------------------------------------------------- GPIO, 12 */
#define JL_RT_GPIO(n) ((n) == 5u ? 0x400C0000u : 0x401B8000u + 0x4000u * ((n) - 1u))
#define JL_RT_GPIO_SET(n) JL_RT_AT(uint32_t, JL_RT_GPIO(n) + 0x84u)
#define JL_RT_GPIO_CLEAR(n) JL_RT_AT(uint32_t, JL_RT_GPIO(n) + 0x88u)

/* ------------------------------------------------------------------ others */
#define JL_RT_CCGR(n) JL_RT_AT(uint32_t, 0x400FC068u + 4u * (n))
#define JL_RT_NVIC_ISER(irq) JL_RT_AT(uint32_t, 0xE000E100u + 4u * ((irq) / 32u))
#define JL_RT_NVIC_IPR(irq) JL_RT_AT(uint8_t, 0xE000E400u + (irq))

#define JL_RT_IRQ_ADC_ETC0 118u

/* Numbers of the crossbar, table 4-5 and 4-8 */
#define XBAR_IN_QTIMER3(ch) (32u + (ch))
#define XBAR_IN_PWM_TRIG(pwm, sm) (40u + 4u * ((pwm) - 1u) + (sm))
#define XBAR_OUT_ADC_ETC_TRIG(n) (103u + (n))      /* 0..3 */

#endif
