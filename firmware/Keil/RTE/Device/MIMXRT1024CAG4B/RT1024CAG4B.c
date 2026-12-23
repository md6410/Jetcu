#include "main.h"
#include "fsl_gpio.h"
#include "fsl_lpuart_cmsis.h"
#include "fsl_lpi2c_cmsis.h"
#include "fsl_lpspi_cmsis.h"
#include "fsl_iomuxc.h"
#include "fsl_clock.h"
#include "fsl_cmp.h"
#include "fsl_adc.h"
#include "fsl_pwm.h"
#include "fsl_xbara.h"
#include "fsl_xbarb.h"
#include "fsl_qtmr.h"
#include "fsl_aoi.h"
#include "fsl_pit.h"
#include "fsl_edma.h"
#include "fsl_dmamux.h"
#include "fsl_gpt.h"
//#include "Driver_USART.h"
 
#define Stack_Size                   0x2000
#define Heap_Size                    0x2000
 
 

#if DEBUG_EN
  
 	#if ((DEBUG_SERIAL_INDEX==1)&&RTE_USART1)
	static ARM_DRIVER_USART * debugUartdrv = &Driver_USART1;	
	static LPUART_Type * debugUart_R=LPUART1;  
	#elif ((DEBUG_SERIAL_INDEX==2)&&RTE_USART2)
	static ARM_DRIVER_USART * debugUartdrv = &Driver_USART2; 
	static LPUART_Type * debugUart_R=LPUART2;
	#elif ((DEBUG_SERIAL_INDEX==3)&&RTE_USART3)
	static ARM_DRIVER_USART * debugUartdrv = &Driver_USART3;	
	static LPUART_Type * debugUart_R=LPUART3;
	#elif ((DEBUG_SERIAL_INDEX==4)&&RTE_USART4)
	static ARM_DRIVER_USART * debugUartdrv = &Driver_USART4;		
	static LPUART_Type * debugUart_R=LPUART4;
	#elif ((DEBUG_SERIAL_INDEX==5)&&RTE_USART5)
	static ARM_DRIVER_USART * debugUartdrv = &Driver_USART5;	
	static LPUART_Type * debugUart_R=LPUART5;
	#elif ((DEBUG_SERIAL_INDEX==6)&&RTE_USART6)
	static ARM_DRIVER_USART * debugUartdrv = &Driver_USART6;	
	static LPUART_Type * debugUart_R=LPUART6;
	#elif ((DEBUG_SERIAL_INDEX==7)&&RTE_USART7)
	static ARM_DRIVER_USART * debugUartdrv = &Driver_USART7;	
	static LPUART_Type * debugUart_R=LPUART7;
	#elif ((DEBUG_SERIAL_INDEX==8)&&RTE_USART8)
	static ARM_DRIVER_USART * debugUartdrv = &Driver_USART8;	
	static LPUART_Type * debugUart_R=LPUART8;
	#endif
	extern void debugUartCallback(uint32_t event); 
#endif
 
 
 
 #if CURRENT_SENS_EN 

	#if	  ((CURRENT_SENS_I2C_INDEX==0)&&RTE_I2C1)
	static ARM_DRIVER_I2C* curSensDrv=&Driver_I2C0;
	#elif ((CURRENT_SENS_I2C_INDEX==1)&&RTE_I2C2)
	static ARM_DRIVER_I2C* curSensDrv=&Driver_I2C1;
	#elif ((CURRENT_SENS_I2C_INDEX==2)&&RTE_I2C3)
	static ARM_DRIVER_I2C* curSensDrv=&Driver_I2C2;
	#endif

#endif



#if CAN_LINK_EN 

	#if	  (CAN_LINK_CAN_INDEX==0) 
	extern ARM_DRIVER_CAN Driver_CAN1;
	static ARM_DRIVER_CAN* canLinkDriver=&Driver_CAN1;
	#elif (CAN_LINK_CAN_INDEX==1)
	extern ARM_DRIVER_CAN Driver_CAN2;
	static ARM_DRIVER_CAN* canLinkDriver=&Driver_CAN2;
	#endif

 uint32_t                        rx_obj_idx  = 0xFFFFFFFFU;
 uint32_t                        tx_obj_idx  = 0xFFFFFFFFU;
 
 
#endif

//******************************************************************************
//* 														BOOOTLOADER VALS
//******************************************************************************/


 


//*******************************************************************************
//* 										LOW LEVEL BOARD CONFIGS FUNCTIONS
//******************************************************************************/



//*****************************CLOCK CONFIGS FUNCTIONS*****************************
 
//*****************************MPU CONFIGS FUNCTIONS*****************************
 
 
 
 
 
//******************************************************************************
//* 														BOOOTLOADER VALS
//******************************************************************************/

 
#if defined(XIP_BOOT_HEADER_ENABLE) && (XIP_BOOT_HEADER_ENABLE == 1)
#if defined(__CC_ARM) || defined(__ARMCC_VERSION) || defined(__GNUC__)
__attribute__((section(".boot_hdr.conf"), used))
#elif defined(__ICCARM__)
#pragma location = ".boot_hdr.conf"
#endif

const flexspi_nor_config_t qspiflash_config = {
    .memConfig =
        {
            .tag                  = FLEXSPI_CFG_BLK_TAG,
            .version              = FLEXSPI_CFG_BLK_VERSION,
            .readSampleClkSrc     = kFlexSPIReadSampleClk_LoopbackInternally,
            .csHoldTime           = 3u,
            .csSetupTime          = 3u,
            .controllerMiscOption = (1u << kFlexSpiMiscOffset_SafeConfigFreqEnable),
            .deviceType           = kFlexSpiDeviceType_SerialNOR,
            .sflashPadType        = kSerialFlash_4Pads,
            .serialClkFreq        = kFlexSpiSerialClk_60MHz,
            .sflashA1Size         = 4u * 1024u * 1024u,
            .lookupTable =
                {
                    // Read LUTs
                    [0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0xEB, RADDR_SDR, FLEXSPI_4PAD, 0x18),
                    [1] = FLEXSPI_LUT_SEQ(DUMMY_SDR, FLEXSPI_4PAD, 0x06, READ_SDR, FLEXSPI_4PAD, 0x04),

                    // Read Status LUTs
                    [4 * 1 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0x05, READ_SDR, FLEXSPI_1PAD, 0x04),

                    // Write Enable LUTs
                    [4 * 3 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0x06, STOP, FLEXSPI_1PAD, 0x0),

                    // Erase Sector LUTs
                    [4 * 5 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0x20, RADDR_SDR, FLEXSPI_1PAD, 0x18),

                    // Erase Block LUTs
                    [4 * 8 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0xD8, RADDR_SDR, FLEXSPI_1PAD, 0x18),

                    // Pape Program LUTs
                    [4 * 9 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0x02, RADDR_SDR, FLEXSPI_1PAD, 0x18),
                    [4 * 9 + 1] = FLEXSPI_LUT_SEQ(WRITE_SDR, FLEXSPI_1PAD, 0x04, STOP, FLEXSPI_1PAD, 0x0),

                    // Erase Chip LUTs
                    [4 * 11 + 0] = FLEXSPI_LUT_SEQ(CMD_SDR, FLEXSPI_1PAD, 0x60, STOP, FLEXSPI_1PAD, 0x0),
                },
        },
    .pageSize           = 256u,
    .sectorSize         = 4u * 1024u,
    .ipcmdSerialClkFreq = 1u,
    .blockSize          = 64u * 1024u,
    .isUniformBlockSize = false,
};
#endif /* XIP_BOOT_HEADER_ENABLE */

//*
//*
//*
//*
//*******************************************************************************
//* 										LOW LEVEL BOARD CONFIGS FUNCTIONS
//******************************************************************************/
//* 
//*

/*******************************************************************************
 ******************* Configuration BOARD_BootClockRUN_400M *********************
 ******************************************************************************/


/*******************************************************************************
 ******************* Configuration BOARD_BootClockRUN_400M *********************
 ******************************************************************************/
/*******************************************************************************
 * Definitions for BOARD_BootClockRUN_400M configuration
 ******************************************************************************/

#define BOARD_BOOTCLOCKRUN_400M_CORE_CLOCK        396000000U//396000000U  /*!< Core clock frequency: 396000000Hz */

/* Clock outputs (values are in Hz): */
#define BOARD_BOOTCLOCKRUN_400M_AHB_CLK_ROOT          396000000UL
#define BOARD_BOOTCLOCKRUN_400M_CAN_CLK_ROOT          40000000UL
#define BOARD_BOOTCLOCKRUN_400M_CKIL_SYNC_CLK_ROOT    32768UL
#define BOARD_BOOTCLOCKRUN_400M_CLKO1_CLK             0UL
#define BOARD_BOOTCLOCKRUN_400M_CLKO2_CLK             0UL
#define BOARD_BOOTCLOCKRUN_400M_CLK_1M                1000000UL
#define BOARD_BOOTCLOCKRUN_400M_CLK_24M               24000000UL
#define BOARD_BOOTCLOCKRUN_400M_ENET_125M_CLK         0UL
#define BOARD_BOOTCLOCKRUN_400M_ENET_25M_REF_CLK      0UL
#define BOARD_BOOTCLOCKRUN_400M_ENET_500M_REF_CLK     500000000UL
#define BOARD_BOOTCLOCKRUN_400M_ENET_REF_CLK          0UL
#define BOARD_BOOTCLOCKRUN_400M_ENET_TX_CLK           0UL
#define BOARD_BOOTCLOCKRUN_400M_FLEXIO1_CLK_ROOT      30000000UL
#define BOARD_BOOTCLOCKRUN_400M_FLEXSPI_CLK_ROOT      132000000UL
#define BOARD_BOOTCLOCKRUN_400M_GPT1_IPG_CLK_HIGHFREQ 49500000UL
#define BOARD_BOOTCLOCKRUN_400M_GPT2_IPG_CLK_HIGHFREQ 49500000UL
#define BOARD_BOOTCLOCKRUN_400M_IPG_CLK_ROOT          99000000UL
#define BOARD_BOOTCLOCKRUN_400M_LPI2C_CLK_ROOT        60000000UL
#define BOARD_BOOTCLOCKRUN_400M_LPSPI_CLK_ROOT        105600000UL
#define BOARD_BOOTCLOCKRUN_400M_MQS_MCLK              63529411UL
#define BOARD_BOOTCLOCKRUN_400M_PERCLK_CLK_ROOT       49500000UL
#define BOARD_BOOTCLOCKRUN_400M_SAI1_CLK_ROOT         63529411UL
#define BOARD_BOOTCLOCKRUN_400M_SAI1_MCLK1            63529411UL
#define BOARD_BOOTCLOCKRUN_400M_SAI1_MCLK2            63529411UL
#define BOARD_BOOTCLOCKRUN_400M_SAI1_MCLK3            30000000UL
#define BOARD_BOOTCLOCKRUN_400M_SAI2_CLK_ROOT         63529411UL
#define BOARD_BOOTCLOCKRUN_400M_SAI2_MCLK1            63529411UL
#define BOARD_BOOTCLOCKRUN_400M_SAI2_MCLK2            0UL
#define BOARD_BOOTCLOCKRUN_400M_SAI2_MCLK3            30000000UL
#define BOARD_BOOTCLOCKRUN_400M_SAI3_CLK_ROOT         63529411UL
#define BOARD_BOOTCLOCKRUN_400M_SAI3_MCLK1            63529411UL
#define BOARD_BOOTCLOCKRUN_400M_SAI3_MCLK2            0UL
#define BOARD_BOOTCLOCKRUN_400M_SAI3_MCLK3            30000000UL
#define BOARD_BOOTCLOCKRUN_400M_SEMC_CLK_ROOT         49500000UL
#define BOARD_BOOTCLOCKRUN_400M_SPDIF0_CLK_ROOT       30000000UL
#define BOARD_BOOTCLOCKRUN_400M_SPDIF0_EXTCLK_OUT     0UL
#define BOARD_BOOTCLOCKRUN_400M_TRACE_CLK_ROOT        132000000UL
#define BOARD_BOOTCLOCKRUN_400M_UART_CLK_ROOT         80000000UL
#define BOARD_BOOTCLOCKRUN_400M_USBPHY1_CLK           0UL
#define BOARD_BOOTCLOCKRUN_400M_USDHC1_CLK_ROOT       176000000UL
#define BOARD_BOOTCLOCKRUN_400M_USDHC2_CLK_ROOT       176000000UL


/* TEXT BELOW IS USED AS SETTING FOR TOOLS ****************************************
!!Configuration
name: BOARD_BootClockRUN_400M
outputs:
- {id: AHB_CLK_ROOT.outFreq, value: 396 MHz}
- {id: CAN_CLK_ROOT.outFreq, value: 40 MHz}
- {id: CKIL_SYNC_CLK_ROOT.outFreq, value: 32.768 kHz}
- {id: CLK_1M.outFreq, value: 1 MHz}
- {id: CLK_24M.outFreq, value: 24 MHz}
- {id: ENET_500M_REF_CLK.outFreq, value: 500 MHz}
- {id: FLEXIO1_CLK_ROOT.outFreq, value: 30 MHz}
- {id: FLEXSPI_CLK_ROOT.outFreq, value: 132 MHz}
- {id: GPT1_ipg_clk_highfreq.outFreq, value: 49.5 MHz}
- {id: GPT2_ipg_clk_highfreq.outFreq, value: 49.5 MHz}
- {id: IPG_CLK_ROOT.outFreq, value: 99 MHz}
- {id: LPI2C_CLK_ROOT.outFreq, value: 60 MHz}
- {id: LPSPI_CLK_ROOT.outFreq, value: 105.6 MHz}
- {id: MQS_MCLK.outFreq, value: 1080/17 MHz}
- {id: PERCLK_CLK_ROOT.outFreq, value: 49.5 MHz}
- {id: SAI1_CLK_ROOT.outFreq, value: 1080/17 MHz}
- {id: SAI1_MCLK1.outFreq, value: 1080/17 MHz}
- {id: SAI1_MCLK2.outFreq, value: 1080/17 MHz}
- {id: SAI1_MCLK3.outFreq, value: 30 MHz}
- {id: SAI2_CLK_ROOT.outFreq, value: 1080/17 MHz}
- {id: SAI2_MCLK1.outFreq, value: 1080/17 MHz}
- {id: SAI2_MCLK3.outFreq, value: 30 MHz}
- {id: SAI3_CLK_ROOT.outFreq, value: 1080/17 MHz}
- {id: SAI3_MCLK1.outFreq, value: 1080/17 MHz}
- {id: SAI3_MCLK3.outFreq, value: 30 MHz}
- {id: SEMC_CLK_ROOT.outFreq, value: 49.5 MHz}
- {id: SPDIF0_CLK_ROOT.outFreq, value: 30 MHz}
- {id: TRACE_CLK_ROOT.outFreq, value: 132 MHz}
- {id: UART_CLK_ROOT.outFreq, value: 80 MHz}
- {id: USDHC1_CLK_ROOT.outFreq, value: 176 MHz}
- {id: USDHC2_CLK_ROOT.outFreq, value: 176 MHz}
settings:
- {id: CCM.AHB_PODF.scale, value: '1', locked: true}
- {id: CCM.ARM_PODF.scale, value: '1', locked: true}
- {id: CCM.FLEXSPI_PODF.scale, value: '4', locked: true}
- {id: CCM.FLEXSPI_SEL.sel, value: CCM_ANALOG.PLL2_PFD2_CLK}
- {id: CCM.IPG_PODF.scale, value: '4'}
- {id: CCM.LPSPI_PODF.scale, value: '5', locked: true}
- {id: CCM.PERCLK_PODF.scale, value: '2', locked: true}
- {id: CCM.SEMC_PODF.scale, value: '8'}
- {id: CCM.TRACE_CLK_SEL.sel, value: CCM_ANALOG.PLL2_MAIN_CLK}
- {id: CCM.TRACE_PODF.scale, value: '4', locked: true}
- {id: CCM.USDHC1_PODF.scale, value: '3', locked: true}
- {id: CCM.USDHC2_PODF.scale, value: '3', locked: true}
- {id: CCM_ANALOG.PLL2.denom, value: '1', locked: true}
- {id: CCM_ANALOG.PLL2.num, value: '0', locked: true}
- {id: CCM_ANALOG.PLL2_BYPASS.sel, value: CCM_ANALOG.PLL2_OUT_CLK}
- {id: CCM_ANALOG.PLL2_PFD0_BYPASS.sel, value: CCM_ANALOG.PLL2_PFD0}
- {id: CCM_ANALOG.PLL2_PFD1_BYPASS.sel, value: CCM_ANALOG.PLL2_PFD1}
- {id: CCM_ANALOG.PLL2_PFD2_BYPASS.sel, value: CCM_ANALOG.PLL2_PFD2}
- {id: CCM_ANALOG.PLL2_PFD2_DIV.scale, value: '18', locked: true}
- {id: CCM_ANALOG.PLL2_PFD2_MUL.scale, value: '18', locked: true}
- {id: CCM_ANALOG.PLL2_PFD3_BYPASS.sel, value: CCM_ANALOG.PLL2_PFD3}
- {id: CCM_ANALOG.PLL2_PFD3_DIV.scale, value: '24', locked: true}
- {id: CCM_ANALOG.PLL2_PFD3_MUL.scale, value: '18', locked: true}
- {id: CCM_ANALOG.PLL3_BYPASS.sel, value: CCM_ANALOG.PLL3}
- {id: CCM_ANALOG.PLL3_PFD0_BYPASS.sel, value: CCM_ANALOG.PLL3_PFD0}
- {id: CCM_ANALOG.PLL3_PFD0_DIV.scale, value: '22', locked: true}
- {id: CCM_ANALOG.PLL3_PFD0_MUL.scale, value: '18', locked: true}
- {id: CCM_ANALOG.PLL3_PFD1_BYPASS.sel, value: CCM_ANALOG.PLL3_PFD1}
- {id: CCM_ANALOG.PLL3_PFD2_BYPASS.sel, value: CCM_ANALOG.PLL3_PFD2}
- {id: CCM_ANALOG.PLL3_PFD3_BYPASS.sel, value: CCM_ANALOG.PLL3_PFD3}
- {id: CCM_ANALOG.PLL3_PFD3_DIV.scale, value: '18', locked: true}
- {id: CCM_ANALOG.PLL3_PFD3_MUL.scale, value: '18', locked: true}
- {id: CCM_ANALOG.PLL4.denom, value: '50'}
- {id: CCM_ANALOG.PLL4.div, value: '47'}
- {id: CCM_ANALOG.PLL6_BYPASS.sel, value: CCM_ANALOG.PLL6}
- {id: CCM_ANALOG_PLL_ENET_ENABLE_CFG, value: Disabled}
- {id: CCM_ANALOG_PLL_ENET_ENET_25M_REF_EN_CFG, value: Disabled}
- {id: CCM_ANALOG_PLL_USB1_POWER_CFG, value: 'Yes'}
sources:
- {id: XTALOSC24M.RTC_OSC.outFreq, value: 32.768 kHz, enabled: true}
 * BE CAREFUL MODIFYING THIS COMMENT - IT IS YAML SETTINGS FOR TOOLS **********/

