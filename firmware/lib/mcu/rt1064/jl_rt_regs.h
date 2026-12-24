/*
 * The registers of the i.MX RT1060/RT1064 that this library uses, written from the
 * reference manual (rev. 3). No vendor files are needed.
 */
#ifndef JL_RT_REGS_H
#define JL_RT_REGS_H

#include "jl_rt_at.h"

#define R32(address) (*JL_RT_AT(uint32_t, address))
#define R16(address) (*JL_RT_AT(uint16_t, address))

static inline void jl_rt_barrier(void)
{
#if defined(__arm__) && !defined(JL_RT_FAKE)
	__asm__ volatile("dsb\n\tisb");
#endif
}

/* ----------------------------------------------------------- Cortex-M7 */
#define SYST_CSR R32(0xE000E010u)
#define SYST_RVR R32(0xE000E014u)
#define SYST_CVR R32(0xE000E018u)
#define SCB_ICSR R32(0xE000ED04u)
#define SCB_VTOR R32(0xE000ED08u)
#define SCB_AIRCR R32(0xE000ED0Cu)
#define SCB_CCR R32(0xE000ED14u)
#define SCB_SHPR3 R32(0xE000ED20u)
#define SCB_SHCSR R32(0xE000ED24u)
#define SCB_CFSR R32(0xE000ED28u)
#define SCB_CCSIDR R32(0xE000ED80u)
#define SCB_CSSELR R32(0xE000ED84u)
#define SCB_CPACR R32(0xE000ED88u)
#define SCB_ICIALLU R32(0xE000EF50u)
#define SCB_DCIMVAC R32(0xE000EF5Cu)
#define SCB_DCISW R32(0xE000EF60u)
#define MPU_CTRL R32(0xE000ED94u)
#define MPU_RBAR R32(0xE000ED9Cu)
#define MPU_RASR R32(0xE000EDA0u)
#define DEMCR R32(0xE000EDFCu)
#define DWT_CTRL R32(0xE0001000u)
#define DWT_CYCCNT R32(0xE0001004u)
#define DWT_LAR R32(0xE0001FB0u)

/* Region of the flash: read only, normal memory with write-back caches, 4 MB */
#define JL_RT_MPU_FLASH (6u << 24 | 1u << 19 | 1u << 17 | 1u << 16 | 21u << 1 | 1u)

/* -------------------------------------------------------------- clocks */
#define CCM_CSR R32(0x400FC008u)
#define CCM_CACRR R32(0x400FC010u)
#define CCM_CBCDR R32(0x400FC014u)
#define CCM_CBCMR R32(0x400FC018u)
#define CCM_CSCMR1 R32(0x400FC01Cu)
#define CCM_CSCMR2 R32(0x400FC020u)
#define CCM_CSCDR1 R32(0x400FC024u)
#define CCM_CSCDR2 R32(0x400FC038u)
#define CCM_CDHIPR R32(0x400FC048u)
#define CCM_CLPCR R32(0x400FC054u)
#define PLL_ARM R32(0x400D8000u)
#define PLL_USB1 R32(0x400D8010u)
#define PLL_SYS R32(0x400D8030u)
#define PLL_LOCK 0x80000000u
#define PLL_BYPASS 0x00010000u
#define PLL_ENABLE 0x00002000u
#define PLL_BIT12 0x00001000u            /* PLL_ARM and PLL_SYS: power down. PLL_USB1: power up */
#define DCDC_REG0 R32(0x40080000u)
#define DCDC_REG3 R32(0x4008000Cu)
#define GPR(n) R32(0x400AC000u + 4u * (n))
#define SRC_SRSR R32(0x400F8008u)

/* ------------------------------ FlexSPI2, the controller of the flash */
#define FLEXSPI2_MCR0 R32(0x402A4000u)
#define FLEXSPI2_INTR R32(0x402A4014u)
#define FLEXSPI2_LUTKEY R32(0x402A4018u)
#define FLEXSPI2_LUTCR R32(0x402A401Cu)
#define FLEXSPI2_FLSHCR2A1 R32(0x402A4080u)
#define FLEXSPI2_IPCR0 R32(0x402A40A0u)
#define FLEXSPI2_IPCR1 R32(0x402A40A4u)
#define FLEXSPI2_IPCMD R32(0x402A40B0u)
#define FLEXSPI2_IPRXFCR R32(0x402A40B8u)
#define FLEXSPI2_IPTXFCR R32(0x402A40BCu)
#define FLEXSPI2_STS0 R32(0x402A40E0u)
#define FLEXSPI2_IPRXFSTS R32(0x402A40F0u)
#define FLEXSPI2_RFDR(n) R32(0x402A4100u + 4u * (n))
#define FLEXSPI2_TFDR(n) R32(0x402A4180u + 4u * (n))
#define FLEXSPI2_LUT(n) R32(0x402A4200u + 4u * (n))
#define FSPI_DONE 0x0001u
#define FSPI_ERRORS 0x000Au                  /* command not granted in time, command error */
#define FSPI_ROOM 0x0040u                    /* room in the queue for sending */

/* ------------------------------------------------------------ watchdog */
#define WDOG1_WCR R16(0x400B8000u)
#define WDOG1_WSR R16(0x400B8002u)
#define WDOG1_WMCR R16(0x400B8008u)
#define WDOG2_WMCR R16(0x400D0008u)
#define WDOG3_CS R32(0x400BC000u)
#define WDOG3_CNT R32(0x400BC004u)
#define WDOG3_TOVAL R32(0x400BC008u)