/**********************************************************************************
 * Variables for BOARD_BootClockRUN_400M configuration
 ******************************************************************************/
const clock_sys_pll_config_t sysPllConfig_BOARD_BootClockRUN_400M ={
        .loopDivider = 1,                         /* PLL loop divider, Fout = Fin * ( 20 + loopDivider*2 + numerator / denominator ) */
        .numerator = 0,                           /* 30 bit numerator of fractional loop divider */
        .denominator = 1,                         /* 30 bit denominator of fractional loop divider */
        .src = 0,                                 /* Bypass clock source, 0 - OSC 24M, 1 - CLK1_P and CLK1_N */
    };
const clock_usb_pll_config_t usb1PllConfig_BOARD_BootClockRUN_400M ={
        .loopDivider = 0,                         /* PLL loop divider, Fout = Fin * 20 */
        .src = 0,                                 /* Bypass clock source, 0 - OSC 24M, 1 - CLK1_P and CLK1_N */
    };
const clock_enet_pll_config_t enetPllConfig_BOARD_BootClockRUN_400M ={
        .enableClkOutput = false,                 /* Disable the PLL providing the ENET 125MHz reference clock */
        .enableClkOutput500M = true,              /* Enable the PLL providing the ENET 500MHz reference clock */
        .enableClkOutput25M = false,              /* Disable the PLL providing the ENET 25MHz reference clock */
        .loopDivider = 1,                         /* Set frequency of ethernet reference clock to 50 MHz */
        .src = 0,                                 /* Bypass clock source, 0 - OSC 24M, 1 - CLK1_P and CLK1_N */
    };
/**********************************************************************************
 * Code for BOARD_BootClockRUN_400M configuration
 ******************************************************************************/
 	
void BOARD_BootClockRUN(void){

	
	    /* Init RTC OSC clock frequency. */
    CLOCK_SetRtcXtalFreq(32768U);
    /* Enable 1MHz clock output. */
    XTALOSC24M->OSC_CONFIG2 |= XTALOSC24M_OSC_CONFIG2_ENABLE_1M_MASK;
    /* Use free 1MHz clock output. */
    XTALOSC24M->OSC_CONFIG2 &= ~XTALOSC24M_OSC_CONFIG2_MUX_1M_MASK;
    /* Set XTAL 24MHz clock frequency. */
    CLOCK_SetXtalFreq(24000000U);
    /* Enable XTAL 24MHz clock source. */
    CLOCK_InitExternalClk(0);
    /* Enable internal RC. */
    CLOCK_InitRcOsc24M();
    /* Switch clock source to external OSC. */
    CLOCK_SwitchOsc(kCLOCK_XtalOsc);
    /* Set Oscillator ready counter value. */
    CCM->CCR = (CCM->CCR & (~CCM_CCR_OSCNT_MASK)) | CCM_CCR_OSCNT(127);
    /* Setting PeriphClk2Mux and PeriphMux to provide stable clock before PLLs are initialed */
    CLOCK_SetMux(kCLOCK_PeriphClk2Mux, 1); /* Set PERIPH_CLK2 MUX to OSC */
    CLOCK_SetMux(kCLOCK_PeriphMux, 1);     /* Set PERIPH_CLK MUX to PERIPH_CLK2 */
    /* Set AHB_PODF. */
    CLOCK_SetDiv(kCLOCK_AhbDiv, 0);
    /* Disable IPG clock gate. */
    CLOCK_DisableClock(kCLOCK_Adc1);
    CLOCK_DisableClock(kCLOCK_Adc2);
    CLOCK_DisableClock(kCLOCK_Xbar1);
    CLOCK_DisableClock(kCLOCK_Xbar2);
    /* Set IPG_PODF. */
    CLOCK_SetDiv(kCLOCK_IpgDiv, 3);
    /* Set ARM_PODF. */
    CLOCK_SetDiv(kCLOCK_ArmDiv, 0);
    /* Set PERIPH_CLK2_PODF. */
    CLOCK_SetDiv(kCLOCK_PeriphClk2Div, 0);
    /* Disable PERCLK clock gate. */
    CLOCK_DisableClock(kCLOCK_Gpt1);
    CLOCK_DisableClock(kCLOCK_Gpt1S);
    CLOCK_DisableClock(kCLOCK_Gpt2);
    CLOCK_DisableClock(kCLOCK_Gpt2S);
    CLOCK_DisableClock(kCLOCK_Pit);
    /* Set PERCLK_PODF. */
    CLOCK_SetDiv(kCLOCK_PerclkDiv, 1);
    /* Disable USDHC1 clock gate. */
    CLOCK_DisableClock(kCLOCK_Usdhc1);
    /* Set USDHC1_PODF. */
    CLOCK_SetDiv(kCLOCK_Usdhc1Div, 2);
    /* Set Usdhc1 clock source. */
    CLOCK_SetMux(kCLOCK_Usdhc1Mux, 0);
    /* Disable USDHC2 clock gate. */
    CLOCK_DisableClock(kCLOCK_Usdhc2);
    /* Set USDHC2_PODF. */
    CLOCK_SetDiv(kCLOCK_Usdhc2Div, 2);
    /* Set Usdhc2 clock source. */
    CLOCK_SetMux(kCLOCK_Usdhc2Mux, 0);
    /* In SDK projects, SDRAM (configured by SEMC) will be initialized in either debug script or dcd.
     * With this macro SKIP_SYSCLK_INIT, system pll (selected to be SEMC source clock in SDK projects) will be left unchanged.
     * Note: If another clock source is selected for SEMC, user may want to avoid changing that clock as well.*/
#ifndef SKIP_SYSCLK_INIT
    /* Disable Semc clock gate. */
    CLOCK_DisableClock(kCLOCK_Semc);
    /* Set SEMC_PODF. */
    CLOCK_SetDiv(kCLOCK_SemcDiv, 7);
    /* Set Semc alt clock source. */
    CLOCK_SetMux(kCLOCK_SemcAltMux, 0);
    /* Set Semc clock source. */
    CLOCK_SetMux(kCLOCK_SemcMux, 0);
#endif
    /* In SDK projects, external flash (configured by FLEXSPI) will be initialized by dcd.
     * With this macro XIP_EXTERNAL_FLASH, usb1 pll (selected to be FLEXSPI clock source in SDK projects) will be left unchanged.
     * Note: If another clock source is selected for FLEXSPI, user may want to avoid changing that clock as well.*/
#if !(defined(XIP_EXTERNAL_FLASH) && (XIP_EXTERNAL_FLASH == 1))
    /* Disable Flexspi clock gate. */
    CLOCK_DisableClock(kCLOCK_FlexSpi);
    /* Set FLEXSPI_PODF. */
    CLOCK_SetDiv(kCLOCK_FlexspiDiv, 3);
    /* Set Flexspi clock source. */
    CLOCK_SetMux(kCLOCK_FlexspiMux, 2);
#endif
    /* Disable LPSPI clock gate. */
    CLOCK_DisableClock(kCLOCK_Lpspi1);
    CLOCK_DisableClock(kCLOCK_Lpspi2);
    CLOCK_DisableClock(kCLOCK_Lpspi3);
    CLOCK_DisableClock(kCLOCK_Lpspi4);
    /* Set LPSPI_PODF. */
    CLOCK_SetDiv(kCLOCK_LpspiDiv, 4);
    /* Set Lpspi clock source. */
    CLOCK_SetMux(kCLOCK_LpspiMux, 2);
    /* Disable TRACE clock gate. */
    CLOCK_DisableClock(kCLOCK_Trace);
    /* Set TRACE_PODF. */
    CLOCK_SetDiv(kCLOCK_TraceDiv, 3);
    /* Set Trace clock source. */
    CLOCK_SetMux(kCLOCK_TraceMux, 0);
    /* Disable SAI1 clock gate. */
    CLOCK_DisableClock(kCLOCK_Sai1);
    /* Set SAI1_CLK_PRED. */
    CLOCK_SetDiv(kCLOCK_Sai1PreDiv, 3);
    /* Set SAI1_CLK_PODF. */
    CLOCK_SetDiv(kCLOCK_Sai1Div, 1);
    /* Set Sai1 clock source. */
    CLOCK_SetMux(kCLOCK_Sai1Mux, 0);
    /* Disable SAI2 clock gate. */
    CLOCK_DisableClock(kCLOCK_Sai2);
    /* Set SAI2_CLK_PRED. */
    CLOCK_SetDiv(kCLOCK_Sai2PreDiv, 3);
    /* Set SAI2_CLK_PODF. */
    CLOCK_SetDiv(kCLOCK_Sai2Div, 1);
    /* Set Sai2 clock source. */
    CLOCK_SetMux(kCLOCK_Sai2Mux, 0);
    /* Disable SAI3 clock gate. */
    CLOCK_DisableClock(kCLOCK_Sai3);
    /* Set SAI3_CLK_PRED. */
    CLOCK_SetDiv(kCLOCK_Sai3PreDiv, 3);
    /* Set SAI3_CLK_PODF. */
    CLOCK_SetDiv(kCLOCK_Sai3Div, 1);
    /* Set Sai3 clock source. */
    CLOCK_SetMux(kCLOCK_Sai3Mux, 0);
    /* Disable Lpi2c clock gate. */
    CLOCK_DisableClock(kCLOCK_Lpi2c1);
    CLOCK_DisableClock(kCLOCK_Lpi2c2);
    CLOCK_DisableClock(kCLOCK_Lpi2c3);
    /* Set LPI2C_CLK_PODF. */
    CLOCK_SetDiv(kCLOCK_Lpi2cDiv, 0);
    /* Set Lpi2c clock source. */
    CLOCK_SetMux(kCLOCK_Lpi2cMux, 0);
    /* Disable CAN clock gate. */
    CLOCK_DisableClock(kCLOCK_Can1);
    CLOCK_DisableClock(kCLOCK_Can2);
    CLOCK_DisableClock(kCLOCK_Can1S);
    CLOCK_DisableClock(kCLOCK_Can2S);
    /* Set CAN_CLK_PODF. */
    CLOCK_SetDiv(kCLOCK_CanDiv, 1);
    /* Set Can clock source. */
    CLOCK_SetMux(kCLOCK_CanMux, 2);
    /* Disable UART clock gate. */
    CLOCK_DisableClock(kCLOCK_Lpuart1);
    CLOCK_DisableClock(kCLOCK_Lpuart2);
    CLOCK_DisableClock(kCLOCK_Lpuart3);
    CLOCK_DisableClock(kCLOCK_Lpuart4);
    CLOCK_DisableClock(kCLOCK_Lpuart5);
    CLOCK_DisableClock(kCLOCK_Lpuart6);
    CLOCK_DisableClock(kCLOCK_Lpuart7);
    CLOCK_DisableClock(kCLOCK_Lpuart8);
    /* Set UART_CLK_PODF. */
    CLOCK_SetDiv(kCLOCK_UartDiv, 0);
    /* Set Uart clock source. */
    CLOCK_SetMux(kCLOCK_UartMux, 0);
    /* Disable SPDIF clock gate. */
    CLOCK_DisableClock(kCLOCK_Spdif);
    /* Set SPDIF0_CLK_PRED. */
    CLOCK_SetDiv(kCLOCK_Spdif0PreDiv, 1);
    /* Set SPDIF0_CLK_PODF. */
    CLOCK_SetDiv(kCLOCK_Spdif0Div, 7);
    /* Set Spdif clock source. */
    CLOCK_SetMux(kCLOCK_SpdifMux, 3);
    /* Disable Flexio1 clock gate. */
    CLOCK_DisableClock(kCLOCK_Flexio1);
    /* Set FLEXIO1_CLK_PRED. */
    CLOCK_SetDiv(kCLOCK_Flexio1PreDiv, 1);
    /* Set FLEXIO1_CLK_PODF. */
    CLOCK_SetDiv(kCLOCK_Flexio1Div, 7);
    /* Set Flexio1 clock source. */
    CLOCK_SetMux(kCLOCK_Flexio1Mux, 3);
    /* Set Pll3 sw clock source. */
    CLOCK_SetMux(kCLOCK_Pll3SwMux, 0);
    /* In SDK projects, SDRAM (configured by SEMC) will be initialized in either debug script or dcd.
     * With this macro SKIP_SYSCLK_INIT, system pll (selected to be SEMC source clock in SDK projects) will be left unchanged.
     * Note: If another clock source is selected for SEMC, user may want to avoid changing that clock as well.*/
#ifndef SKIP_SYSCLK_INIT
#if defined(XIP_BOOT_HEADER_DCD_ENABLE) && (XIP_BOOT_HEADER_DCD_ENABLE == 1)
    #warning "SKIP_SYSCLK_INIT should be defined to keep system pll (selected to be SEMC source clock in SDK projects) unchanged."
#endif
    /* Init System PLL. */
    CLOCK_InitSysPll(&sysPllConfig_BOARD_BootClockRUN_400M);
    /* Init System pfd0. */
    CLOCK_InitSysPfd(kCLOCK_Pfd0, 27);
    /* Init System pfd1. */
    CLOCK_InitSysPfd(kCLOCK_Pfd1, 16);
    /* Init System pfd2. */
    CLOCK_InitSysPfd(kCLOCK_Pfd2, 18);
    /* Init System pfd3. */
    CLOCK_InitSysPfd(kCLOCK_Pfd3, 24);
#endif
    /* In SDK projects, external flash (configured by FLEXSPI) will be initialized by dcd.
     * With this macro XIP_EXTERNAL_FLASH, usb1 pll (selected to be FLEXSPI clock source in SDK projects) will be left unchanged.
     * Note: If another clock source is selected for FLEXSPI, user may want to avoid changing that clock as well.*/
#if !(defined(XIP_EXTERNAL_FLASH) && (XIP_EXTERNAL_FLASH == 1))
    /* Init Usb1 PLL. */
    CLOCK_InitUsb1Pll(&usb1PllConfig_BOARD_BootClockRUN_400M);
    /* Init Usb1 pfd0. */
    CLOCK_InitUsb1Pfd(kCLOCK_Pfd0, 22);
    /* Init Usb1 pfd1. */
    CLOCK_InitUsb1Pfd(kCLOCK_Pfd1, 16);
    /* Init Usb1 pfd2. */
    CLOCK_InitUsb1Pfd(kCLOCK_Pfd2, 17);
    /* Init Usb1 pfd3. */
    CLOCK_InitUsb1Pfd(kCLOCK_Pfd3, 18);
    /* Disable Usb1 PLL output for USBPHY1. */
    CCM_ANALOG->PLL_USB1 &= ~CCM_ANALOG_PLL_USB1_EN_USB_CLKS_MASK;
#endif
    /* DeInit Audio PLL. */
    CLOCK_DeinitAudioPll();
    /* Bypass Audio PLL. */
    CLOCK_SetPllBypass(CCM_ANALOG, kCLOCK_PllAudio, 1);
    /* Set divider for Audio PLL. */
    CCM_ANALOG->MISC2 &= ~CCM_ANALOG_MISC2_AUDIO_DIV_LSB_MASK;
    CCM_ANALOG->MISC2 &= ~CCM_ANALOG_MISC2_AUDIO_DIV_MSB_MASK;
    /* Enable Audio PLL output. */
    CCM_ANALOG->PLL_AUDIO |= CCM_ANALOG_PLL_AUDIO_ENABLE_MASK;
    /* Init Enet PLL. */
    CLOCK_InitEnetPll(&enetPllConfig_BOARD_BootClockRUN_400M);
    /* Set preperiph clock source. */
    CLOCK_SetMux(kCLOCK_PrePeriphMux, 2);
    /* Set periph clock source. */
    CLOCK_SetMux(kCLOCK_PeriphMux, 0);
    /* Set periph clock2 clock source. */
    CLOCK_SetMux(kCLOCK_PeriphClk2Mux, 0);
    /* Set per clock source. */
    CLOCK_SetMux(kCLOCK_PerclkMux, 0);
    /* Set clock out1 divider. */
    CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO1_DIV_MASK)) | CCM_CCOSR_CLKO1_DIV(0);
    /* Set clock out1 source. */
    CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO1_SEL_MASK)) | CCM_CCOSR_CLKO1_SEL(1);
    /* Set clock out2 divider. */
    CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO2_DIV_MASK)) | CCM_CCOSR_CLKO2_DIV(0);
    /* Set clock out2 source. */
    CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO2_SEL_MASK)) | CCM_CCOSR_CLKO2_SEL(3);
    /* Set clock out1 drives clock out1. */
    CCM->CCOSR &= ~CCM_CCOSR_CLK_OUT_SEL_MASK;
    /* Disable clock out1. */
    CCM->CCOSR &= ~CCM_CCOSR_CLKO1_EN_MASK;
    /* Disable clock out2. */
    CCM->CCOSR &= ~CCM_CCOSR_CLKO2_EN_MASK;
    /* Set SAI1 MCLK1 clock source. */
    IOMUXC_SetSaiMClkClockSource(IOMUXC_GPR, kIOMUXC_GPR_SAI1MClk1Sel, 0);
    /* Set SAI1 MCLK2 clock source. */
    IOMUXC_SetSaiMClkClockSource(IOMUXC_GPR, kIOMUXC_GPR_SAI1MClk2Sel, 0);
    /* Set SAI1 MCLK3 clock source. */
    IOMUXC_SetSaiMClkClockSource(IOMUXC_GPR, kIOMUXC_GPR_SAI1MClk3Sel, 0);
    /* Set SAI2 MCLK3 clock source. */
    IOMUXC_SetSaiMClkClockSource(IOMUXC_GPR, kIOMUXC_GPR_SAI2MClk3Sel, 0);
    /* Set SAI3 MCLK3 clock source. */
    IOMUXC_SetSaiMClkClockSource(IOMUXC_GPR, kIOMUXC_GPR_SAI3MClk3Sel, 0);
    /* Set MQS configuration. */
    IOMUXC_MQSConfig(IOMUXC_GPR,kIOMUXC_MqsPwmOverSampleRate32, 0);
    /* Set ENET Ref clock source. */
#if defined(IOMUXC_GPR_GPR1_ENET_REF_CLK_DIR_MASK)
    IOMUXC_GPR->GPR1 &= ~IOMUXC_GPR_GPR1_ENET_REF_CLK_DIR_MASK;
#elif defined(IOMUXC_GPR_GPR1_ENET1_TX_CLK_DIR_MASK)
    /* Backward compatibility for original bitfield name */
    IOMUXC_GPR->GPR1 &= ~IOMUXC_GPR_GPR1_ENET1_TX_CLK_DIR_MASK;
#else
#error "Neither IOMUXC_GPR_GPR1_ENET_REF_CLK_DIR_MASK nor IOMUXC_GPR_GPR1_ENET1_TX_CLK_DIR_MASK is defined."
#endif /* defined(IOMUXC_GPR_GPR1_ENET_REF_CLK_DIR_MASK) */
    /* Set GPT1 High frequency reference clock source. */
    IOMUXC_GPR->GPR5 &= ~IOMUXC_GPR_GPR5_VREF_1M_CLK_GPT1_MASK;
    /* Set GPT2 High frequency reference clock source. */
    IOMUXC_GPR->GPR5 &= ~IOMUXC_GPR_GPR5_VREF_1M_CLK_GPT2_MASK;
    /* Set SystemCoreClock variable. */
    SystemCoreClock = BOARD_BOOTCLOCKRUN_400M_CORE_CLOCK;
		
 
}

//*****************************MPU CONFIGS FUNCTIONS*******************************
void BOARD_ConfigMPU(void){
#if defined(__CC_ARM) || defined(__ARMCC_VERSION)
    extern uint32_t Image$$RW_m_ncache$$Base[];
    /* RW_m_ncache_unused is a auxiliary region which is used to get the whole size of noncache section */
    extern uint32_t Image$$RW_m_ncache_unused$$Base[];
    extern uint32_t Image$$RW_m_ncache_unused$$ZI$$Limit[];
    uint32_t nonCacheStart = (uint32_t)Image$$RW_m_ncache$$Base;
    uint32_t size          = ((uint32_t)Image$$RW_m_ncache_unused$$Base == nonCacheStart) ?
                                 0 :
                                 ((uint32_t)Image$$RW_m_ncache_unused$$ZI$$Limit - nonCacheStart);
#elif defined(__MCUXPRESSO)
    extern uint32_t __base_NCACHE_REGION;
    extern uint32_t __top_NCACHE_REGION;
    uint32_t nonCacheStart = (uint32_t)(&__base_NCACHE_REGION);
    uint32_t size          = (uint32_t)(&__top_NCACHE_REGION) - nonCacheStart;
#elif defined(__ICCARM__) || defined(__GNUC__)
    extern uint32_t __NCACHE_REGION_START[];
    extern uint32_t __NCACHE_REGION_SIZE[];
    uint32_t nonCacheStart = (uint32_t)__NCACHE_REGION_START;
    uint32_t size          = (uint32_t)__NCACHE_REGION_SIZE;
#endif
    volatile uint32_t i = 0;

    /* Disable I cache and D cache */
    if (SCB_CCR_IC_Msk == (SCB_CCR_IC_Msk & SCB->CCR))
    {
        SCB_DisableICache();
    }
    if (SCB_CCR_DC_Msk == (SCB_CCR_DC_Msk & SCB->CCR))
    {
        SCB_DisableDCache();
    }

    /* Disable MPU */
    ARM_MPU_Disable();

    /* MPU configure:
     * Use ARM_MPU_RASR(DisableExec, AccessPermission, TypeExtField, IsShareable, IsCacheable, IsBufferable,
     * SubRegionDisable, Size)
     * API in mpu_armv7.h.
     * param DisableExec       Instruction access (XN) disable bit,0=instruction fetches enabled, 1=instruction fetches
     * disabled.
     * param AccessPermission  Data access permissions, allows you to configure read/write access for User and
     * Privileged mode.
     *      Use MACROS defined in mpu_armv7.h:
     * ARM_MPU_AP_NONE/ARM_MPU_AP_PRIV/ARM_MPU_AP_URO/ARM_MPU_AP_FULL/ARM_MPU_AP_PRO/ARM_MPU_AP_RO
     * Combine TypeExtField/IsShareable/IsCacheable/IsBufferable to configure MPU memory access attributes.
     *  TypeExtField  IsShareable  IsCacheable  IsBufferable   Memory Attribute    Shareability        Cache
     *     0             x           0           0             Strongly Ordered    shareable
     *     0             x           0           1              Device             shareable
     *     0             0           1           0              Normal             not shareable   Outer and inner write
     * through no write allocate
     *     0             0           1           1              Normal             not shareable   Outer and inner write
     * back no write allocate
     *     0             1           1           0              Normal             shareable       Outer and inner write
     * through no write allocate
     *     0             1           1           1              Normal             shareable       Outer and inner write
     * back no write allocate
     *     1             0           0           0              Normal             not shareable   outer and inner
     * noncache
     *     1             1           0           0              Normal             shareable       outer and inner
     * noncache
     *     1             0           1           1              Normal             not shareable   outer and inner write
     * back write/read acllocate
     *     1             1           1           1              Normal             shareable       outer and inner write
     * back write/read acllocate
     *     2             x           0           0              Device              not shareable
     *  Above are normal use settings, if your want to see more details or want to config different inner/outter cache
     * policy.
     *  please refer to Table 4-55 /4-56 in arm cortex-M7 generic user guide <dui0646b_cortex_m7_dgug.pdf>
     * param SubRegionDisable  Sub-region disable field. 0=sub-region is enabled, 1=sub-region is disabled.
     * param Size              Region size of the region to be configured. use ARM_MPU_REGION_SIZE_xxx MACRO in
     * mpu_armv7.h.
     */

    /*
     * Add default region to deny access to whole address space to workaround speculative prefetch.
     * Refer to Arm errata 1013783-B for more details.
     *
     */
    /* Region 0 setting: Instruction access disabled, No data access permission. */
    MPU->RBAR = ARM_MPU_RBAR(0, 0x00000000U);
    MPU->RASR = ARM_MPU_RASR(1, ARM_MPU_AP_NONE, 0, 0, 0, 0, 0, ARM_MPU_REGION_SIZE_4GB);

    /* Region 1 setting: Memory with Device type, not shareable, non-cacheable. */
    MPU->RBAR = ARM_MPU_RBAR(1, 0x80000000U);
    MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 2, 0, 0, 0, 0, ARM_MPU_REGION_SIZE_512MB);

    /* Region 2 setting: Memory with Device type, not shareable,  non-cacheable. */
    MPU->RBAR = ARM_MPU_RBAR(2, 0x60000000U);
    MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 2, 0, 0, 0, 0, ARM_MPU_REGION_SIZE_512MB);

#if defined(XIP_EXTERNAL_FLASH) && (XIP_EXTERNAL_FLASH == 1)
    /* Region 3 setting: Memory with Normal type, not shareable, outer/inner write back. */
    MPU->RBAR = ARM_MPU_RBAR(3, 0x60000000U);
    MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_RO, 0, 0, 1, 1, 0, ARM_MPU_REGION_SIZE_4MB);
#endif

    /* Region 4 setting: Memory with Device type, not shareable, non-cacheable. */
    MPU->RBAR = ARM_MPU_RBAR(4, 0x00000000U);
    MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 2, 0, 0, 0, 0, ARM_MPU_REGION_SIZE_1GB);

    /* Region 5 setting: Memory with Normal type, not shareable, outer/inner write back */
    MPU->RBAR = ARM_MPU_RBAR(5, 0x00000000U);
    MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 0, 0, 1, 1, 0, ARM_MPU_REGION_SIZE_64KB);

    /* Region 6 setting: Memory with Normal type, not shareable, outer/inner write back */
    MPU->RBAR = ARM_MPU_RBAR(6, 0x20000000U);
    MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 0, 0, 1, 1, 0, ARM_MPU_REGION_SIZE_64KB);

    /* Region 7 setting: Memory with Normal type, not shareable, outer/inner write back */
    MPU->RBAR = ARM_MPU_RBAR(7, 0x20200000U);
    MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 0, 0, 1, 1, 0, ARM_MPU_REGION_SIZE_128KB);

    /* Region 8 setting: Memory with Normal type, not shareable, outer/inner write back */
    MPU->RBAR = ARM_MPU_RBAR(8, 0x80000000U);
    MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 0, 0, 1, 1, 0, ARM_MPU_REGION_SIZE_32MB);

    while ((size >> i) > 0x1U)
    {
        i++;
    }

    if (i != 0)
    {
        /* The MPU region size should be 2^N, 5<=N<=32, region base should be multiples of size. */
        assert(!(nonCacheStart % size));
        assert(size == (uint32_t)(1 << i));
        assert(i >= 5);

        /* Region 9 setting: Memory with Normal type, not shareable, non-cacheable */
        MPU->RBAR = ARM_MPU_RBAR(9, nonCacheStart);
        MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 1, 0, 0, 0, 0, i - 1);
    }

    /* Region 10 setting: Memory with Device type, not shareable, non-cacheable */
    MPU->RBAR = ARM_MPU_RBAR(10, 0x40000000);
    MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 2, 0, 0, 0, 0, ARM_MPU_REGION_SIZE_4MB);

    /* Enable MPU */
    ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk | MPU_CTRL_HFNMIENA_Msk);

    /* Enable I cache and D cache */
    SCB_EnableDCache();
    SCB_EnableICache();
 
}



//*****************************LPUART CONFIGS FUNCTIONS*****************************
void LPUART1_InitPins(void){
//CLOCK_EnableClock(kCLOCK_Iomuxc);             
IOMUXC_SetPinMux(RTE_USART1_TX_FUNC, 0U); 
//IOMUXC_SetPinMux(RTE_USART1_RX_FUNC, 0U); 

IOMUXC_SetPinConfig(RTE_USART1_TX_FUNC, IOMUXC_SW_PAD_CTL_PAD_PUS(0U)|IOMUXC_SW_PAD_CTL_PAD_DSE(6U)|IOMUXC_SW_PAD_CTL_PAD_PUE(0U)); 
//IOMUXC_SetPinConfig(RTE_USART1_RX_FUNC, IOMUXC_SW_PAD_CTL_PAD_PUS(0U)|IOMUXC_SW_PAD_CTL_PAD_DSE(6U)|IOMUXC_SW_PAD_CTL_PAD_PUE(0U)); 
}
void LPUART1_DeinitPins(void){

}
uint32_t LPUART1_GetFreq(void){

uint32_t freq=0;

/* To make it simple, we assume default PLL and divider settings, and the only variable
from application is use PLL3 source or OSC source */
if (CLOCK_GetMux(kCLOCK_UartMux) == 0) // PLL3 div6 80M 
{
freq = (CLOCK_GetPllFreq(kCLOCK_PllUsb1) / 6U) / (CLOCK_GetDiv(kCLOCK_UartDiv) + 1U);
}
else
{
freq = CLOCK_GetOscFreq() / (CLOCK_GetDiv(kCLOCK_UartDiv) + 1U);
}

return freq;
}
//*****************************LPI2C CONFIGS FUNCTIONS*****************************
void LPI2C1_InitPins(void){
/*
IOMUXC_SetPinMux(RTE_I2C1_SCL_FUNC, 1U); 
IOMUXC_SetPinMux(RTE_I2C1_SDA_FUNC, 1U); 

IOMUXC_SetPinConfig(RTE_I2C1_SCL_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b110)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b10)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b1)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b11)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
); 

IOMUXC_SetPinConfig(RTE_I2C1_SDA_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b110)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b10)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b1)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b11)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
); 
*/
}
void LPI2C1_DeinitPins(void){

}
uint32_t LPI2C1_GetFreq(void){

uint32_t freq=0;

/* To make it simple, we assume default PLL and divider settings, and the only variable
from application is use PLL3 source or OSC source */
if (CLOCK_GetMux(kCLOCK_Lpi2cMux) == 0) // PLL3 div6 80M 
{
freq = (CLOCK_GetPllFreq(kCLOCK_PllUsb1) / 6U) / (CLOCK_GetDiv(kCLOCK_Lpi2cDiv) + 1U);
}																																		
else
{
freq = CLOCK_GetOscFreq() / (CLOCK_GetDiv(kCLOCK_Lpi2cDiv) + 1U);
}

return freq;
}