/* ---------------------------------------------------------- PIT, 24 MHz */
#define PIT_MCR R32(0x40084000u)
#define PIT_LDVAL(n) R32(0x40084100u + 16u * (n))
#define PIT_CVAL(n) R32(0x40084104u + 16u * (n))
#define PIT_TCTRL(n) R32(0x40084108u + 16u * (n))
#define PIT_TFLG(n) R32(0x4008410Cu + 16u * (n))

/* ---------------------------------------------------------------- GPIO */
typedef struct { uint32_t DR, GDIR, PSR, ICR1, ICR2, IMR, ISR, EDGE, RES[25], SET, CLR, TOG; } jl_rt_gpio_regs;
#define GPIO(n) JL_RT_AT(jl_rt_gpio_regs, (n) == 5u ? 0x400C0000u : 0x401B8000u + 0x4000u * ((n) - 1u))

/* -------------------------------------------------------------- LPUART */
typedef struct { uint32_t VERID, PARAM, GLOBAL, PINCFG, BAUD, STAT, CTRL, DATA, MATCH, MODIR, FIFO, WATER; } jl_rt_uart_regs;
#define UART(n) JL_RT_AT(jl_rt_uart_regs, 0x40184000u + 0x4000u * ((n) - 1u))
#define UART_STAT_TDRE 0x00800000u
#define UART_STAT_TC 0x00400000u
#define UART_STAT_RDRF 0x00200000u
#define UART_STAT_ERRORS 0x000F0000u     /* overrun, noise, framing, parity */
#define UART_STAT_CLEAR 0xC01FC000u      /* all flags that are cleared by writing 1 */
#define UART_CTRL_TIE 0x00800000u
#define UART_CTRL_RIE 0x00200000u
#define UART_CTRL_TE 0x00080000u
#define UART_CTRL_RE 0x00040000u
#define UART_FIFO_RXEMPT 0x00400000u

/* --------------------------------------------------------------- LPSPI */
typedef struct {
	uint32_t VERID, PARAM, RES0[2], CR, SR, IER, DER, CFGR0, CFGR1, RES1[2], DMR0, DMR1, RES2[2], CCR, RES3[5],
		FCR, FSR, TCR, TDR, RES4[2], RSR, RDR;
} jl_rt_spi_regs;
#define SPI(n) JL_RT_AT(jl_rt_spi_regs, 0x40394000u + 0x4000u * ((n) - 1u))

/* --------------------------------------------------------------- LPI2C */
typedef struct {
	uint32_t VERID, PARAM, RES0[2], MCR, MSR, MIER, MDER, MCFGR0, MCFGR1, MCFGR2, MCFGR3, RES1[4], MDMR, RES2,
		MCCR0, RES3, MCCR1, RES4, MFCR, MFSR, MTDR, RES5[3], MRDR;
} jl_rt_i2c_regs;
#define I2C(n) JL_RT_AT(jl_rt_i2c_regs, 0x403F0000u + 0x4000u * ((n) - 1u))
#define I2C_MSR_NDF 0x0400u
#define I2C_MSR_SDF 0x0200u
#define I2C_MSR_ERRORS 0x3C00u           /* pin low, FIFO, arbitration, no acknowledge */
#define I2C_MSR_CLEAR 0x7F00u
#define I2C_CMD_SEND 0x000u
#define I2C_CMD_RECEIVE 0x100u
#define I2C_CMD_STOP 0x200u
#define I2C_CMD_START 0x400u

/* ------------------------------------------------------------- FlexCAN */
typedef struct { uint32_t CS, ID, WORD[2]; } jl_rt_can_box;
typedef struct {
	uint32_t MCR, CTRL1, TIMER, RES0, RXMGMASK, RX14MASK, RX15MASK, ECR, ESR1, IMASK2, IMASK1, IFLAG2, IFLAG1, CTRL2,
		ESR2, RES1[2], CRCR, RXFGMASK, RXFIR, RES2[12];
	jl_rt_can_box MB[64];
	uint32_t RES3[256], RXIMR[64];
} jl_rt_can_regs;
#define CAN(n) JL_RT_AT(jl_rt_can_regs, 0x401D0000u + 0x4000u * ((n) - 1u))
#define CAN_MCR_MDIS 0x80000000u
#define CAN_MCR_FRZ 0x40000000u
#define CAN_MCR_RFEN 0x20000000u
#define CAN_MCR_HALT 0x10000000u
#define CAN_MCR_NOT_RDY 0x08000000u
#define CAN_MCR_SOFT_RST 0x02000000u
#define CAN_MCR_FRZ_ACK 0x01000000u
#define CAN_MCR_WRN_EN 0x00200000u
#define CAN_MCR_LPM_ACK 0x00100000u
#define CAN_MCR_SRX_DIS 0x00020000u
#define CAN_MCR_IRMQ 0x00010000u
#define CAN_MCR_AEN 0x00001000u
#define CAN_CS_INACTIVE 0x08000000u
#define CAN_CS_ABORT 0x09000000u
#define CAN_CS_SEND 0x0C000000u
#define CAN_CS_SRR 0x00400000u
#define CAN_CS_IDE 0x00200000u
#define CAN_CS_RTR 0x00100000u

/* ---------------------------------------------------------- interrupts */
#define IRQ_UART(n) (19u + (n))
#define IRQ_CAN(n) (35u + (n))
#define IRQ_PIT 122u
#define JL_RT_IRQS 160u

#endif