//*****************************LPSPI CONFIGS FUNCTIONS*****************************
void SPI1_InitPins(void){

/*
IOMUXC_SetPinMux(IOMUXC_GPIO_SD_B0_00_LPSPI1_SCK, 0U); 
IOMUXC_SetPinMux(IOMUXC_GPIO_SD_B0_01_LPSPI1_PCS0, 0U); 
IOMUXC_SetPinMux(IOMUXC_GPIO_SD_B0_02_LPSPI1_SDO, 0U); 
IOMUXC_SetPinMux(IOMUXC_GPIO_SD_B0_03_LPSPI1_SDI, 0U); 

IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_00_LPSPI1_SCK, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_01_LPSPI1_PCS0, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_02_LPSPI1_SDO, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_03_LPSPI1_SDI, 0x10B0U); 	
*/
/*

IOMUXC_SetPinMux(RTE_SPI1_SCK_FUNC, 0U);   
IOMUXC_SetPinMux(RTE_SPI1_SDO_FUNC, 0U); 
IOMUXC_SetPinMux(RTE_SPI1_SDI_FUNC, 0U); 
IOMUXC_SetPinMux(RTE_SPI1_CS0_FUNC, 0U); 


IOMUXC_SetPinConfig(RTE_SPI1_SCK_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b110)|	 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b10)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|		 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
); 

IOMUXC_SetPinConfig(RTE_SPI1_SDO_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b110)|	 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b10)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|		 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
);

IOMUXC_SetPinConfig(RTE_SPI1_SDI_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b110)|	 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b10)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	 	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
);

IOMUXC_SetPinConfig(RTE_SPI1_CS0_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b110)|	 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b10)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|		 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
);*/

/*
IOMUXC_SetPinMux(RTE_SPI1_SCL_FUNC, 1U); 
IOMUXC_SetPinMux(RTE_SPI1_SDA_FUNC, 1U); 

IOMUXC_SetPinConfig(RTE_SPI1_SCL_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b110)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b10)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b1)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b11)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
); 

IOMUXC_SetPinConfig(RTE_SPI1_SDA_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b110)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b10)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b1)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b11)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
); */




/*

IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B0_12_LPUART1_TX, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_AD_B0_13_LPUART1_RX, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_00_LPSPI1_SCK, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_01_LPSPI1_PCS0, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_02_LPSPI1_SDO, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_03_LPSPI1_SDI, 0x10B0U); 



*/

}
void SPI1_DeinitPins(void){

}
uint32_t LPSPI1_GetFreq(void){

uint32_t freq=0;

/* To make it simple, we assume default PLL and divider settings, and the only variable
from application is use PLL3 source or OSC source */
if (CLOCK_GetMux(kCLOCK_SpdifMux) == 0) // PLL3 div6 80M 
{
freq = (CLOCK_GetPllFreq(kCLOCK_PllUsb1) / 6U) / (CLOCK_GetDiv(kCLOCK_LpspiDiv) + 1U);
}																																		
else
{
freq = CLOCK_GetOscFreq() / (CLOCK_GetDiv(kCLOCK_LpspiDiv) + 1U);
}

return freq;




}








//*****************************ADC CONFIGS FUNCTIONS*******************************
bool adcInitHardware(uint8_t adcIndex,uint8_t channelIndex){
if((adcIndex>2)||(adcIndex<1)||(channelIndex>12))return false;
#define BOARD_ADC_CHANNEL_GROUP 0U  //both group
ADC_Type* adcToPtr[3]=ADC_BASE_PTRS; 



uint32_t  adcIndexToPad[2][13][5]={
{
{IOMUXC_GPIO_AD_B0_12_GPIO1_IO12}, 
{IOMUXC_GPIO_AD_B0_14_GPIO1_IO14},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B0_15_GPIO1_IO15},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_06_GPIO1_IO22},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_07_GPIO1_IO23},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_08_GPIO1_IO24},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_09_GPIO1_IO25},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_10_GPIO1_IO26},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_11_GPIO1_IO27},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_12_GPIO1_IO28},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_13_GPIO1_IO29},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_14_GPIO1_IO30},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_15_GPIO1_IO31},//its Same For ADC1 And 2
 
},
{
{IOMUXC_GPIO_AD_B0_13_GPIO1_IO13}, 
{IOMUXC_GPIO_AD_B0_14_GPIO1_IO14},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B0_15_GPIO1_IO15},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_06_GPIO1_IO22},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_07_GPIO1_IO23},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_08_GPIO1_IO24},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_09_GPIO1_IO25},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_10_GPIO1_IO26},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_11_GPIO1_IO27},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_12_GPIO1_IO28},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_13_GPIO1_IO29},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_14_GPIO1_IO30},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_15_GPIO1_IO31},//its Same For ADC1 And 2

 
}
};


adc_config_t adcConfigStruct;

/*
*  config->enableAsynchronousClockOutput = true;
*  config->enableOverWrite =               false;
*  config->enableContinuousConversion =    false;
*  config->enableHighSpeed =               false;
*  config->enableLowPower =                false;
*  config->enableLongSample =              false;
*  config->referenceVoltageSource =        kADC_ReferenceVoltageSourceVref;
*  config->samplePeriodMode =              kADC_SamplePeriod2or12Clocks;
*  config->clockSource =                   kADC_ClockSourceAD;
*  config->clockDriver =                   kADC_ClockDriver1;
*  config->resolution =                    kADC_Resolution12Bit;
*/

ADC_GetDefaultConfig(&adcConfigStruct);
adcConfigStruct.samplePeriodMode=kADC_SamplePeriod2or12Clocks;			
adcConfigStruct.enableLongSample=true;
adcConfigStruct.enableContinuousConversion=true;
adcConfigStruct.enableOverWrite=true;
adcConfigStruct.resolution =kADC_Resolution12Bit;


IOMUXC_SetPinConfig(adcIndexToPad[adcIndex-1][channelIndex][0],adcIndexToPad[adcIndex-1][channelIndex][1],adcIndexToPad[adcIndex-1][channelIndex][2],adcIndexToPad[adcIndex-1][channelIndex][3],adcIndexToPad[adcIndex-1][channelIndex][4],
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(1)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b01)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(0)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b00)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
); 


ADC_Init(adcToPtr[adcIndex], &adcConfigStruct);
#if !(defined(FSL_FEATURE_ADC_SUPPORT_HARDWARE_TRIGGER_REMOVE) && FSL_FEATURE_ADC_SUPPORT_HARDWARE_TRIGGER_REMOVE)
ADC_EnableHardwareTrigger(adcToPtr[adcIndex], false);
#endif

ADC_SetHardwareAverageConfig(adcToPtr[adcIndex], kADC_HardwareAverageCount32);

/* Do auto hardware calibration. */
if (kStatus_Success != ADC_DoAutoCalibration(adcToPtr[adcIndex]))return false;
/*
When in software trigger mode, each conversion would be launched once calling the "ADC_ChannelConfigure()"
function, which works like writing a conversion command and executing it. For another channel's conversion,
just to change the "channelNumber" field in channel's configuration structure, and call the
"ADC_ChannelConfigure() again.
*/	


return true;
}

int32_t adcGetValue(uint8_t adcIndex,uint8_t channelIndex){
if((adcIndex>2)||(adcIndex<1)||(channelIndex>15))return 0;
adc_channel_config_t adcChannelConfigStruct={.enableInterruptOnConversionCompleted = false};
ADC_Type* adcToPtr[3]=ADC_BASE_PTRS; 
adcChannelConfigStruct.channelNumber=channelIndex;		
ADC_SetChannelConfig(adcToPtr[adcIndex], BOARD_ADC_CHANNEL_GROUP, &adcChannelConfigStruct);
while (0U == ADC_GetChannelStatusFlags(adcToPtr[adcIndex], BOARD_ADC_CHANNEL_GROUP))
{
}
return ADC_GetChannelConversionValue(adcToPtr[adcIndex], BOARD_ADC_CHANNEL_GROUP);
}



//**********************************************************************************
//* 													 BOARD CONFIGS FUNCTIONS
//*********************************************************************************/
 


//************************************Debug FUNCTIONS*******************************
bool debugUartWrite(uint8_t* buffer,uint16_t len ){
		return (LPUART_WriteBlocking( debugUart_R, buffer, len)==kStatus_Success); 
}
void debugUartCallback(uint32_t event){
   uint32_t mask;
  mask = ARM_USART_EVENT_RECEIVE_COMPLETE  |
         ARM_USART_EVENT_TRANSFER_COMPLETE |
         ARM_USART_EVENT_SEND_COMPLETE     |
         ARM_USART_EVENT_TX_COMPLETE       ;
	
	
	
  if (event & mask) {
		 ddebug("\r\n Debug Success");
    // Success: Wakeup Thread 
		
// 			setGeneralLight(true);
  }
  if (event & ARM_USART_EVENT_RX_TIMEOUT) {
		 ddebug("\r\nDebug USART_EVENT_RX TimeOut");
    // __breakpoint(0);  // Error: Call debugger or replace with custom error handling 
  }
  if (event & (ARM_USART_EVENT_RX_OVERFLOW | ARM_USART_EVENT_TX_UNDERFLOW)) {
		 ddebug("\r\nDebug Overflow");
//		printAp();
	//	debugUartdrv->Control (ARM_USART_ABORT_RECEIVE, 1);
  //  __breakpoint(0);  // Error: Call debugger or replace with custom error handling 
		
  } 
//	debugUartdrv->Receive(dataT,1);
}
 


//************************************CAN FUNCTIONS*******************************
void canLinkSignalUnitEvent (uint32_t event) {}; 
void canLinkObjectEvent (uint32_t obj_idx, uint32_t event);
//*********************************OUTPUTS FUNCTIONS********************************
bool statusLedCurrentVal=false;
void setStatusLed(bool Statue){
	#if STATUS_LED_EN
	GPIO_PinWrite(STATUS_LED_PORT,STATUS_LED_PIN,Statue);
	statusLedCurrentVal=Statue;
	#endif
}
void revStatusLed(void){
	#if STATUS_LED_EN
	setStatusLed(statusLedCurrentVal);
	statusLedCurrentVal=(bool)!statusLedCurrentVal;
		#endif
}






void ignitionSwInit(void){
	//	PIN_Configure (IGNITION_SW_PORT,IGNITION_SW_PIN,(IOCON_MODE_PULLDOWN));
	//	GPIO_SetDir(IGNITION_SW_PORT,IGNITION_SW_PIN,1);
	//	GPIO_PinWrite(IGNITION_SW_PORT,IGNITION_SW_PIN,0);
}
void setIgnitionSw(bool status){	
//GPIO_PinWrite(IGNITION_SW_PORT,IGNITION_SW_PIN,status);
}
 
void fuelValveInit(void){
		//PIN_Configure (FUEL_VALVE_PORT,FUEL_VALVE_PIN,(IOCON_MODE_PULLDOWN));
		//GPIO_SetDir(FUEL_VALVE_PORT,FUEL_VALVE_PIN,1);
		//GPIO_PinWrite(FUEL_VALVE_PORT,FUEL_VALVE_PIN,0);
}
void setFuelValve(bool status){ 	
//GPIO_PinWrite(FUEL_VALVE_PORT,FUEL_VALVE_PIN,status);
}
 
void setDcDc10VEnStatus(bool status){
	GPIO_PinWrite(DC_DC_10V_EN_PORT,DC_DC_10V_EN_PIN,status);
}
bool getDcDc10VEnStatus(void){
	return GPIO_PinRead(DC_DC_10V_EN_PORT,DC_DC_10V_EN_PIN);
}
    
 
void dcDc28VEnInit(void){
		/*PIN_Configure (DC_DC_10V_EN_PORT,DC_DC_10V_EN_PIN,(IOCON_MODE_PULLDOWN));
		GPIO_SetDir(DC_DC_10V_EN_PORT,DC_DC_10V_EN_PIN,1);
		GPIO_PinWrite(DC_DC_10V_EN_PORT,DC_DC_10V_EN_PIN,0);*/

}
void setDcDc28VEnStatus(bool status){
	//GPIO_PinWrite(DC_DC_10V_EN_PORT,DC_DC_10V_EN_PIN,status);
}
bool getDcDc28VEnStatus(void){
	return 0;// GPIO_PinRead(DC_DC_10V_EN_PORT,DC_DC_10V_EN_PIN);
}
    
 



//**********************************INPUTS FUNCTIONS********************************
void dcDc28vPGInit(void){
	/*PIN_Configure (DC_DC_PG_28V_PORT,DC_DC_PG_28V_PIN,(IOCON_MODE_PULLUP));
	GPIO_SetDir(DC_DC_PG_28V_PORT,DC_DC_PG_28V_PIN,GPIO_DIR_INPUT);
	GPIO_PinWrite(DC_DC_PG_28V_PORT,DC_DC_PG_28V_PIN,0);*/
}
bool getDcDc28vPG(void){
 	return 0;// GPIO_PinRead(DC_DC_PG_28V_PORT, DC_DC_PG_28V_PIN);
}
void dcDc5vPGInit(void){
 /*	PIN_Configure (DC_DC_PG_5V_PORT,DC_DC_PG_5V_PIN,(IOCON_MODE_PULLUP));
	GPIO_SetDir(DC_DC_PG_5V_PORT,DC_DC_PG_5V_PIN,GPIO_DIR_INPUT);
	GPIO_PinWrite(DC_DC_PG_5V_PORT,DC_DC_PG_5V_PIN,0);*/
}
bool getDcDc5vPG(void){
 	return 0;// GPIO_PinRead(DC_DC_PG_5V_PORT,DC_DC_PG_5V_PIN);
}
void dcDc10vPGInit(void){
 	/*PIN_Configure (DC_DC_PG_10V_PORT,DC_DC_PG_10V_PIN,(IOCON_MODE_PULLUP));
	GPIO_SetDir(DC_DC_PG_10V_PORT,DC_DC_PG_10V_PIN,GPIO_DIR_INPUT);
	GPIO_PinWrite(DC_DC_PG_10V_PORT,DC_DC_PG_10V_PIN,0);*/
}
bool getDcDc10vPG(void){
 	return 0;// GPIO_PinRead(DC_DC_PG_10V_PORT,DC_DC_PG_10V_PIN);
}




void pressSwInit(void){
//	GPIO_PinWrite(OIL_PRESS_SW_PORT,OIL_PRESS_SW_PIN,0);
}
bool getPressSw(void){
 	return false;//GPIO_PinRead(OIL_PRESS_SW_PORT,OIL_PRESS_SW_PIN);
}




//********************************SIGNALS FUNCTIONS*********************************
void buckPwmInit(uint32_t frequency) {

	
}
void setBuckPwmFreq(uint32_t frequency){

}
void rpmOutInit(uint32_t frequency) {
 
	
}
void setRpmOutPwmFreq(uint32_t frequency){
 
   
}
void setDcToDcFreqDuty(uint32_t frequency, uint16_t duty,bool reset){
	
	
}

//********************************Current Sens I2C FUNCTIONS*********************************
#define TIME_OUT_CUR_SENS_I2C (SystemCoreClock/10000)
bool curSensI2cWrite4Byte(uint8_t addr, uint8_t* data) {
 	#if CURRENT_SENS_EN
	uint32_t timeOut=0;
	uint8_t buf[5]={addr,data[0],data[1],data[2],data[3]};
	curSensDrv->MasterTransmit (CURRENT_SENS_I2C_ADDR, buf, 5, false); 
	// Wait until transfer completed 
	while (curSensDrv->GetStatus().busy){
		if(timeOut++>TIME_OUT_CUR_SENS_I2C){
			ddebug("\r\n I2c Current Sens Time Out W");
			return false;
		}
	}
	// Check if all data transferred 
	if (curSensDrv->GetDataCount () != 5){	
			ddebug("\r\n I2c W Current Check if all data transferred(2)  %d",curSensDrv->GetDataCount ());
		return false; 
		
	}
	delay(50);
	#endif
	return true;
}
bool curSensI2cRead4Byte(uint8_t addr,uint8_t* buf) {
 	#if CURRENT_SENS_EN	
		curSensDrv->Initialize (NULL); 
		curSensDrv->PowerControl (ARM_POWER_FULL);
		curSensDrv->Control      (ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_STANDARD);
		curSensDrv->Control      (ARM_I2C_BUS_CLEAR, 0);
	uint32_t timeOut=0;

	curSensDrv->MasterTransmit (CURRENT_SENS_I2C_ADDR, &addr, 1, true); 
	// Wait until transfer completed 
	while (curSensDrv->GetStatus().busy){
		if(timeOut++>TIME_OUT_CUR_SENS_I2C){
			ddebug("\r\n I2c Current Sens Time Out R");
			
			
		curSensDrv->Uninitialize (); 
		curSensDrv->PowerControl (ARM_POWER_OFF);
		//curSensDrv->Control      (ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_STANDARD);
		curSensDrv->Control      (ARM_I2C_BUS_CLEAR, 0);
			
			
			return false;
		}
	}
	// Check if all data transferred 
	if (curSensDrv->GetDataCount () != 1){
	ddebug("\r\n I2c R Current Check if all data transferred %d",curSensDrv->GetDataCount ());
		return false; 
		
	}
	curSensDrv->MasterReceive (CURRENT_SENS_I2C_ADDR, buf, 4, false);
	// Wait until transfer completed 
	while (curSensDrv->GetStatus().busy){
		if(timeOut++>TIME_OUT_CUR_SENS_I2C){
			ddebug("\r\n I2c Current Sens Time Out");
			return false;
		}
	}
	// Check if all data transferred 
	if (curSensDrv->GetDataCount () != 4){

	ddebug("\r\n I2c R Current Check if all data transferred(2)  %d",curSensDrv->GetDataCount ());
		
		return false;
		
		
	}
	#endif
	return true;
	
 
}
 

 
//***********************************EEPROM FUNCTIONS***********************************
bool write8bitEeprom (uint32_t addr, uint8_t data){


	
	return true;
}

bool read8bitEeprom (uint32_t addr,uint8_t* buf) { //
	

	
	return true;
}


//***********************************CAN FUNCTIONS***********************************
bool transmitCan(uint16_t canID,uint8_t dataLen,uint8_t* data){
#if CAN_LINK_EN
	//ddebug("\r\nCan  Send canID:%d  dataLen:%d",canID,dataLen);
	ARM_CAN_MSG_INFO tx_msg_info;
  memset(&tx_msg_info, 0U, sizeof(ARM_CAN_MSG_INFO));                           // Clear message info structure
  tx_msg_info.id = ARM_CAN_STANDARD_ID(canID);                            // Set Normal ID for transmit message
	
	
	
	
	/*ddebug("\r\nJetcu Analize1: canID:%d dataLen:%d  nodeId:%d  dataType:%d  serviceCode:%d  messageCode:%d  Data:%d  %d  %d  %d  ",
				canID,
				dataLen,
				data[0],
				data[1],
				data[2],
				data[3],
				data[4],
				data[5],
				data[6],
				data[7]
		);*/
		
		

  return (canLinkDriver->MessageSend(tx_obj_idx, &tx_msg_info, data, dataLen)==1U);     
	
	// ddebug("\r\nCan sent Count: %d",canLinkDriver->MessageSend(tx_obj_idx, &tx_msg_info, data, dataLen));
	//return true;
	#endif
	return true;
}

void canLinkObjectEvent (uint32_t obj_idx, uint32_t event) {
#if CAN_LINK_EN
 static uint8_t receivedData[8]={0,0,0,0,0,0,0,0};
	ARM_CAN_MSG_INFO rx_msg_info; 
	//ddebug("\r\nCan");
  if (obj_idx == rx_obj_idx) {                  // If receive object event
    if (event == ARM_CAN_EVENT_RECEIVE) {       // If message was received successfully
      if (canLinkDriver->MessageRead(rx_obj_idx, &rx_msg_info, receivedData, 8U) > 0U) {
           //	ddebug("\r\n R");               
				feedReceiveData(rx_msg_info.id,rx_msg_info.dlc,receivedData);				// Read received message
        // process received message ...
      }
    }
  }
  if (obj_idx == tx_obj_idx) {                  // If transmit object event
    if (event == ARM_CAN_EVENT_SEND_COMPLETE) { // If message was sent successfully
      // acknowledge sent message ...
			 	//ddebug("\r\n S");
    }
  }
		#endif
}

//***********************************ADC FUNCTIONS***********************************
uint16_t getOutputVoltageRaw(void){
	
	return 0;//ADC_GetValue(DC_TO_DC_VOLTAGE_OUT_ADC_INDEX);
}

float getOutputVoltageWithInput(uint16_t rawValue){


		return 0;//(VREF/ADC_MAX_VALUE)* ((R1_OUT + R2_OUT) / R2_OUT)*(float)ADC_GetValue(DC_TO_DC_VOLTAGE_OUT_ADC_INDEX);
 
}
float getOutputVoltage(void){
 
	return getOutputVoltageWithInput(getOutputVoltageRaw());
}


float getInputVoltage(void){


	///	ddebug("\r\nVal:%f",(VREF/ADC_MAX_VALUE)* ((R1 + R2) / R2));
		return 0;// ((VREF/ADC_MAX_VALUE)* ((R1_IN + R2_IN) / R2_IN)*(float)ADC_GetValue(DC_TO_DC_VOLTAGE_IN_ADC_INDEX))*0.87f;
 
}
float getETG_Sensor(void){
	
return 0;	
}
float getCIT_Sensor(void){
	
return 0;	
}
float getINT_Sensor(void){
	
return 0;	
}

void engineRpmInit(void){
 
  
}

 


uint32_t getEngineRpmBemf(void){
return 	0; 
}

void i2cHandler(uint32_t event){
	 
 ddebug("\r\n here: %d",event);
	 
}

 


//*****************************GPT TIMER FUNCTIONS*****************************
 
 

void gptTimerInit(void) {
gpt_config_t gptConfig;
    
    /* Get default configuration */
    GPT_GetDefaultConfig(&gptConfig);
    
    /* Use peripheral clock source */
    gptConfig.clockSource = kGPT_ClockSource_Periph;
    
    /* Initialize GPT module */
    GPT_Init(GPT1, &gptConfig);
    
    /* Set to maximum value (free-running counter) */
    GPT_SetOutputCompareValue(GPT1, kGPT_OutputCompare_Channel1, 0xFFFFFFFF);
    
    /* Start the timer */
    GPT_StartTimer(GPT1);
    
    /* Uncomment to print clock frequency */
    // uint32_t gpt_clock_frequency = CLOCK_GetFreq(kCLOCK_PerClk);
    // PRINTF("GPT Clock Frequency: %lu Hz\n", gpt_clock_frequency);
}
uint32_t getGptCounterValue(void) {
    return GPT_GetCurrentTimerCount(GPT1);
}

uint32_t getGptCounterDiffValueUs(uint32_t preValue) {
   // uint32_t currentTimerValue = GPT_GetCurrentTimerCount(GPT1);
    /*

    uint32_t diffTicks;
    if (preValue >= currentTimerValue) {
        diffTicks = preValue - currentTimerValue;
    } else {
        diffTicks = (preValue) + (0xFFFFFFFF - currentTimerValue) + 1;
    }*/
    
    /* Convert ticks to microseconds */
    return (uint32_t)((float)(GPT_GetCurrentTimerCount(GPT1)-preValue) * (1000000.0f / (float)CLOCK_GetFreq(kCLOCK_PerClk)));
}
//*****************************PIT TIMER FUNCTIONS*****************************
void pitTimerInit(void) {
    pit_config_t pitConfig;
    PIT_GetDefaultConfig(&pitConfig);
    PIT_Init(PIT, &pitConfig);
    PIT_SetTimerPeriod(PIT, kPIT_Chnl_0, 0xFFFFFFFF); // Set to maximum value (free-running counter)
    PIT_StartTimer(PIT, kPIT_Chnl_0);
	
	
	//uint32_t pit_clock_frequency = CLOCK_GetFreq(kCLOCK_Pit);
//printf("PIT Clock Frequency: %lu Hz\n", kCLOCK_Pit);
	
	
}

uint32_t getPitCounterValue(void) {
    return PIT_GetCurrentTimerCount(PIT, kPIT_Chnl_0);
}

uint32_t getPitCounterDiffValueUs(uint32_t preValue) {
  uint32_t currentTimerValue = PIT_GetCurrentTimerCount(PIT, kPIT_Chnl_0);
	return (double)((preValue >= currentTimerValue)? (preValue - currentTimerValue) :(((preValue - 0)) + (0xFFFFFFFF - currentTimerValue) + 1))*(1000000.0/(double)CLOCK_GetFreq(kCLOCK_PerClk));		
}
//*****************************SEPERATOR BLDC FUNCTIONS*****************************
void XbarInit(void){

 
	uint32_t XBAR_PIN_CONF= 
	(
		IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
		IOMUXC_SW_PAD_CTL_PAD_DSE(0b111)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
		IOMUXC_SW_PAD_CTL_PAD_SPEED(0b0)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
		IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
		IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
		IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
		IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
		IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled)
	);
    // Hysteresis Disabled

    // Configure GPIO_EMC_13 for XBAR functionality
    IOMUXC_SetPinMux(IOMUXC_GPIO_EMC_13_XBAR1_INOUT13, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_EMC_13_XBAR1_INOUT13, XBAR_PIN_CONF);

    // Initialize the XBAR module
    XBARA_Init(XBARA);

		IOMUXC_GPR->GPR6 = ((IOMUXC_GPR->GPR6 &
    (~(IOMUXC_GPR_GPR6_IOMUXC_XBAR_DIR_SEL_13_MASK ))) 
      | IOMUXC_GPR_GPR6_IOMUXC_XBAR_DIR_SEL_13(0x01U) 
    );
		
 
		// Connect the PWM trigger (or other source) to XBAR1_OUT13 (GPIO_EMC_13)
		//XBARA_SetSignalsConnection(XBARA, kXBARA1_InputLogicHigh, kXBARA1_OutputIomuxXbarInout13);
		// XBARA_SetSignalsConnection(XBARA, kXBARA1_InputFlexpwm2Pwm1OutTrig01, kXBARA1_OutputIomuxXbarInout13);

 
//	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputQtimer1Tmr1, kXBARA1_OutputIomuxXbarInout13);
	
}

 
 
void qtimerInit(void){

	/*
	// QTimer clock configuration 
#define QTMR_PRIMARY_SOURCE       (kQTMR_ClockDivide_128)
#define QTMR_CLOCK_SOURCE_DIVIDER (128U)
#define QTMR_SOURCE_CLOCK (CLOCK_GetFreq(kCLOCK_IpgClk) / QTMR_CLOCK_SOURCE_DIVIDER)

// For 50Hz, period = 20ms = 20,000 microseconds(50hz) 
#define TIMER_PERIOD_MICROSEC 20000 
	
	
  qtmr_config_t qtmrConfig;
    
    // Get default configuration
    QTMR_GetDefaultConfig(&qtmrConfig);
    
    // Initialize QTMR instance for channel 0 
    qtmrConfig.primarySource = QTMR_PRIMARY_SOURCE;
    QTMR_Init(TMR1, kQTMR_Channel_0, &qtmrConfig);
    
    // Calculate timer period for 50Hz operation (20ms period) 
    uint32_t periodCount = (uint32_t)((uint64_t)QTMR_SOURCE_CLOCK * TIMER_PERIOD_MICROSEC / 1000000U);
    
    // Set the timer period 
    QTMR_SetTimerPeriod(TMR1, kQTMR_Channel_0, periodCount);
    
    // Enable timer compare interrupt 
    QTMR_EnableInterrupts(TMR1, kQTMR_Channel_0, kQTMR_CompareInterruptEnable);
    
    // Enable timer interrupt in NVIC 
    EnableIRQ(TMR1_IRQn);
    
    // Enable QTimer1 DMA request 
    TMR1->CHANNEL[0].DMA |= TMR_DMA_IEFDE_MASK;  // Enable DMA on input edge flag 
    
    // Start the timer 
    QTMR_StartTimer(TMR1, kQTMR_Channel_0, kQTMR_PriSrcRiseEdge);*/
	
		
		#define QTMR_PRIMARY_SOURCE       (kQTMR_ClockDivide_128)
    #define QTMR_CLOCK_SOURCE_DIVIDER (32U)
    #define QTMR_SOURCE_CLOCK (CLOCK_GetFreq(kCLOCK_IpgClk) / QTMR_CLOCK_SOURCE_DIVIDER)
    #define TIMER_PERIOD_MICROSEC 1 // 20ms for 50Hz

    qtmr_config_t qtmrConfig;
    QTMR_GetDefaultConfig(&qtmrConfig);
    qtmrConfig.primarySource = QTMR_PRIMARY_SOURCE;
    QTMR_Init(TMR1, kQTMR_Channel_0, &qtmrConfig);

   // uint32_t periodCount = (uint32_t)((uint64_t)QTMR_SOURCE_CLOCK * TIMER_PERIOD_MICROSEC / 1000000U);
    QTMR_SetTimerPeriod(TMR1, kQTMR_Channel_0,20);

    QTMR_EnableInterrupts(TMR1, kQTMR_Channel_0, kQTMR_InputEdgeFlagDmaEnable);
    EnableIRQ(TMR1_IRQn);

    // Enable DMA on compare event 

	//	QTMR_EnableDma(TMR1, kQTMR_Channel_0, kQTMR_ComparatorPreload1DmaEnable);
    QTMR_StartTimer(TMR1, kQTMR_Channel_0, kQTMR_PriSrcRiseEdge);
 
		
}
void seperatorPwmBldcInit(void){
	//##################################### Config PWM #########################################
	{	
		//***********************************Config PWM Pins***********************************
		
		
		CLOCK_EnableClock(kCLOCK_Iomuxc);    
				 
		/*gpio_pin_config_t BldcPin_config = {
		.direction = kGPIO_DigitalOutput,//input| output
		.outputLogic = 0U,
		.interruptMode = kGPIO_NoIntmode
		};*/

		uint32_t PWM_PIN_CONF= 
		(
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b111)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b11)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled)
		);


		IOMUXC_SetPinMux(SEPERATOR_BLDC_A_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_A_LOW_FNC,PWM_PIN_CONF); 
		IOMUXC_SetPinMux(SEPERATOR_BLDC_A_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_A_HIGH_FNC,PWM_PIN_CONF); 

		IOMUXC_SetPinMux(SEPERATOR_BLDC_B_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_B_LOW_FNC,PWM_PIN_CONF); 
		IOMUXC_SetPinMux(SEPERATOR_BLDC_B_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_B_HIGH_FNC,PWM_PIN_CONF); 
			
		IOMUXC_SetPinMux(SEPERATOR_BLDC_C_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_C_LOW_FNC,PWM_PIN_CONF); 
		IOMUXC_SetPinMux(SEPERATOR_BLDC_C_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_C_HIGH_FNC,PWM_PIN_CONF); 



	//***********************************Config PWM Settings***********************************

	 pwm_config_t pwmConfig;
		/*
		 * pwmConfig.enableDebugMode = false;
		 * pwmConfig.enableWait = false;
		 * pwmConfig.reloadSelect = kPWM_LocalReload;
		 * pwmConfig.clockSource = kPWM_BusClock;
		 * pwmConfig.prescale = kPWM_Prescale_Divide_1;
		 * pwmConfig.initializationControl = kPWM_Initialize_LocalSync;
		 * pwmConfig.forceTrigger = kPWM_Force_Local;
		 * pwmConfig.reloadFrequency = kPWM_LoadEveryOportunity;
		 * pwmConfig.reloadLogic = kPWM_ReloadImmediate;
		 * pwmConfig.pairOperation = kPWM_Independent;
		 */
		 
		 
		PWM_GetDefaultConfig(&pwmConfig);

		SEPERATOR_BLDC_PWM_BASE_ADDR->MASK = 0xFFFF; // Mask all channels
		pwmConfig.reloadLogic = kPWM_ReloadPwmFullCycle;
		pwmConfig.pairOperation   = kPWM_ComplementaryPwmB;//kPWM_Independent;//


		pwmConfig.forceTrigger=kPWM_Force_External;
	 

		if (PWM_Init(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_A_MODULE_INDEX, &pwmConfig) == kStatus_Fail)
		{
				ddebug("PWM initialization failed\n");
				return ;
		}

		
		
		if (PWM_Init(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_B_MODULE_INDEX, &pwmConfig) == kStatus_Fail)
		{
				ddebug("PWM initialization failed\n");
				return ;
		}

		if (PWM_Init(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_C_MODULE_INDEX, &pwmConfig) == kStatus_Fail)
		{
				ddebug("PWM initialization failed\n");
				return ;
		}

		
		
		
		// Enable fault override control
		SEPERATOR_BLDC_PWM_BASE_ADDR->FCTRL |= PWM_FCTRL_FLVL(0xF); // Override all faults for all submodules
		SEPERATOR_BLDC_PWM_BASE_ADDR->FCTRL |= PWM_FCTRL_FAUTO(0xF); // Auto fault clear for all submodules
	 
		// Clear all fault status flags
		SEPERATOR_BLDC_PWM_BASE_ADDR->FSTS = 0xF; // Clear all fault status flags
		SEPERATOR_BLDC_PWM_BASE_ADDR->SM[0].DISMAP[0] = 0xFFFF;

		uint16_t deadTimeVal;
		pwm_signal_param_t pwmSignal[2];
		uint32_t pwmSourceClockInHz;
		uint32_t pwmFrequencyInHz = SEPERATOR_BLDC_PWM_FREQUENCE;

		// Calculate the prescaler and the mod value
		pwmSourceClockInHz = SEPERATOR_BLDC_PWM_SRC_CLK_FREQ;

		while (((pwmSourceClockInHz / (pwmConfig.prescale + 1)) / pwmFrequencyInHz) > 65535U) {
				pwmConfig.prescale++;
				if (pwmConfig.prescale > 7) { // Maximum prescaler value is 7 for this hardware
						ddebug("\r\nDesired frequency is too low\n");
						return;
				}
		}

		pwmSourceClockInHz = SEPERATOR_BLDC_PWM_SRC_CLK_FREQ / (pwmConfig.prescale + 1);

		/* Set deadtime count, we set this to about 650ns */
		deadTimeVal = ((uint64_t)pwmSourceClockInHz * SEPERATOR_BLDC_PWM_DEAD_TIME) / 1000000000;
		deadTimeVal=0;
		pwmSignal[0].pwmChannel       = kPWM_PwmA;
		pwmSignal[0].level            = kPWM_HighTrue;//kPWM_HighTrue
		pwmSignal[0].dutyCyclePercent = 0;
		pwmSignal[0].deadtimeValue    = deadTimeVal;
		pwmSignal[0].faultState       = kPWM_PwmFaultState0;
		pwmSignal[0].pwmchannelenable = true;

		pwmSignal[1].pwmChannel = kPWM_PwmB;
		pwmSignal[1].level      = kPWM_HighTrue;
		pwmSignal[1].dutyCyclePercent = 0;
		pwmSignal[1].deadtimeValue    = deadTimeVal;
		pwmSignal[1].faultState       = kPWM_PwmFaultState0;
		pwmSignal[1].pwmchannelenable = true;

		/*********** Configuration ************/
		
		//################################################################CAUTION################################################################
		//for next board you have to set A to High And B to Low For dead bound work ok and also VAL4 is not work to find middle of pwm now !
		
		
		
		PWM_SetupPwm(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_A_MODULE_INDEX, pwmSignal, 2, kPWM_SignedCenterAligned, pwmFrequencyInHz,pwmSourceClockInHz);
		PWM_SetupPwm(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_B_MODULE_INDEX, pwmSignal, 2, kPWM_SignedCenterAligned, pwmFrequencyInHz,pwmSourceClockInHz);
		PWM_SetupPwm(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_C_MODULE_INDEX, pwmSignal, 2, kPWM_SignedCenterAligned, pwmFrequencyInHz,pwmSourceClockInHz);

		SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL3=SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL5/2; 
//SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL3=200; 
		/* Set the load okay bit for all submodules to load registers from their buffer */
		PWM_SetPwmLdok(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX | SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX | SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX, true);

		/* Start the PWM generation from Submodules 0, 1 and 3 */
		PWM_StartTimer(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX | SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX | SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX);

		//PWM_OutputTriggerEnable
		SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].TCTRL= (((uint16_t)1U << (uint16_t)kPWM_ValueRegister_0));//|((uint16_t)(1U<<14))|((uint16_t)(1U<<12));//bit15= PWAOT0=>0b - Route the PWM_OUT_TRIG0 signal to PWM_OUT_TRIG0 port / 1b - Route the PWMA output to the PWM_OUT_TRIG0 port
	}
	
 
	 //***********************************Config DMA Settings***********************************
	/*
	
	typedef struct {//padding cheked
			int16_t val2;
			int16_t FRACVAL3; 
			int16_t val3;
    } phasePwmValsStruct ;
		
		#define DMA_CHANNEL_A_VAL 0U


		#define DMA_A_CHANNEL_SOURCE kDmaRequestMuxFlexPWM2ValueSub0

	
    #define TABLE_SIZE 256

    edma_config_t dmaConfig_A,dmaConfig_B,dmaConfig_C;
    edma_transfer_config_t transferConfigVal_A,transferConfigVal_B,transferConfigVal_C;
    edma_handle_t g_EDMA_HandleVal_A,g_EDMA_HandleVal_B,g_EDMA_HandleVal_C;
   
    static phasePwmValsStruct phaseA_Table[TABLE_SIZE], phaseB_Table[TABLE_SIZE], phaseC_Table[TABLE_SIZE];
    
    // Get the modulo value from the PWM configuration
    uint16_t pwmModulo_A = SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL1;
    
    // Generate sine tables with 120-degree phase shifts
    for (int i = 0; i < TABLE_SIZE; i++) {
        //Calculate duty cycle values (0-100%)
        //uint16_t dutyCycleA = (uint16_t)(((sinf(2.0f * M_PI * i / TABLE_SIZE) + 1.0f) / 2.0f) * pwmModulo_A);
        uint16_t dutyCycleA =i*4;
        //For SignedCenterAligned mode:
        phaseA_Table[i].val2 =phaseB_Table[i].val2 =phaseC_Table[i].val2 = -512;
        phaseA_Table[i].val3 =phaseB_Table[i].val3 =phaseC_Table[i].val3 = 512;
				phaseA_Table[i].FRACVAL3=phaseB_Table[i].FRACVAL3=phaseC_Table[i].FRACVAL3=0;
    }
    
    // Initialize DMAMUX
    DMAMUX_Init(DMAMUX);
    
    // Configure DMAMUX for FlexPWM trigger
    DMAMUX_SetSource(DMAMUX, DMA_CHANNEL_A_VAL, DMA_A_CHANNEL_SOURCE);
		
    DMAMUX_EnableChannel(DMAMUX, DMA_CHANNEL_A_VAL);

    // Initialize EDMA
    EDMA_GetDefaultConfig(&dmaConfig_A);

		
    EDMA_Init(DMA0, &dmaConfig_A);

    
    // Create EDMA handle
    EDMA_CreateHandle(&g_EDMA_HandleVal_A, DMA0, DMA_CHANNEL_A_VAL);

		
		// Prepare transfer configuration
    EDMA_PrepareTransfer(&transferConfigVal_A,
                         (void *)&phaseA_Table[0].val2,               			 // Source address
                         sizeof(uint16_t),                                	 // Source width
                         (void *)&SEPERATOR_BLDC_PWM_BASE_ADDR->SM[0].VAL2,  // Destination address
                         sizeof(uint16_t),                                 	 // Destination width
                         sizeof(uint16_t)*3,                                 // Bytes per minor loop
                         TABLE_SIZE * sizeof(uint16_t)*3,                    // Total bytes
                         kEDMA_MemoryToPeripheral);                          // Transfer type

												 
    
		// Submit transfer configuration to DMA
		EDMA_SubmitTransfer(&g_EDMA_HandleVal_A, &transferConfigVal_A);


		// Set up source address to reset after major loop completion
		// This is the key for continuous operation - reset source address after each major loop
		EDMA_SetMajorOffsetConfig(DMA0, DMA_CHANNEL_A_VAL, -(TABLE_SIZE * sizeof(uint16_t)*3), 0);

		// Disable channel auto-disable after major loop completion
		// This is critical for continuous operation
		DMA0->TCD[DMA_CHANNEL_A_VAL].CSR &= ~DMA_CSR_DREQ_MASK;										 
		// Make sure all interrupt flags are cleared
		EDMA_TcdDisableInterrupts((edma_tcd_t*)&DMA0->TCD[DMA_CHANNEL_A_VAL],DMA_CSR_INTHALF_MASK | DMA_CSR_INTMAJOR_MASK);
		// Start the DMA transfer
		EDMA_StartTransfer(&g_EDMA_HandleVal_A);
	
	
	
	*/
	
		//###################################  ACMP  CONFIGS #######################################
	{
		    CLOCK_EnableClock(kCLOCK_Iomuxc);

		gpio_pin_config_t gpio_config = {kGPIO_DigitalInput, 0, kGPIO_NoIntmode};
		uint32_t ACMP_PIN_CONF= 
		(
				IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
				IOMUXC_SW_PAD_CTL_PAD_DSE(6)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
				IOMUXC_SW_PAD_CTL_PAD_SPEED(0b01)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
				IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
				IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
				IOMUXC_SW_PAD_CTL_PAD_PUE(0)|			 //0b0..Keeper   0b1..Pull
				IOMUXC_SW_PAD_CTL_PAD_PUS(0b00)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
				IOMUXC_SW_PAD_CTL_PAD_HYS(0b01)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
		);
    // Initialize GPIO pins
    GPIO_PinInit(SEPERATOR_BLDC_ZC_N_ACMP_PORT, SEPERATOR_BLDC_ZC_N_ACMP_PIN, &gpio_config);
    GPIO_PinInit(SEPERATOR_BLDC_ZC_A_ACMP_PORT, SEPERATOR_BLDC_ZC_A_ACMP_PIN, &gpio_config);
    GPIO_PinInit(SEPERATOR_BLDC_ZC_B_ACMP_PORT, SEPERATOR_BLDC_ZC_B_ACMP_PIN, &gpio_config);
    GPIO_PinInit(SEPERATOR_BLDC_ZC_C_ACMP_PORT, SEPERATOR_BLDC_ZC_C_ACMP_PIN, &gpio_config);



    IOMUXC_SetPinMux(SEPERATOR_BLDC_ZC_N_ACMP_FUN, 0);		
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_ZC_N_ACMP_FUN,ACMP_PIN_CONF);
		IOMUXC_SetPinMux(SEPERATOR_BLDC_ZC_A_ACMP_FUN, 0);
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_ZC_A_ACMP_FUN,ACMP_PIN_CONF);
		IOMUXC_SetPinMux(SEPERATOR_BLDC_ZC_B_ACMP_FUN, 0);
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_ZC_B_ACMP_FUN,ACMP_PIN_CONF);
		IOMUXC_SetPinMux(SEPERATOR_BLDC_ZC_C_ACMP_FUN, 0);
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_ZC_C_ACMP_FUN,ACMP_PIN_CONF);
 
    cmp_config_t cmpConfig;
    CMP_GetDefaultConfig(&cmpConfig);

		cmpConfig.enableCmp = true;
    cmpConfig.hysteresisMode = kCMP_HysteresisLevel2;
    cmpConfig.enableHighSpeed = false;
    cmpConfig.enableInvertOutput = false;
    cmpConfig.useUnfilteredOutput = false ;
    cmpConfig.enablePinOut = true;


// Initialize CMP
   CMP_Init(SEPERATOR_BLDC_ZC_ACMP_BASE, &cmpConfig);

    // Set input channels
    CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL, SEPERATOR_BLDC_ZC_B_ACMP_CHANNEL); // Set appropriate positive and negative channels

    // Configure filter
    cmp_filter_config_t filterConfig;
		filterConfig.enableSample=true;
    filterConfig.filterCount = 2U;
    filterConfig.filterPeriod =2U;
    CMP_SetFilterConfig(SEPERATOR_BLDC_ZC_ACMP_BASE, &filterConfig);


		CMP_EnableWindowMode(SEPERATOR_BLDC_ZC_ACMP_BASE,true);
    // Enable interrupts for rising and falling edges
		CMP_EnableInterrupts(SEPERATOR_BLDC_ZC_ACMP_BASE, kCMP_OutputRisingInterruptEnable);
  //  CMP_DisableInterrupts(SEPERATOR_BLDC_ZC_ACMP_BASE,kCMP_OutputRisingInterruptEnable);
// XBARA_SetSignalsConnection(XBARA, kXBARA1_InputAcmp1Out, kXBARA1_OutputIomuxXbarInout13);
 
		EnableIRQ(ACMP3_IRQn);



  // Initialize the XBAR
  //  XBARA_Init(XBARA);

    // Connect the PWM signal to the CMP window input
  // XBARA_SetSignalsConnection(XBARA, kXBARA1_InputLogicLow, kXBARA1_OutputAcmp1Sample);
	}
	//###################################  XBARA CONFIGS #######################################
	{
	
	// Initialize the XBAR module
  XBARA_Init(XBARA);
	XBARB_Init(XBARB);
	//	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputFlexpwm2Pwm1OutTrig01, kXBARA1_OutputAcmp3Sample);
		
		
	XBARB_SetSignalsConnection(XBARB, kXBARB2_InputFlexpwm2Pwm1OutTrig01, kXBARB2_OutputAoi1In00);
	XBARB_SetSignalsConnection(XBARB, kXBARA1_InputLogicHigh, kXBARB2_OutputAoi1In01);	
	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputAoi1Out0, kXBARA1_OutputAcmp3Sample); 
		
	
		
	
	//XBARA_SetSignalsConnection(XBARA, kXBARA1_InputFlexpwm2Pwm1OutTrig01, kXBARA1_OutputIomuxXbarInout13);//ALL SIGNALS ARE SYNC SO NO MATTER WHITCH SIGNAL WE WANT
	
//	XBARA_SetSignalsConnection(XBARA, SEPERATOR_BLDC_PWM_OUT_XBARA_TRIGER, kXBARB2_OutputAoi1In00);
//	XBARA_SetSignalsConnection(XBARA, SEPERATOR_BLDC_QTMR_XBARA_BEMF_SAFE, kXBARB2_OutputAoi1In01);	
	//XBARA_SetSignalsConnection(XBARA, kXBARA1_InputAoi1Out0, SEPERATOR_BLDC_ACMP_XBARA_SAMPLE); 
		
	//XBARA_SetSignalsConnection(XBARA, SEPERATOR_BLDC_PWM_OUT_XBARA_TRIGER, SEPERATOR_BLDC_ACMP_XBARA_SAMPLE); 
		
	//XBARA_SetSignalsConnection(XBARA, SEPERATOR_BLDC_QTMR_XBARA_COMMUTATE_FORCE_OUT, SEPERATOR_BLDC_PWM_FORCEOUT_OUT_XBARA_TRIGER);	
		
	//XBARA_SetSignalsConnection(XBARA, kXBARA1_InputAcmp1Out, kXBARA1_OutputIomuxXbarInout13);
		
		
		
		//XBARA_SetSignalsConnection(XBARA, kXBARA1_InputFlexpwm2Pwm1OutTrig01, kXBARA1_OutputIomuxXbarInout13)
	//	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputFlexpwm2Pwm1OutTrig01, kXBARA1_OutputAcmp3Sample);	
	//	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputFlexpwm2Pwm3OutTrig01, kXBARA1_OutputIomuxXbarInout13);
		//XBARA_SetSignalsConnection(XBARA, kXBARA1_InputAcmp1Out, kXBARA1_OutputIomuxXbarInout13);
		//XBARA_SetSignalsConnection(XBARA, kXBARA1_InputAcmp1Out, kXBARA1_OutputQtimer1Tmr0);
		
		
	//	XBARA_SetSignalsConnection(XBARA,kXBARA1_InputQtimer1Tmr3, kXBARA1_OutputIomuxXbarInout13);	
		
		
	//	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputFlexpwm2Pwm3OutTrig01, kXBARA1_OutputIomuxXbarInout13);	
			
		
		
		
		//##XBARA_SetSignalsConnection(XBARA, kXBARA1_InputFlexpwm2Pwm1OutTrig01, kXBARA1_OutputAcmp3Sample);
				
				
		
		
		
//	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputAcmp1Out, kXBARA1_OutputIomuxXbarInout13);
//	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputAcmp1Out, kXBARA1_OutputQtimer1Tmr3);//RPM
//	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputQtimer1Tmr0, kXBARA1_OutputFlexpwm2ExtForce);


//XBARA_SetSignalsConnection(XBARA, kXBARA1_InputQtimer1Tmr0, kXBARA1_OutputIomuxXbarInout13);
		
	aoi_event_config_t aoiEventLogicStruct;

	/* Configure the AOI event */
	aoiEventLogicStruct.PT0AC = kAOI_InputSignal;    /* Pwm output*/
	aoiEventLogicStruct.PT0BC = kAOI_InputSignal;    /* Qtimer output*/
	aoiEventLogicStruct.PT0CC = kAOI_LogicOne;
	aoiEventLogicStruct.PT0DC = kAOI_LogicOne;

	aoiEventLogicStruct.PT1AC = kAOI_LogicZero;
	aoiEventLogicStruct.PT1BC = kAOI_LogicOne;
	aoiEventLogicStruct.PT1CC = kAOI_LogicOne;
	aoiEventLogicStruct.PT1DC = kAOI_LogicOne;

	aoiEventLogicStruct.PT2AC = kAOI_LogicZero;
	aoiEventLogicStruct.PT2BC = kAOI_LogicOne;
	aoiEventLogicStruct.PT2CC = kAOI_LogicOne;
	aoiEventLogicStruct.PT2DC = kAOI_LogicOne;

	aoiEventLogicStruct.PT3AC = kAOI_LogicZero;
	aoiEventLogicStruct.PT3BC = kAOI_LogicOne;
	aoiEventLogicStruct.PT3CC = kAOI_LogicOne;
	aoiEventLogicStruct.PT3DC = kAOI_LogicOne;

	/* Init AOI module. */
	AOI_Init(AOI);
	AOI_SetEventLogicConfig(AOI, kAOI_Event0, &aoiEventLogicStruct);
	
}
		
		
  
}
void runMotor(void);
 


/*



    case COMMUTATE_STOP:
		//UH=0 UL=0  VH=0 VL=0  WH=0 WL=0
		setSeperatorBldcSignal(BLDC_SIGNAL_NUTRAL,BLDC_SIGNAL_NUTRAL,BLDC_SIGNAL_NUTRAL);
		osDelay(OS_TICK_FREQ/10);
    break;

		case COMMUTATE_BREAK:
		//UH=0 UL=1  VH=0 VL=1  WH=0 WL=1
		setSeperatorBldcSignal(BLDC_SIGNAL_LOW,BLDC_SIGNAL_LOW,BLDC_SIGNAL_LOW);
		osDelay(OS_TICK_FREQ/10);
    break;
		
		case COMMUTATE_ALIGN:
		//UH=P UL=!P  VH=0 VL=1  WH=0 WL=1	
		setSeperatorBldcSignal(BLDC_SIGNAL_PWM,BLDC_SIGNAL_LOW,BLDC_SIGNAL_LOW);
		osDelay(OS_TICK_FREQ/10);
    break;
				



*/
void seperatorBldcCommutator(void){
 static uint8_t stepIndex=COMMUTATE_B_C;
		
/*		#define COMMUTATE_DELAY_A (OS_TICK_FREQ/((float)speed/(float)1)) 
		#define COMMUTATE_DELAY_B (OS_TICK_FREQ/((float)speed/(float)1)) 
		#define COMMUTATE_DELAY_C (OS_TICK_FREQ/((float)speed/(float)1)) 		
		
		*/
	 CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,false);
		//CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,true);

	switch(stepIndex) {


		case COMMUTATE_A_B:
		//ddebug("\r\n N:1 ");
		
		//AH=P AL=!P	 BH=0 BL=1	CH=0 CL=0
		setSeperatorBldcSignal(BLDC_SIGNAL_PWM,BLDC_SIGNAL_LOW,BLDC_SIGNAL_NUTRAL);
		
		CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_C_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL);//Rising	

	
		//CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_C_ACMP_CHANNEL);//Falling
		//flag=kCMP_OutputRisingEventFlag;
		
		//CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,true);
		//osDelay(COMMUTATE_DELAY_B);
    break;

		case COMMUTATE_A_C:
		//ddebug("\r\n N:2 ");
		//AH=P AL=!P	BH=0 BL=0	CH=0 CL=1
		setSeperatorBldcSignal(BLDC_SIGNAL_PWM,BLDC_SIGNAL_NUTRAL,BLDC_SIGNAL_LOW);
	
		CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_B_ACMP_CHANNEL);//Falling

		//CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_B_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL);//Rising
		//flag=kCMP_OutputFallingEventFlag;
		
		//CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,false);
		//osDelay(COMMUTATE_DELAY_A);
    break;
				
		case COMMUTATE_B_C:
		//ddebug("\r\n N:3 ");
		//AH=0 AL=0	BH=P BL=!P	CH=0 CL=1
		setSeperatorBldcSignal(BLDC_SIGNAL_NUTRAL,BLDC_SIGNAL_PWM,BLDC_SIGNAL_LOW);
		
		CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_A_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL);//Rising

		
		//CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_A_ACMP_CHANNEL);//Falling
		//flag=kCMP_OutputRisingEventFlag;
		
		//CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,false);
		//osDelay(COMMUTATE_DELAY_A);		
    break;
				
		case COMMUTATE_B_A:
		//ddebug("\r\n N:4 ");
		//AH=0 AL=1	BH=P BL=!P	CH=0 CL=0
		setSeperatorBldcSignal(BLDC_SIGNAL_LOW,BLDC_SIGNAL_PWM,BLDC_SIGNAL_NUTRAL);
		
		CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_C_ACMP_CHANNEL);//Falling

		
		//CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_C_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL);//Rising
		//flag=kCMP_OutputFallingEventFlag;
		//CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,true);
		//osDelay(COMMUTATE_DELAY_C);
    break;
			
    case COMMUTATE_C_A:
		//ddebug("\r\n N:5 ");
		//AH=0 AL=1	BH=0 BL=0	CH=P CL=!P
		setSeperatorBldcSignal(BLDC_SIGNAL_LOW,BLDC_SIGNAL_NUTRAL,BLDC_SIGNAL_PWM);
		
		CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_B_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL);//Rising

		
		//CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_B_ACMP_CHANNEL);//Falling
		//flag=kCMP_OutputRisingEventFlag;
		
		//CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,false);		 
		//osDelay(COMMUTATE_DELAY_C);      
    break;
		
    case COMMUTATE_C_B:
		//ddebug("\r\n N:6 ");
		//AH=0 AL=0	BH=0 BL=1	CH=P CL=!P
		setSeperatorBldcSignal(BLDC_SIGNAL_NUTRAL,BLDC_SIGNAL_LOW,BLDC_SIGNAL_PWM);
		
		CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_A_ACMP_CHANNEL);//Falling

		
		//CMP_SetInputChannels(SEPERATOR_BLDC_ZC_ACMP_BASE,SEPERATOR_BLDC_ZC_A_ACMP_CHANNEL,SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL);//Rising
		//flag=kCMP_OutputFallingEventFlag;
		
		//CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,false);
		
		//osDelay(COMMUTATE_DELAY_B);
		break;
		
 

		default :
		break;
	}
	 	CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,true);	
		stepIndex++;
		stepIndex%=6;

}
static uint32_t rpm= 0;
void ACMP3_IRQHandler(void){
  
//	static uint32_t preTime= 0;

	
	// seperatorSetSafeBemfTimer(false,0);
	
//ddebug("\r\nF");
	
	//CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,false);
	//runMotor();
   if ((CMP_GetStatusFlags(CMP3) & kCMP_OutputRisingEventFlag)==kCMP_OutputRisingEventFlag) {
// ddebug("\r\nR");
		//	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputLogicHigh, kXBARA1_OutputIomuxXbarInout13);
		// runMotor();
		 	 	seperatorBldcCommutator();
	 //rpm=getGptCounterDiffValueUs(preTime);
		 //rpm=getGptCounterValue()-preTime;
	 // preTime=getGptCounterValue();
		 
    }
 
   /* if ((CMP_GetStatusFlags(CMP3) & kCMP_OutputFallingEventFlag)==kCMP_OutputFallingEventFlag) {
		//	XBARA_SetSignalsConnection(XBARA, kXBARA1_InputLogicLow, kXBARA1_OutputIomuxXbarInout13);
  //ddebug("\r\nF");
			 
    } */
		
	//seperatorSetSafeBemfTimer(true,20);
	
	CMP_ClearStatusFlags(CMP3, kCMP_OutputRisingEventFlag|kCMP_OutputFallingEventFlag);

}
void printValue(void){
 static uint32_t preTime= 0;
	
	
 
/*	ddebug("\r\n Val0=%d \r\n Val1=%d \r\n Val2=%d \r\n Val3=%d \r\n Val4=%d \r\n Val5=%d \r\n\r\n\r\n",
	
	SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL0,
	SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL1,
	SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL2,
	SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL3,
	SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL4,
	SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL5
	
	);*/
	
	
	ddebug("\r\n RPM=%d ",rpm);
	
	
	
}
 
void SEPERATOR_BLDC_QTMR_IRQ_HANDLER(void) {
static bool temp=false;

	if (QTMR_GetStatus(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_COMMUTATE_QTMR_CHANNEL) & kQTMR_CompareFlag) {
        QTMR_ClearStatusFlags(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_COMMUTATE_QTMR_CHANNEL, kQTMR_CompareFlag);
				ddebug("\r\n COMMUTATE_QTMR");
		
	
				SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_COMMUTATE_QTMR_CHANNEL].SCTRL |= 1<<2;  // FORCE OFLAG output AS VAL (VAL By default is 0)
  }
 
	if (QTMR_GetStatus(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL) & kQTMR_CompareFlag) {
        QTMR_ClearStatusFlags(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL, kQTMR_CompareFlag);
				ddebug("\r\n BEMF_SAFE_QTMR");
		   // Clear the interrupt flag
    
  }
				
	if (QTMR_GetStatus(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL) & kQTMR_CompareFlag) {
        QTMR_ClearStatusFlags(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL, kQTMR_CompareFlag);
				ddebug("\r\n NO_EMF_FAILSAFE_QTMR");
 
  }
		if (QTMR_GetStatus(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL) & kQTMR_CompareFlag) {
        QTMR_ClearStatusFlags(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, kQTMR_CompareFlag);
				ddebug("\r\n SEPERATOR_BLDC_RPM_QTMR_CHANNEL");
			updateRate(DCDC_THREAD);
					
  }		
		
}
 
uint32_t getSeperatorRpm(void){
	
	#define CLOCK_SOURCE_DIVIDER 32.0f
	#define BLDC_MOTOR_NUM_POLE_MAGNET 14
	//EVERY MAHNET IS 3 COMMUATION AND 6 COMUTATION /3 =>2 
 // float effectiveClock = ; // Conter count Every Secound
	return  TMR1->CHANNEL[3].CAPT;// (  (float)(  60*((float)CLOCK_GetFreq(kCLOCK_IpgClk)  / CLOCK_SOURCE_DIVIDER)  /  (TMR1->CHANNEL[3].CAPT*(BLDC_MOTOR_NUM_POLE_MAGNET/2))   )   );

}
void seperatorSetSafeBemfTimer(bool status,uint32_t uSec){

	if(!status){
		QTMR_StopTimer(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL);
   /* Set OFLAG to zero using the FORCE bit in SCTRL register */
    /* First, set the Force OFLAG Value bit (FORCE_FILT) to 0 */
    SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL].SCTRL &= ~TMR_SCTRL_VAL_MASK;
    
    /* Then, set the Force OFLAG bit (FORCE) to force the output to the value in VAL */
    SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL].SCTRL |= TMR_SCTRL_FORCE_MASK;
			return;
	}
	#define QTMR_PRIMARY_SOURCE       (kQTMR_ClockDivide_128)
	#define QTMR_SOURCE_CLOCK (CLOCK_GetFreq(kCLOCK_IpgClk) / QTMR_CLOCK_SOURCE_DIVIDER)
 
	qtmr_config_t qtmrConfig;
	QTMR_GetDefaultConfig(&qtmrConfig); 
	qtmrConfig.primarySource = QTMR_PRIMARY_SOURCE;

	//Initialize Channel  
	QTMR_Init(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL, &qtmrConfig);
	QTMR_SetTimerPeriod(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL, USEC_TO_COUNT(uSec,QTMR_SOURCE_CLOCK));  


	//QTMR_EnableInterrupts(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL, kQTMR_CompareInterruptEnable);
	//EnableIRQ(SEPERATOR_BLDC_QTMR_IRQ_ID);


	IOMUXC_GPR->GPR6 |= 1<<1;//QTIMER1 TMR1 input select : 0 input from IOMUX  1 input from XBAR

	QTMR_StartTimer(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL, kQTMR_PriSrcRiseEdge);

	SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL].CTRL |= TMR_CTRL_OUTMODE(2);  // Toggle output on compare
	SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL].SCTRL |= TMR_SCTRL_OEN_MASK;  // Enable output
 
}
void initSepRpmCapture(){

	qtmr_config_t qtmrConfig;
	QTMR_GetDefaultConfig(&qtmrConfig); 
	qtmrConfig.primarySource = kQTMR_ClockDivide_32;
	
	QTMR_Init(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, &qtmrConfig);
	QTMR_SetTimerPeriod(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, 65535); 

	QTMR_SetupInputCapture(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL,kQTMR_Counter3InputPin,false,true,kQTMR_RisingEdge);
	QTMR_StartTimer(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, kQTMR_PriSrcRiseEdge);

	QTMR_EnableInterrupts(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, kQTMR_CompareInterruptEnable);
	EnableIRQ(SEPERATOR_BLDC_QTMR_IRQ_ID);
}
void seperatorQtimerInit(uint32_t commutateTimeMicroSec,uint32_t backEmfSafeTimeMicroSec,uint32_t noBEMF_FailSafeTimeMicroSec){
  /* The QTMR instance/channel used for board */
 

    /* Interrupt number and interrupt handler for the QTMR instance used */

    /* QTMR Clock source divider for IPG clock source, align these macros. */
    #define QTMR_PRIMARY_SOURCE       (kQTMR_ClockDivide_128)
    //#define QTMR_CLOCK_SOURCE_DIVIDER (128U)
    /* The frequency of the source clock after division. */
    #define QTMR_SOURCE_CLOCK (CLOCK_GetFreq(kCLOCK_IpgClk) / QTMR_CLOCK_SOURCE_DIVIDER)

    qtmr_config_t qtmrConfig;
		//
	
	    // Calculate timer periods based on input microseconds
		uint16_t commutateCount = (uint16_t)((uint64_t)((uint64_t)QTMR_SOURCE_CLOCK * (uint64_t)commutateTimeMicroSec) / 1000000U);
		uint16_t bemfSafeCount  = (uint16_t)((uint64_t)((uint64_t)QTMR_SOURCE_CLOCK * (uint64_t)backEmfSafeTimeMicroSec) / 1000000U);
		uint16_t noEmfCount = (uint16_t)((uint64_t)((uint64_t)QTMR_SOURCE_CLOCK * (uint64_t)noBEMF_FailSafeTimeMicroSec) / 1000000U);
		uint16_t rpmCount = 65535 ;
	
	
		//ddebug("\r\n o1: %d o2: %d o3: %d",commutateCount,bemfSafeCount,noEmfCount);
    QTMR_GetDefaultConfig(&qtmrConfig);
 
    /* Initialize QTMR instance for all channels. */
    qtmrConfig.primarySource = QTMR_PRIMARY_SOURCE;
  
 
  		
		/* Initialize Channel 2 */
    //QTMR_Init(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL, &qtmrConfig);
    //QTMR_SetTimerPeriod(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL, noEmfCount);  
   
		//SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL].CTRL |= 1U<<6;
   	//Clear and set control bits for repeat mode
		//SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL].CTRL &= ~TMR_CTRL_LENGTH_MASK;
		//SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL].CTRL |= TMR_CTRL_LENGTH_MASK; // Set repeat mode
		//Set compare mode and toggle output
	/*	SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL].CTRL &= ~TMR_CTRL_CM_MASK;
		SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL].CTRL |= TMR_CTRL_CM(3);
		SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL].CTRL |= TMR_CTRL_OUTMODE(1);
	 */
	 
	 
		/* Initialize Channel 3 */
    /*QTMR_Init(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, &qtmrConfig);
		QTMR_SetTimerPeriod(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, 65535); 
   
		//SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_RPM_QTMR_CHANNEL].CTRL |= 1U<<6;
		//Clear and set control bits for repeat mode
		SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_RPM_QTMR_CHANNEL].CTRL &= ~TMR_CTRL_LENGTH_MASK;
		SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_RPM_QTMR_CHANNEL].CTRL |= TMR_CTRL_LENGTH_MASK; // Set repeat mode
		//Set compare mode and toggle output
		SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_RPM_QTMR_CHANNEL].CTRL &= ~TMR_CTRL_CM_MASK;
		SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_RPM_QTMR_CHANNEL].CTRL |= TMR_CTRL_CM(3);
		SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_RPM_QTMR_CHANNEL].CTRL |= TMR_CTRL_OUTMODE(1);
		
		SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_RPM_QTMR_CHANNEL].CTRL |= TMR_CTRL_OUTMODE(3);  // Toggle output on compare
		SEPERATOR_BLDC_QTMR_BASEADDR->CHANNEL[SEPERATOR_BLDC_RPM_QTMR_CHANNEL].SCTRL |= TMR_SCTRL_OEN_MASK;  // Enable output
		
 */
 
		qtmrConfig.primarySource = kQTMR_ClockDivide_32;
		QTMR_Init(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, &qtmrConfig);
		QTMR_SetTimerPeriod(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, 65535); 

		QTMR_SetupInputCapture(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL,kQTMR_Counter3InputPin,false,true,kQTMR_RisingEdge);

 
		/* Enable interrupts for all channels */
  //  QTMR_EnableInterrupts(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_COMMUTATE_QTMR_CHANNEL, kQTMR_CompareInterruptEnable);
  // QTMR_EnableInterrupts(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL, kQTMR_CompareInterruptEnable);
   // QTMR_EnableInterrupts(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL, kQTMR_CompareInterruptEnable);
		//QTMR_EnableInterrupts(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, kQTMR_EdgeInterruptEnable);
   //EnableIRQ(SEPERATOR_BLDC_QTMR_IRQ_ID);

    /* Start timers for all channels */
  //  QTMR_StartTimer(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_COMMUTATE_QTMR_CHANNEL, kQTMR_PriSrcRiseEdge);
   // QTMR_StartTimer(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL, kQTMR_PriSrcRiseEdge);
   // QTMR_StartTimer(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL, kQTMR_PriSrcRiseEdge);
		 QTMR_StartTimer(SEPERATOR_BLDC_QTMR_BASEADDR, SEPERATOR_BLDC_RPM_QTMR_CHANNEL, kQTMR_PriSrcRiseEdge);
		
	 
		
		
	//	XBARA_SetSignalsConnection(XBARA,kXBARA1_InputQtimer1Tmr3, kXBARA1_OutputIomuxXbarInout13);
		
		
				
}
void setSeperatorBldcDutyCycle(uint16_t dutyCycle){
	/*PWM_UpdatePwmDutycycleHighAccuracy(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_A_MODULE_INDEX, kPWM_PwmA, kPWM_SignedCenterAligned, dutyCycle);
	PWM_UpdatePwmDutycycleHighAccuracy(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_B_MODULE_INDEX, kPWM_PwmA, kPWM_SignedCenterAligned, dutyCycle);
PWM_UpdatePwmDutycycleHighAccuracy(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_C_MODULE_INDEX, kPWM_PwmA, kPWM_SignedCenterAligned, dutyCycle);
*/
	PWM_UpdatePwmDutycycleHighAccuracy(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_A_MODULE_INDEX, kPWM_PwmB, kPWM_SignedCenterAligned, dutyCycle);
	PWM_UpdatePwmDutycycleHighAccuracy(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_B_MODULE_INDEX, kPWM_PwmB, kPWM_SignedCenterAligned, dutyCycle);
	PWM_UpdatePwmDutycycleHighAccuracy(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_C_MODULE_INDEX, kPWM_PwmB, kPWM_SignedCenterAligned, dutyCycle);
	SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL3=SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL1; 
		//50.8.46 Software Controlled Output Register (SWCOUT)  
	SEPERATOR_BLDC_PWM_BASE_ADDR->SWCOUT =(0x55);//55 for B to LOW Driver   0xAA For A to LOW
	PWM_SetPwmLdok(SEPERATOR_BLDC_PWM_BASE_ADDR,
		SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX|
		SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX|
		SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX,
		true
	); 
						


}
void setSeperatorBldcSignal(BldcPwmSignalTypeEnum PhaseA,BldcPwmSignalTypeEnum PhaseB,BldcPwmSignalTypeEnum PhaseC){
	

	 
	  XBARA_SetSignalsConnection(XBARA, kXBARA1_InputLogicLow, kXBARA1_OutputFlexpwm2ExtForce);
		

 
		//50.8.46 Software Controlled Output Register (SWCOUT)  WE Fill it once .
 	SEPERATOR_BLDC_PWM_BASE_ADDR->SWCOUT =(0x55);//55 for B to LOW Driver   0xAA For A to LOW
 
		
		//50.8.47 PWM Source Select Register (DTSRCSEL)   
		SEPERATOR_BLDC_PWM_BASE_ADDR->DTSRCSEL =(
			(uint16_t)(((PhaseA==BLDC_SIGNAL_LOW)*0xA)<<(SEPERATOR_BLDC_A_MODULE_INDEX*4))| //Submodule A Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
	(uint16_t)(((PhaseB==BLDC_SIGNAL_LOW)*0xA)<<(SEPERATOR_BLDC_B_MODULE_INDEX*4))| //Submodule B Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
			(uint16_t)(((PhaseC==BLDC_SIGNAL_LOW)*0xA)<<(SEPERATOR_BLDC_C_MODULE_INDEX*4))|  //Submodule C Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
	
	
			(uint16_t)(((PhaseA==BLDC_SIGNAL_NUTRAL)*0xA)<<(SEPERATOR_BLDC_A_MODULE_INDEX*4))| //Submodule A Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
			(uint16_t)(((PhaseB==BLDC_SIGNAL_NUTRAL)*0xA)<<(SEPERATOR_BLDC_B_MODULE_INDEX*4))| //Submodule B Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
			(uint16_t)(((PhaseC==BLDC_SIGNAL_NUTRAL)*0xA)<<(SEPERATOR_BLDC_C_MODULE_INDEX*4))  //Submodule C Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 



	
			//(uint16_t)(((PhaseA==BLDC_SIGNAL_PWM)*0x8)<<(SEPERATOR_BLDC_A_MODULE_INDEX*4))| //Submodule A Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
			//(uint16_t)(((PhaseB==BLDC_SIGNAL_PWM)*0x8)<<(SEPERATOR_BLDC_B_MODULE_INDEX*4))| //Submodule B Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
			//(uint16_t)(((PhaseC==BLDC_SIGNAL_PWM)*0x8)<<(SEPERATOR_BLDC_C_MODULE_INDEX*4))  //Submodule C Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
		);
		//XBARA_SetSignalsConnection(XBARA, kXBARA1_InputLogicHigh, kXBARA1_OutputFlexpwm2ExtForce);
				
		//osDelay(OS_TICK_FREQ/1000);
		//XBARA_SetSignalsConnection(XBARA, kXBARA1_InputLogicLow, kXBARA1_OutputFlexpwm2ExtForce);
		
		
		
		SEPERATOR_BLDC_PWM_BASE_ADDR->MASK=(
		
		(
			(uint16_t)(
			((PhaseA==BLDC_SIGNAL_NUTRAL)*SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX)|
			((PhaseB==BLDC_SIGNAL_NUTRAL)*SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX)|
			((PhaseC==BLDC_SIGNAL_NUTRAL)*SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX)
			)<<8 
		 )|
			
			(//INVERT PWM DISABLE
			(uint16_t)(
			((PhaseA==BLDC_SIGNAL_PWM)*SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX)|
			((PhaseB==BLDC_SIGNAL_PWM)*SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX)|
			((PhaseC==BLDC_SIGNAL_PWM)*SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX)
			)<<8 
			)
			
			
		
		
		
		);
	//SEPERATOR_BLDC_PWM_BASE_ADDR->MASK=(
	
			/*(
			(uint16_t)(
			((PhaseA==BLDC_SIGNAL_NUTRAL)*SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX)|
			((PhaseB==BLDC_SIGNAL_NUTRAL)*SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX)|
			((PhaseC==BLDC_SIGNAL_NUTRAL)*SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX)
			)<<4 
			)|//MASKB Nutral
	
			(
			(uint16_t)(
			((PhaseA==BLDC_SIGNAL_NUTRAL)*SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX)|
			((PhaseB==BLDC_SIGNAL_NUTRAL)*SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX)|
			((PhaseC==BLDC_SIGNAL_NUTRAL)*SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX)
			)<<8 
			)|//MASKA Nutral
	 
			(
			(uint16_t)(
			((PhaseA==BLDC_SIGNAL_LOW)*SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX)|
			((PhaseB==BLDC_SIGNAL_LOW)*SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX)|
			((PhaseC==BLDC_SIGNAL_LOW)*SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX)
			)<<8  
			)//MASKA lOW
			*/
		//);

 			 XBARA_SetSignalsConnection(XBARA, kXBARA1_InputLogicHigh, kXBARA1_OutputFlexpwm2ExtForce);
	  
		
} 
 
//********************************* MAIN INITIALIZE ********************************
void initializeHardware(void){

	BOARD_ConfigMPU();
	BOARD_BootClockRUN(); 
 
	CLOCK_EnableClock(kCLOCK_Iomuxc);   
	 
	gpio_pin_config_t OUT_GPIO_CONFIG = {
	.direction = kGPIO_DigitalOutput,//input| output
	.outputLogic = 0U,
	.interruptMode = kGPIO_NoIntmode
	};

	#if STATUS_LED_EN

			IOMUXC_SetPinMux(STATUS_LED_FNC, 0U); 

			IOMUXC_SetPinConfig(STATUS_LED_FNC,
				IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
				IOMUXC_SW_PAD_CTL_PAD_DSE(6)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
				IOMUXC_SW_PAD_CTL_PAD_SPEED(0b01)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
				IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
				IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
				IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
				IOMUXC_SW_PAD_CTL_PAD_PUS(0b00)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
				IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
			); 
			//IOMUXC_GPR->GPR26 = ( (IOMUXC_GPR->GPR26 &(~(1<<9U))) |IOMUXC_GPR_GPR26_GPIO_MUX1_GPIO_SEL(0x00U) );

			GPIO_PinInit(STATUS_LED_PORT, STATUS_LED_PIN, &OUT_GPIO_CONFIG);

	#endif
	
//pitTimerInit();			
			
	#if DC_DC_EN_10V_EN
 
 
			IOMUXC_SetPinMux(DC_DC_10V_EN_FNC, 0U); 

			IOMUXC_SetPinConfig(DC_DC_10V_EN_FNC,
				IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
				IOMUXC_SW_PAD_CTL_PAD_DSE(6)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
				IOMUXC_SW_PAD_CTL_PAD_SPEED(0b01)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
				IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
				IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
				IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
				IOMUXC_SW_PAD_CTL_PAD_PUS(0b00)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
				IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
			); 
			//IOMUXC_GPR->GPR26 = ( (IOMUXC_GPR->GPR26 &(~(1<<9U))) |IOMUXC_GPR_GPR26_GPIO_MUX1_GPIO_SEL(0x00U) );

			GPIO_PinInit(DC_DC_10V_EN_PORT, DC_DC_10V_EN_PIN, &OUT_GPIO_CONFIG);

	#endif
	
			#define PUSH_BUTTON_FUNC IOMUXC_GPIO_AD_B1_07_GPIO1_IO23
			#define PUSH_BUTTON_PORT GPIO1
			#define PUSH_BUTTON_PIN 23U
			
			OUT_GPIO_CONFIG.direction=kGPIO_DigitalInput;
			IOMUXC_SetPinMux(PUSH_BUTTON_FUNC, 0U); 

			IOMUXC_SetPinConfig(PUSH_BUTTON_FUNC,
				IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
				IOMUXC_SW_PAD_CTL_PAD_DSE(6)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
				IOMUXC_SW_PAD_CTL_PAD_SPEED(0b01)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
				IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
				IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
				IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
				IOMUXC_SW_PAD_CTL_PAD_PUS(0b01)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
				IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
			); 
			//IOMUXC_GPR->GPR26 = ( (IOMUXC_GPR->GPR26 &(~(1<<9U))) |IOMUXC_GPR_GPR26_GPIO_MUX1_GPIO_SEL(0x00U) );

			GPIO_PinInit(PUSH_BUTTON_PORT, PUSH_BUTTON_PIN, &OUT_GPIO_CONFIG);	
			
 
	#if DEBUG_EN
 
		debugUartdrv->Initialize(debugUartCallback);
		debugUartdrv->PowerControl(ARM_POWER_FULL);
		debugUartdrv->Control(ARM_USART_MODE_ASYNCHRONOUS |
											ARM_USART_DATA_BITS_8 |
											ARM_USART_PARITY_NONE |
											ARM_USART_STOP_BITS_1 |
											ARM_USART_FLOW_CONTROL_NONE, 57600U);
		debugUartdrv->Control (ARM_USART_CONTROL_TX, 1);
		debugUartdrv->Control (ARM_USART_CONTROL_RX, 1);
 
	#endif
 
 
	//qtimerInit();
	//qTimerDmaInit();
	//seperatorAcmpBldcInit();

	seperatorPwmBldcInit();
	//PWM_SetupForceSignal(SEPERATOR_BLDC_PWM_BASE_ADDR, SEPERATOR_BLDC_A_MODULE_INDEX,kPWM_PwmB,kPWM_UseExternal);
	//setSeperatorBldcSignalFoc(32767,32767,32767);
	//seperatorQtimerInit(0,400000,0);
	//seperatorSetSafeBemfTimer(true,400000);
	//initSepRpmCapture();
	//QTMR_5Second_Init();
	XbarInit();
//	pitTimerInit();
 	gptTimerInit();
	
}








