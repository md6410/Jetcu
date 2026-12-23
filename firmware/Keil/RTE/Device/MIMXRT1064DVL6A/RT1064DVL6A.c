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



#if EXTERNAL_EEPROM_EN 

	#if	  (EXTERNAL_EEPROM_I2C_INDEX==1) 
	static ARM_DRIVER_I2C* externalEepromdrv=&Driver_I2C1;
	#elif (EXTERNAL_EEPROM_I2C_INDEX==2) 
	static ARM_DRIVER_I2C* externalEepromdrv=&Driver_I2C2;
	#elif (EXTERNAL_EEPROM_I2C_INDEX==3)
	static ARM_DRIVER_I2C* externalEepromdrv=&Driver_I2C3;
	#elif (EXTERNAL_EEPROM_I2C_INDEX==4)
	static ARM_DRIVER_I2C* externalEepromdrv=&Driver_I2C4;
	#endif

#endif

#if CURRENT_SENSOR_ACS_EN 

	#if	  (CURRENT_SENSOR_ACS_I2C_INDEX==1)
	static ARM_DRIVER_I2C* currentSensorAcsdrv=&Driver_I2C1;
	#elif (CURRENT_SENSOR_ACS_I2C_INDEX==2)
	  ARM_DRIVER_I2C* currentSensorAcsdrv=&Driver_I2C2;
	#elif (CURRENT_SENSOR_ACS_I2C_INDEX==3)
	static ARM_DRIVER_I2C* currentSensorAcsdrv=&Driver_I2C3;
	#elif (CURRENT_SENSOR_ACS_I2C_INDEX==4)
	static ARM_DRIVER_I2C* currentSensorAcsdrv=&Driver_I2C4;
	#endif

#endif



#if IMU_SENSOR_EN 
	#if 	(IMU_SENSOR_SPI_INDEX==1)
	static ARM_DRIVER_SPI * imuSensordrv = &Driver_SPI1;	
	#elif (IMU_SENSOR_SPI_INDEX==2)
	static ARM_DRIVER_SPI * imuSensordrv = &Driver_SPI2;
	#elif (IMU_SENSOR_SPI_INDEX==3)
	static ARM_DRIVER_SPI * imuSensordrv = &Driver_SPI3;
	#elif (IMU_SENSOR_SPI_INDEX==4)
	static ARM_DRIVER_SPI * imuSensordrv = &Driver_SPI4;
	#endif
	extern void imuSensordrvSpiCallback(uint32_t event);
#endif


//**********************************************************************************
//* 														BOOOTLOADER VALS
//**********************************************************************************/
#if defined(XIP_BOOT_HEADER_ENABLE) && (XIP_BOOT_HEADER_ENABLE == 1)
#if defined(__CC_ARM) || defined(__ARMCC_VERSION) || defined(__GNUC__)
__attribute__((section(".boot_hdr.conf"), used))
#elif defined(__ICCARM__)
#pragma location = ".boot_hdr.conf"
#endif

const flexspi_nor_config_t qspiflash_config1 = {
    .memConfig =
        {
            .tag                  = FLEXSPI_CFG_BLK_TAG,
            .version              = FLEXSPI_CFG_BLK_VERSION,
            .readSampleClkSrc     = kFlexSPIReadSampleClk_LoopbackFromDqsPad,
            .csHoldTime           = 3u,
            .csSetupTime          = 3u,
            .controllerMiscOption = (1u << kFlexSpiMiscOffset_SafeConfigFreqEnable),
            .deviceType           = kFlexSpiDeviceType_SerialNOR,
            .sflashPadType        = kSerialFlash_4Pads,
            .serialClkFreq        = kFlexSpiSerialClk_120MHz,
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

#endif





//**********************************************************************************
//* 										LOW LEVEL BOARD CONFIGS FUNCTIONS
//**********************************************************************************/


//*********************** Configuration BOARD_BootClockRUN *************************
void BOARD_BootClockRUN(void){
const clock_arm_pll_config_t armPllConfig_BOARD_BootClockRUN =
{
.loopDivider = 100,                       /* PLL loop divider, Fout = Fin * 50 */
.src = 0,                                 /* Bypass clock source, 0 - OSC 24M, 1 - CLK1_P and CLK1_N */
};
const clock_sys_pll_config_t sysPllConfig_BOARD_BootClockRUN =
{
.loopDivider = 1,                         /* PLL loop divider, Fout = Fin * ( 20 + loopDivider*2 + numerator / denominator ) */
.numerator = 0,                           /* 30 bit numerator of fractional loop divider */
.denominator = 1,                         /* 30 bit denominator of fractional loop divider */
.src = 0,                                 /* Bypass clock source, 0 - OSC 24M, 1 - CLK1_P and CLK1_N */
};

#define BOARD_BOOTCLOCKRUN_CORE_CLOCK  600000000U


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
/* Setting the VDD_SOC to 1.275V. It is necessary to config AHB to 600Mhz. */
DCDC->REG3 = (DCDC->REG3 & (~DCDC_REG3_TRG_MASK)) | DCDC_REG3_TRG(0x13);
/* Waiting for DCDC_STS_DC_OK bit is asserted */
while (DCDC_REG0_STS_DC_OK_MASK != (DCDC_REG0_STS_DC_OK_MASK & DCDC->REG0))
{
}
/* Set AHB_PODF. */
CLOCK_SetDiv(kCLOCK_AhbDiv, 0);
/* Disable IPG clock gate. */
CLOCK_DisableClock(kCLOCK_Adc1);
CLOCK_DisableClock(kCLOCK_Adc2);
CLOCK_DisableClock(kCLOCK_Xbar1);
CLOCK_DisableClock(kCLOCK_Xbar2);
CLOCK_DisableClock(kCLOCK_Xbar3);
/* Set IPG_PODF. */
CLOCK_SetDiv(kCLOCK_IpgDiv, 3);
/* Set ARM_PODF. */
CLOCK_SetDiv(kCLOCK_ArmDiv, 1);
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
CLOCK_SetDiv(kCLOCK_Usdhc1Div, 1);
/* Set Usdhc1 clock source. */
CLOCK_SetMux(kCLOCK_Usdhc1Mux, 0);
/* Disable USDHC2 clock gate. */
CLOCK_DisableClock(kCLOCK_Usdhc2);
/* Set USDHC2_PODF. */
CLOCK_SetDiv(kCLOCK_Usdhc2Div, 1);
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
/* Disable Flexspi clock gate. */
CLOCK_DisableClock(kCLOCK_FlexSpi);
/* Set FLEXSPI_PODF. */
CLOCK_SetDiv(kCLOCK_FlexspiDiv, 1);
/* Set Flexspi clock source. */
CLOCK_SetMux(kCLOCK_FlexspiMux, 3);
/* In SDK projects, external flash (configured by FLEXSPI2) will be initialized by dcd.
* With this macro XIP_EXTERNAL_FLASH, usb1 pll (selected to be FLEXSPI2 clock source in SDK projects) will be left unchanged.
* Note: If another clock source is selected for FLEXSPI2, user may want to avoid changing that clock as well.*/
#if !(defined(XIP_EXTERNAL_FLASH) && (XIP_EXTERNAL_FLASH == 1))
/* Disable Flexspi2 clock gate. */
CLOCK_DisableClock(kCLOCK_FlexSpi2);
/* Set FLEXSPI2_PODF. */
CLOCK_SetDiv(kCLOCK_Flexspi2Div, 1);
/* Set Flexspi2 clock source. */
CLOCK_SetMux(kCLOCK_Flexspi2Mux, 1);
#endif
/* Disable CSI clock gate. */
CLOCK_DisableClock(kCLOCK_Csi);
/* Set CSI_PODF. */
CLOCK_SetDiv(kCLOCK_CsiDiv, 1);
/* Set Csi clock source. */
CLOCK_SetMux(kCLOCK_CsiMux, 0);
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
CLOCK_SetDiv(kCLOCK_Lpi2cDiv, 5);
/* Set Lpi2c clock source. */
CLOCK_SetMux(kCLOCK_Lpi2cMux, 0);
/* Disable CAN clock gate. */
CLOCK_DisableClock(kCLOCK_Can1);
CLOCK_DisableClock(kCLOCK_Can2);
CLOCK_DisableClock(kCLOCK_Can3);
CLOCK_DisableClock(kCLOCK_Can1S);
CLOCK_DisableClock(kCLOCK_Can2S);
CLOCK_DisableClock(kCLOCK_Can3S);
/* Set CAN_CLK_PODF. */
CLOCK_SetDiv(kCLOCK_CanDiv, 1);
/* Set Can clock source. */
CLOCK_SetMux(kCLOCK_CanMux, 2);
/* Disable USART clock gate. */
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
/* Disable LCDIF clock gate. */
CLOCK_DisableClock(kCLOCK_LcdPixel);
/* Set LCDIF_PRED. */
CLOCK_SetDiv(kCLOCK_LcdifPreDiv, 1);
/* Set LCDIF_CLK_PODF. */
CLOCK_SetDiv(kCLOCK_LcdifDiv, 3);
/* Set Lcdif pre clock source. */
CLOCK_SetMux(kCLOCK_LcdifPreMux, 5);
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
/* Disable Flexio2 clock gate. */
CLOCK_DisableClock(kCLOCK_Flexio2);
/* Set FLEXIO2_CLK_PRED. */
CLOCK_SetDiv(kCLOCK_Flexio2PreDiv, 1);
/* Set FLEXIO2_CLK_PODF. */
CLOCK_SetDiv(kCLOCK_Flexio2Div, 7);
/* Set Flexio2 clock source. */
CLOCK_SetMux(kCLOCK_Flexio2Mux, 3);
/* Set Pll3 sw clock source. */
CLOCK_SetMux(kCLOCK_Pll3SwMux, 0);
/* Init ARM PLL. */
CLOCK_InitArmPll(&armPllConfig_BOARD_BootClockRUN);
/* In SDK projects, SDRAM (configured by SEMC) will be initialized in either debug script or dcd.
* With this macro SKIP_SYSCLK_INIT, system pll (selected to be SEMC source clock in SDK projects) will be left unchanged.
* Note: If another clock source is selected for SEMC, user may want to avoid changing that clock as well.*/
#ifndef SKIP_SYSCLK_INIT
#if defined(XIP_BOOT_HEADER_DCD_ENABLE) && (XIP_BOOT_HEADER_DCD_ENABLE == 1)
#warning "SKIP_SYSCLK_INIT should be defined to keep system pll (selected to be SEMC source clock in SDK projects) unchanged."
#endif
/* Init System PLL. */
CLOCK_InitSysPll(&sysPllConfig_BOARD_BootClockRUN);
/* Init System pfd0. */
CLOCK_InitSysPfd(kCLOCK_Pfd0, 27);
/* Init System pfd1. */
CLOCK_InitSysPfd(kCLOCK_Pfd1, 16);
/* Init System pfd2. */
CLOCK_InitSysPfd(kCLOCK_Pfd2, 24);
/* Init System pfd3. */
CLOCK_InitSysPfd(kCLOCK_Pfd3, 16);
#endif
/* In SDK projects, external flash (configured by FLEXSPI2) will be initialized by dcd.
* With this macro XIP_EXTERNAL_FLASH, usb1 pll (selected to be FLEXSPI2 clock source in SDK projects) will be left unchanged.
* Note: If another clock source is selected for FLEXSPI2, user may want to avoid changing that clock as well.*/
#if !(defined(XIP_EXTERNAL_FLASH) && (XIP_EXTERNAL_FLASH == 1))
/* Init Usb1 PLL. */
CLOCK_InitUsb1Pll(&usb1PllConfig_BOARD_BootClockRUN);
/* Init Usb1 pfd0. */
CLOCK_InitUsb1Pfd(kCLOCK_Pfd0, 33); 
/* Init Usb1 pfd1. */
CLOCK_InitUsb1Pfd(kCLOCK_Pfd1, 16);
/* Init Usb1 pfd2. */
CLOCK_InitUsb1Pfd(kCLOCK_Pfd2, 17);
/* Init Usb1 pfd3. */
CLOCK_InitUsb1Pfd(kCLOCK_Pfd3, 19);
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
/* Init Video PLL. */
uint32_t pllVideo;
/* Disable Video PLL output before initial Video PLL. */
CCM_ANALOG->PLL_VIDEO &= ~CCM_ANALOG_PLL_VIDEO_ENABLE_MASK;
/* Bypass PLL first */
CCM_ANALOG->PLL_VIDEO = (CCM_ANALOG->PLL_VIDEO & (~CCM_ANALOG_PLL_VIDEO_BYPASS_CLK_SRC_MASK)) |
										CCM_ANALOG_PLL_VIDEO_BYPASS_MASK | CCM_ANALOG_PLL_VIDEO_BYPASS_CLK_SRC(0);
CCM_ANALOG->PLL_VIDEO_NUM = CCM_ANALOG_PLL_VIDEO_NUM_A(0);
CCM_ANALOG->PLL_VIDEO_DENOM = CCM_ANALOG_PLL_VIDEO_DENOM_B(1);
pllVideo = (CCM_ANALOG->PLL_VIDEO & (~(CCM_ANALOG_PLL_VIDEO_DIV_SELECT_MASK | CCM_ANALOG_PLL_VIDEO_POWERDOWN_MASK))) |
			 CCM_ANALOG_PLL_VIDEO_ENABLE_MASK |CCM_ANALOG_PLL_VIDEO_DIV_SELECT(31);
pllVideo |= CCM_ANALOG_PLL_VIDEO_POST_DIV_SELECT(1);
CCM_ANALOG->MISC2 = (CCM_ANALOG->MISC2 & (~CCM_ANALOG_MISC2_VIDEO_DIV_MASK)) | CCM_ANALOG_MISC2_VIDEO_DIV(3);
CCM_ANALOG->PLL_VIDEO = pllVideo;
while ((CCM_ANALOG->PLL_VIDEO & CCM_ANALOG_PLL_VIDEO_LOCK_MASK) == 0)
{
}
/* Disable bypass for Video PLL. */
CLOCK_SetPllBypass(CCM_ANALOG, kCLOCK_PllVideo, 0);
/* DeInit Enet PLL. */
CLOCK_DeinitEnetPll();
/* Bypass Enet PLL. */
CLOCK_SetPllBypass(CCM_ANALOG, kCLOCK_PllEnet, 1);
/* Set Enet output divider. */
CCM_ANALOG->PLL_ENET = (CCM_ANALOG->PLL_ENET & (~CCM_ANALOG_PLL_ENET_DIV_SELECT_MASK)) | CCM_ANALOG_PLL_ENET_DIV_SELECT(1);
/* Enable Enet output. */
CCM_ANALOG->PLL_ENET |= CCM_ANALOG_PLL_ENET_ENABLE_MASK;
/* Set Enet2 output divider. */
CCM_ANALOG->PLL_ENET = (CCM_ANALOG->PLL_ENET & (~CCM_ANALOG_PLL_ENET_ENET2_DIV_SELECT_MASK)) | CCM_ANALOG_PLL_ENET_ENET2_DIV_SELECT(0);
/* Enable Enet2 output. */
CCM_ANALOG->PLL_ENET |= CCM_ANALOG_PLL_ENET_ENET2_REF_EN_MASK;
/* Enable Enet25M output. */
CCM_ANALOG->PLL_ENET |= CCM_ANALOG_PLL_ENET_ENET_25M_REF_EN_MASK;
/* DeInit Usb2 PLL. */
CLOCK_DeinitUsb2Pll();
/* Bypass Usb2 PLL. */
CLOCK_SetPllBypass(CCM_ANALOG, kCLOCK_PllUsb2, 1);
/* Enable Usb2 PLL output. */
CCM_ANALOG->PLL_USB2 |= CCM_ANALOG_PLL_USB2_ENABLE_MASK;
/* Set preperiph clock source. */
CLOCK_SetMux(kCLOCK_PrePeriphMux, 3);
/* Set periph clock source. */
CLOCK_SetMux(kCLOCK_PeriphMux, 0);
/* Set periph clock2 clock source. */
CLOCK_SetMux(kCLOCK_PeriphClk2Mux, 0);
/* Set per clock source. */
CLOCK_SetMux(kCLOCK_PerclkMux, 0);
/* Set lvds1 clock source. */
CCM_ANALOG->MISC1 = (CCM_ANALOG->MISC1 & (~CCM_ANALOG_MISC1_LVDS1_CLK_SEL_MASK)) | CCM_ANALOG_MISC1_LVDS1_CLK_SEL(0);
/* Set clock out1 divider. */
CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO1_DIV_MASK)) | CCM_CCOSR_CLKO1_DIV(0);
/* Set clock out1 source. */
CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO1_SEL_MASK)) | CCM_CCOSR_CLKO1_SEL(1);
/* Set clock out2 divider. */
CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO2_DIV_MASK)) | CCM_CCOSR_CLKO2_DIV(0);
/* Set clock out2 source. */
CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO2_SEL_MASK)) | CCM_CCOSR_CLKO2_SEL(18);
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
IOMUXC_GPR->GPR1 &= ~IOMUXC_GPR_GPR1_ENET1_TX_CLK_DIR_MASK;
/* Set ENET2 Ref clock source. */
IOMUXC_GPR->GPR1 &= ~IOMUXC_GPR_GPR1_ENET2_TX_CLK_DIR_MASK;
/* Set GPT1 High frequency reference clock source. */
IOMUXC_GPR->GPR5 &= ~IOMUXC_GPR_GPR5_VREF_1M_CLK_GPT1_MASK;
/* Set GPT2 High frequency reference clock source. */
IOMUXC_GPR->GPR5 &= ~IOMUXC_GPR_GPR5_VREF_1M_CLK_GPT2_MASK;
/* Set SystemCoreClock variable. */
SystemCoreClock = BOARD_BOOTCLOCKRUN_CORE_CLOCK;
}
void BOARD_BootClockRUN_528M(void){
	/* TEXT BELOW IS USED AS SETTING FOR TOOLS *************************************
!!Configuration
name: BOARD_BootClockRUN_528M
outputs:
- {id: AHB_CLK_ROOT.outFreq, value: 528 MHz}
- {id: CAN_CLK_ROOT.outFreq, value: 40 MHz}
- {id: CKIL_SYNC_CLK_ROOT.outFreq, value: 32.768 kHz}
- {id: CLK_1M.outFreq, value: 1 MHz}
- {id: CLK_24M.outFreq, value: 24 MHz}
- {id: CSI_CLK_ROOT.outFreq, value: 12 MHz}
- {id: ENET2_125M_CLK.outFreq, value: 1.2 MHz}
- {id: ENET_125M_CLK.outFreq, value: 2.4 MHz}
- {id: ENET_25M_REF_CLK.outFreq, value: 1.2 MHz}
- {id: FLEXIO1_CLK_ROOT.outFreq, value: 30 MHz}
- {id: FLEXIO2_CLK_ROOT.outFreq, value: 30 MHz}
- {id: FLEXSPI2_CLK_ROOT.outFreq, value: 1440/11 MHz}
- {id: FLEXSPI_CLK_ROOT.outFreq, value: 1440/11 MHz}
- {id: GPT1_ipg_clk_highfreq.outFreq, value: 66 MHz}
- {id: GPT2_ipg_clk_highfreq.outFreq, value: 66 MHz}
- {id: IPG_CLK_ROOT.outFreq, value: 132 MHz}
- {id: LCDIF_CLK_ROOT.outFreq, value: 67.5 MHz}
- {id: LPI2C_CLK_ROOT.outFreq, value: 60 MHz}
- {id: LPSPI_CLK_ROOT.outFreq, value: 105.6 MHz}
- {id: LVDS1_CLK.outFreq, value: 1.2 GHz}
- {id: MQS_MCLK.outFreq, value: 1080/17 MHz}
- {id: PERCLK_CLK_ROOT.outFreq, value: 66 MHz}
- {id: PLL7_MAIN_CLK.outFreq, value: 24 MHz}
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
- {id: SEMC_CLK_ROOT.outFreq, value: 66 MHz}
- {id: SPDIF0_CLK_ROOT.outFreq, value: 30 MHz}
- {id: TRACE_CLK_ROOT.outFreq, value: 132 MHz}
- {id: UART_CLK_ROOT.outFreq, value: 80 MHz}
- {id: USDHC1_CLK_ROOT.outFreq, value: 198 MHz}
- {id: USDHC2_CLK_ROOT.outFreq, value: 198 MHz}
settings:
- {id: CCM.AHB_PODF.scale, value: '1', locked: true}
- {id: CCM.ARM_PODF.scale, value: '2', locked: true}
- {id: CCM.FLEXSPI2_PODF.scale, value: '2', locked: true}
- {id: CCM.FLEXSPI2_SEL.sel, value: CCM_ANALOG.PLL3_PFD0_CLK}
- {id: CCM.FLEXSPI_PODF.scale, value: '2', locked: true}
- {id: CCM.FLEXSPI_SEL.sel, value: CCM_ANALOG.PLL3_PFD0_CLK}
- {id: CCM.LCDIF_PODF.scale, value: '4', locked: true}
- {id: CCM.LCDIF_PRED.scale, value: '2', locked: true}
- {id: CCM.LPSPI_PODF.scale, value: '5', locked: true}
- {id: CCM.PERCLK_PODF.scale, value: '2', locked: true}
- {id: CCM.PRE_PERIPH_CLK_SEL.sel, value: CCM_ANALOG.PLL2_MAIN_CLK}
- {id: CCM.SEMC_PODF.scale, value: '8'}
- {id: CCM.TRACE_CLK_SEL.sel, value: CCM_ANALOG.PLL2_MAIN_CLK}
- {id: CCM.TRACE_PODF.scale, value: '4', locked: true}
- {id: CCM_ANALOG.PLL1_BYPASS.sel, value: CCM_ANALOG.PLL1}
- {id: CCM_ANALOG.PLL1_PREDIV.scale, value: '1', locked: true}
- {id: CCM_ANALOG.PLL1_VDIV.scale, value: '50', locked: true}
- {id: CCM_ANALOG.PLL2.denom, value: '1', locked: true}
- {id: CCM_ANALOG.PLL2.num, value: '0', locked: true}
- {id: CCM_ANALOG.PLL2_BYPASS.sel, value: CCM_ANALOG.PLL2_OUT_CLK}
- {id: CCM_ANALOG.PLL2_PFD0_BYPASS.sel, value: CCM_ANALOG.PLL2_PFD0}
- {id: CCM_ANALOG.PLL2_PFD1_BYPASS.sel, value: CCM_ANALOG.PLL2_PFD1}
- {id: CCM_ANALOG.PLL2_PFD2_BYPASS.sel, value: CCM_ANALOG.PLL2_PFD2}
- {id: CCM_ANALOG.PLL2_PFD3_BYPASS.sel, value: CCM_ANALOG.PLL2_PFD3}
- {id: CCM_ANALOG.PLL3_BYPASS.sel, value: CCM_ANALOG.PLL3}
- {id: CCM_ANALOG.PLL3_PFD0_BYPASS.sel, value: CCM_ANALOG.PLL3_PFD0}
- {id: CCM_ANALOG.PLL3_PFD0_DIV.scale, value: '33', locked: true}
- {id: CCM_ANALOG.PLL3_PFD0_MUL.scale, value: '18', locked: true}
- {id: CCM_ANALOG.PLL3_PFD1_BYPASS.sel, value: CCM_ANALOG.PLL3_PFD1}
- {id: CCM_ANALOG.PLL3_PFD1_DIV.scale, value: '16', locked: true}
- {id: CCM_ANALOG.PLL3_PFD1_MUL.scale, value: '18', locked: true}
- {id: CCM_ANALOG.PLL3_PFD2_BYPASS.sel, value: CCM_ANALOG.PLL3_PFD2}
- {id: CCM_ANALOG.PLL3_PFD3_BYPASS.sel, value: CCM_ANALOG.PLL3_PFD3}
- {id: CCM_ANALOG.PLL4.denom, value: '50'}
- {id: CCM_ANALOG.PLL4.div, value: '47'}
- {id: CCM_ANALOG.PLL5.denom, value: '1'}
- {id: CCM_ANALOG.PLL5.div, value: '31', locked: true}
- {id: CCM_ANALOG.PLL5.num, value: '0'}
- {id: CCM_ANALOG.PLL5_BYPASS.sel, value: CCM_ANALOG.PLL5_POST_DIV}
- {id: CCM_ANALOG.PLL5_POST_DIV.scale, value: '2', locked: true}
- {id: CCM_ANALOG.VIDEO_DIV.scale, value: '4', locked: true}
- {id: CCM_ANALOG_PLL_ENET_POWERDOWN_CFG, value: 'Yes'}
- {id: CCM_ANALOG_PLL_USB1_POWER_CFG, value: 'Yes'}
- {id: CCM_ANALOG_PLL_VIDEO_POWERDOWN_CFG, value: 'No'}
sources:
- {id: XTALOSC24M.RTC_OSC.outFreq, value: 32.768 kHz, enabled: true}
 * BE CAREFUL MODIFYING THIS COMMENT - IT IS YAML SETTINGS FOR TOOLS **********/

	/*******************************************************************************
	* Variables for BOARD_BootClockRUN_528M configuration
	******************************************************************************/
	#define BOARD_BOOTCLOCKRUN_528M_CORE_CLOCK        528000000U  /*!< Core clock frequency: 528000000Hz */

	const clock_arm_pll_config_t armPllConfig_BOARD_BootClockRUN_528M =
		{
				.loopDivider = 100,                       /* PLL loop divider, Fout = Fin * 50 */
				.src = 0,                                 /* Bypass clock source, 0 - OSC 24M, 1 - CLK1_P and CLK1_N */
		};
	const clock_sys_pll_config_t sysPllConfig_BOARD_BootClockRUN_528M =
		{
				.loopDivider = 1,                         /* PLL loop divider, Fout = Fin * ( 20 + loopDivider*2 + numerator / denominator ) */
				.numerator = 0,                           /* 30 bit numerator of fractional loop divider */
				.denominator = 1,                         /* 30 bit denominator of fractional loop divider */
				.src = 0,                                 /* Bypass clock source, 0 - OSC 24M, 1 - CLK1_P and CLK1_N */
		};
	const clock_usb_pll_config_t usb1PllConfig_BOARD_BootClockRUN_528M =
		{
				.loopDivider = 0,                         /* PLL loop divider, Fout = Fin * 20 */
				.src = 0,                                 /* Bypass clock source, 0 - OSC 24M, 1 - CLK1_P and CLK1_N */
		};
	const clock_video_pll_config_t videoPllConfig_BOARD_BootClockRUN_528M =
		{
				.loopDivider = 31,                        /* PLL loop divider, Fout = Fin * ( loopDivider + numerator / denominator ) */
				.postDivider = 8,                         /* Divider after PLL */
				.numerator = 0,                           /* 30 bit numerator of fractional loop divider, Fout = Fin * ( loopDivider + numerator / denominator ) */
				.denominator = 1,                         /* 30 bit denominator of fractional loop divider, Fout = Fin * ( loopDivider + numerator / denominator ) */
				.src = 0,                                 /* Bypass clock source, 0 - OSC 24M, 1 - CLK1_P and CLK1_N */
		};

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
    CLOCK_DisableClock(kCLOCK_Xbar3);
    /* Set IPG_PODF. */
    CLOCK_SetDiv(kCLOCK_IpgDiv, 3);
    /* Set ARM_PODF. */
    CLOCK_SetDiv(kCLOCK_ArmDiv, 1);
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
    CLOCK_SetDiv(kCLOCK_Usdhc1Div, 1);
    /* Set Usdhc1 clock source. */
    CLOCK_SetMux(kCLOCK_Usdhc1Mux, 0);
    /* Disable USDHC2 clock gate. */
    CLOCK_DisableClock(kCLOCK_Usdhc2);
    /* Set USDHC2_PODF. */
    CLOCK_SetDiv(kCLOCK_Usdhc2Div, 1);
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
    /* Disable Flexspi clock gate. */
    CLOCK_DisableClock(kCLOCK_FlexSpi);
    /* Set FLEXSPI_PODF. */
    CLOCK_SetDiv(kCLOCK_FlexspiDiv, 1);
    /* Set Flexspi clock source. */
    CLOCK_SetMux(kCLOCK_FlexspiMux, 3);
    /* In SDK projects, external flash (configured by FLEXSPI2) will be initialized by dcd.
     * With this macro XIP_EXTERNAL_FLASH, usb1 pll (selected to be FLEXSPI2 clock source in SDK projects) will be left unchanged.
     * Note: If another clock source is selected for FLEXSPI2, user may want to avoid changing that clock as well.*/
#if !(defined(XIP_EXTERNAL_FLASH) && (XIP_EXTERNAL_FLASH == 1))
    /* Disable Flexspi2 clock gate. */
    CLOCK_DisableClock(kCLOCK_FlexSpi2);
    /* Set FLEXSPI2_PODF. */
    CLOCK_SetDiv(kCLOCK_Flexspi2Div, 1);
    /* Set Flexspi2 clock source. */
    CLOCK_SetMux(kCLOCK_Flexspi2Mux, 1);
#endif
    /* Disable CSI clock gate. */
    CLOCK_DisableClock(kCLOCK_Csi);
    /* Set CSI_PODF. */
    CLOCK_SetDiv(kCLOCK_CsiDiv, 1);
    /* Set Csi clock source. */
    CLOCK_SetMux(kCLOCK_CsiMux, 0);
    /* Disable LPSPI clock gate. */
    CLOCK_DisableClock(kCLOCK_Lpspi1);
    CLOCK_DisableClock(kCLOCK_Lpspi2);
    CLOCK_DisableClock(kCLOCK_Lpspi3);
    CLOCK_DisableClock(kCLOCK_Lpspi4);
    /* Set LPSPI_PODF. */
    CLOCK_SetDiv(kCLOCK_LpspiDiv, 8);
    /* Set Lpspi clock source. */
    CLOCK_SetMux(kCLOCK_LpspiMux, 1);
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
    CLOCK_SetDiv(kCLOCK_Lpi2cDiv, 5);
    /* Set Lpi2c clock source. */
    CLOCK_SetMux(kCLOCK_Lpi2cMux, 0);
    /* Disable CAN clock gate. */
    CLOCK_DisableClock(kCLOCK_Can1);
    CLOCK_DisableClock(kCLOCK_Can2);
    CLOCK_DisableClock(kCLOCK_Can3);
    CLOCK_DisableClock(kCLOCK_Can1S);
    CLOCK_DisableClock(kCLOCK_Can2S);
    CLOCK_DisableClock(kCLOCK_Can3S);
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
    /* Disable LCDIF clock gate. */
    CLOCK_DisableClock(kCLOCK_LcdPixel);
    /* Set LCDIF_PRED. */
    CLOCK_SetDiv(kCLOCK_LcdifPreDiv, 1);
    /* Set LCDIF_CLK_PODF. */
    CLOCK_SetDiv(kCLOCK_LcdifDiv, 3);
    /* Set Lcdif pre clock source. */
    CLOCK_SetMux(kCLOCK_LcdifPreMux, 5);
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
    /* Disable Flexio2 clock gate. */
    CLOCK_DisableClock(kCLOCK_Flexio2);
    /* Set FLEXIO2_CLK_PRED. */
    CLOCK_SetDiv(kCLOCK_Flexio2PreDiv, 1);
    /* Set FLEXIO2_CLK_PODF. */
    CLOCK_SetDiv(kCLOCK_Flexio2Div, 7);
    /* Set Flexio2 clock source. */
    CLOCK_SetMux(kCLOCK_Flexio2Mux, 3);
    /* Set Pll3 sw clock source. */
    CLOCK_SetMux(kCLOCK_Pll3SwMux, 0);
    /* Init ARM PLL. */
    CLOCK_InitArmPll(&armPllConfig_BOARD_BootClockRUN_528M);
    /* In SDK projects, SDRAM (configured by SEMC) will be initialized in either debug script or dcd.
     * With this macro SKIP_SYSCLK_INIT, system pll (selected to be SEMC source clock in SDK projects) will be left unchanged.
     * Note: If another clock source is selected for SEMC, user may want to avoid changing that clock as well.*/
#ifndef SKIP_SYSCLK_INIT
#if defined(XIP_BOOT_HEADER_DCD_ENABLE) && (XIP_BOOT_HEADER_DCD_ENABLE == 1)
    #warning "SKIP_SYSCLK_INIT should be defined to keep system pll (selected to be SEMC source clock in SDK projects) unchanged."
#endif
    /* Init System PLL. */
    CLOCK_InitSysPll(&sysPllConfig_BOARD_BootClockRUN_528M);
    /* Init System pfd0. */
    CLOCK_InitSysPfd(kCLOCK_Pfd0, 27);
    /* Init System pfd1. */
    CLOCK_InitSysPfd(kCLOCK_Pfd1, 16);
    /* Init System pfd2. */
    CLOCK_InitSysPfd(kCLOCK_Pfd2, 24);
    /* Init System pfd3. */
    CLOCK_InitSysPfd(kCLOCK_Pfd3, 16);
#endif
    /* In SDK projects, external flash (configured by FLEXSPI2) will be initialized by dcd.
     * With this macro XIP_EXTERNAL_FLASH, usb1 pll (selected to be FLEXSPI2 clock source in SDK projects) will be left unchanged.
     * Note: If another clock source is selected for FLEXSPI2, user may want to avoid changing that clock as well.*/
#if !(defined(XIP_EXTERNAL_FLASH) && (XIP_EXTERNAL_FLASH == 1))
    /* Init Usb1 PLL. */
    CLOCK_InitUsb1Pll(&usb1PllConfig_BOARD_BootClockRUN_528M);
    /* Init Usb1 pfd0. */
    CLOCK_InitUsb1Pfd(kCLOCK_Pfd0, 33);
    /* Init Usb1 pfd1. */
    CLOCK_InitUsb1Pfd(kCLOCK_Pfd1, 16);
    /* Init Usb1 pfd2. */
    CLOCK_InitUsb1Pfd(kCLOCK_Pfd2, 17);
    /* Init Usb1 pfd3. */
    CLOCK_InitUsb1Pfd(kCLOCK_Pfd3, 19);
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
    /* Init Video PLL. */
    uint32_t pllVideo;
    /* Disable Video PLL output before initial Video PLL. */
    CCM_ANALOG->PLL_VIDEO &= ~CCM_ANALOG_PLL_VIDEO_ENABLE_MASK;
    /* Bypass PLL first */
    CCM_ANALOG->PLL_VIDEO = (CCM_ANALOG->PLL_VIDEO & (~CCM_ANALOG_PLL_VIDEO_BYPASS_CLK_SRC_MASK)) |
                            CCM_ANALOG_PLL_VIDEO_BYPASS_MASK | CCM_ANALOG_PLL_VIDEO_BYPASS_CLK_SRC(0);
    CCM_ANALOG->PLL_VIDEO_NUM = CCM_ANALOG_PLL_VIDEO_NUM_A(0);
    CCM_ANALOG->PLL_VIDEO_DENOM = CCM_ANALOG_PLL_VIDEO_DENOM_B(1);
    pllVideo = (CCM_ANALOG->PLL_VIDEO & (~(CCM_ANALOG_PLL_VIDEO_DIV_SELECT_MASK | CCM_ANALOG_PLL_VIDEO_POWERDOWN_MASK))) |
               CCM_ANALOG_PLL_VIDEO_ENABLE_MASK |CCM_ANALOG_PLL_VIDEO_DIV_SELECT(31);
    pllVideo |= CCM_ANALOG_PLL_VIDEO_POST_DIV_SELECT(1);
    CCM_ANALOG->MISC2 = (CCM_ANALOG->MISC2 & (~CCM_ANALOG_MISC2_VIDEO_DIV_MASK)) | CCM_ANALOG_MISC2_VIDEO_DIV(3);
    CCM_ANALOG->PLL_VIDEO = pllVideo;
    while ((CCM_ANALOG->PLL_VIDEO & CCM_ANALOG_PLL_VIDEO_LOCK_MASK) == 0)
    {
    }
    /* Disable bypass for Video PLL. */
    CLOCK_SetPllBypass(CCM_ANALOG, kCLOCK_PllVideo, 0);
    /* DeInit Enet PLL. */
    CLOCK_DeinitEnetPll();
    /* Bypass Enet PLL. */
    CLOCK_SetPllBypass(CCM_ANALOG, kCLOCK_PllEnet, 1);
    /* Set Enet output divider. */
    CCM_ANALOG->PLL_ENET = (CCM_ANALOG->PLL_ENET & (~CCM_ANALOG_PLL_ENET_DIV_SELECT_MASK)) | CCM_ANALOG_PLL_ENET_DIV_SELECT(1);
    /* Enable Enet output. */
    CCM_ANALOG->PLL_ENET |= CCM_ANALOG_PLL_ENET_ENABLE_MASK;
    /* Set Enet2 output divider. */
    CCM_ANALOG->PLL_ENET = (CCM_ANALOG->PLL_ENET & (~CCM_ANALOG_PLL_ENET_ENET2_DIV_SELECT_MASK)) | CCM_ANALOG_PLL_ENET_ENET2_DIV_SELECT(0);
    /* Enable Enet2 output. */
    CCM_ANALOG->PLL_ENET |= CCM_ANALOG_PLL_ENET_ENET2_REF_EN_MASK;
    /* Enable Enet25M output. */
    CCM_ANALOG->PLL_ENET |= CCM_ANALOG_PLL_ENET_ENET_25M_REF_EN_MASK;
    /* DeInit Usb2 PLL. */
    CLOCK_DeinitUsb2Pll();
    /* Bypass Usb2 PLL. */
    CLOCK_SetPllBypass(CCM_ANALOG, kCLOCK_PllUsb2, 1);
    /* Enable Usb2 PLL output. */
    CCM_ANALOG->PLL_USB2 |= CCM_ANALOG_PLL_USB2_ENABLE_MASK;
    /* Set preperiph clock source. */
    CLOCK_SetMux(kCLOCK_PrePeriphMux, 0);
    /* Set periph clock source. */
    CLOCK_SetMux(kCLOCK_PeriphMux, 0);
    /* Set periph clock2 clock source. */
    CLOCK_SetMux(kCLOCK_PeriphClk2Mux, 0);
    /* Set per clock source. */
    CLOCK_SetMux(kCLOCK_PerclkMux, 0);
    /* Set lvds1 clock source. */
    CCM_ANALOG->MISC1 = (CCM_ANALOG->MISC1 & (~CCM_ANALOG_MISC1_LVDS1_CLK_SEL_MASK)) | CCM_ANALOG_MISC1_LVDS1_CLK_SEL(0);
    /* Set clock out1 divider. */
    CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO1_DIV_MASK)) | CCM_CCOSR_CLKO1_DIV(0);
    /* Set clock out1 source. */
    CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO1_SEL_MASK)) | CCM_CCOSR_CLKO1_SEL(1);
    /* Set clock out2 divider. */
    CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO2_DIV_MASK)) | CCM_CCOSR_CLKO2_DIV(0);
    /* Set clock out2 source. */
    CCM->CCOSR = (CCM->CCOSR & (~CCM_CCOSR_CLKO2_SEL_MASK)) | CCM_CCOSR_CLKO2_SEL(18);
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
    IOMUXC_GPR->GPR1 &= ~IOMUXC_GPR_GPR1_ENET1_TX_CLK_DIR_MASK;
    /* Set ENET2 Ref clock source. */
    IOMUXC_GPR->GPR1 &= ~IOMUXC_GPR_GPR1_ENET2_TX_CLK_DIR_MASK;
    /* Set GPT1 High frequency reference clock source. */
    IOMUXC_GPR->GPR5 &= ~IOMUXC_GPR_GPR5_VREF_1M_CLK_GPT1_MASK;
    /* Set GPT2 High frequency reference clock source. */
    IOMUXC_GPR->GPR5 &= ~IOMUXC_GPR_GPR5_VREF_1M_CLK_GPT2_MASK;
    /* Set SystemCoreClock variable. */
    SystemCoreClock = BOARD_BOOTCLOCKRUN_528M_CORE_CLOCK;
}

 

//*****************************MPU CONFIGS FUNCTIONS********************************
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
MPU->RBAR = ARM_MPU_RBAR(3, 0x70000000U);
MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_RO, 0, 0, 1, 1, 0, ARM_MPU_REGION_SIZE_4MB);
#endif

/* Region 4 setting: Memory with Device type, not shareable, non-cacheable. */
MPU->RBAR = ARM_MPU_RBAR(4, 0x00000000U);
MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 2, 0, 0, 0, 0, ARM_MPU_REGION_SIZE_1GB);

/* Region 5 setting: Memory with Normal type, not shareable, outer/inner write back */
MPU->RBAR = ARM_MPU_RBAR(5, 0x00000000U);
MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 0, 0, 1, 1, 0, ARM_MPU_REGION_SIZE_128KB);

/* Region 6 setting: Memory with Normal type, not shareable, outer/inner write back */
MPU->RBAR = ARM_MPU_RBAR(6, 0x20000000U);
MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 0, 0, 1, 1, 0, ARM_MPU_REGION_SIZE_128KB);

/* Region 7 setting: Memory with Normal type, not shareable, outer/inner write back */
MPU->RBAR = ARM_MPU_RBAR(7, 0x20200000U);
MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 0, 0, 1, 1, 0, ARM_MPU_REGION_SIZE_512KB);

/* Region 8 setting: Memory with Normal type, not shareable, outer/inner write back */
MPU->RBAR = ARM_MPU_RBAR(8, 0x20280000U);
MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 0, 0, 1, 1, 0, ARM_MPU_REGION_SIZE_256KB);

/* Region 9 setting: Memory with Normal type, not shareable, outer/inner write back */
MPU->RBAR = ARM_MPU_RBAR(9, 0x80000000U);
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

/* Region 10 setting: Memory with Normal type, not shareable, non-cacheable */
MPU->RBAR = ARM_MPU_RBAR(10, nonCacheStart);
MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 1, 0, 0, 0, 0, i - 1);
}

/* Region 11 setting: Memory with Device type, not shareable, non-cacheable */
MPU->RBAR = ARM_MPU_RBAR(11, 0x40000000);
MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 2, 0, 0, 0, 0, ARM_MPU_REGION_SIZE_4MB);

/* Region 12 setting: Memory with Device type, not shareable, non-cacheable */
MPU->RBAR = ARM_MPU_RBAR(12, 0x42000000);
MPU->RASR = ARM_MPU_RASR(0, ARM_MPU_AP_FULL, 2, 0, 0, 0, 0, ARM_MPU_REGION_SIZE_1MB);

/* Enable MPU */
ARM_MPU_Enable(MPU_CTRL_PRIVDEFENA_Msk);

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
//*****************************LPI2C CONFIGS FUNCTIONS******************************
void LPI2C1_InitPins(void){

IOMUXC_SetPinMux(RTE_I2C1_SCL_FUNC, 1U); 
IOMUXC_SetPinMux(RTE_I2C1_SDA_FUNC, 1U); 

IOMUXC_SetPinConfig(RTE_I2C1_SCL_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b1)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(0)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b11)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
); 

IOMUXC_SetPinConfig(RTE_I2C1_SDA_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b1)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(0)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b11)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
); 



}
void LPI2C1_DeinitPins(void){

}
uint32_t LPI2C1_GetFreq(void){
//Based On userManual section 14.4 usb 480 / static (8) - >
 
//now we have 480/8 =60mhz frequency 
	uint32_t freq=0;
	CLOCK_EnableClock(kCLOCK_Lpi2c1);
	freq = CLOCK_GetPllFreq(kCLOCK_PllUsb1) / (CLOCK_GetDiv(kCLOCK_Lpi2cDiv) + 1U);
	return freq;
}

void LPI2C2_InitPins(void){

IOMUXC_SetPinMux(RTE_I2C2_SCL_FUNC, 1U); 
IOMUXC_SetPinMux(RTE_I2C2_SDA_FUNC, 1U); 

IOMUXC_SetPinConfig(RTE_I2C2_SCL_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b1)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(0)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b11)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
); 


IOMUXC_SetPinConfig(RTE_I2C2_SDA_FUNC,
IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b1)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(0)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b11)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
); 
 
	
}
void LPI2C2_DeinitPins(void){

}
uint32_t LPI2C2_GetFreq(void){ 
//Based On userManual section 14.4 usb 480 / static (8) - >
 
//now we have 480/8 =60mhz frequency 
	uint32_t freq=0;
	CLOCK_EnableClock(kCLOCK_Lpi2c2);
	freq = CLOCK_GetPllFreq(kCLOCK_PllUsb1) / (CLOCK_GetDiv(kCLOCK_Lpi2cDiv) + 1U);
	return freq;
}


//*****************************LPSPI CONFIGS FUNCTIONS******************************
void SPI1_InitPins(void){


IOMUXC_SetPinMux(IOMUXC_GPIO_SD_B0_00_LPSPI1_SCK, 0U); 
IOMUXC_SetPinMux(IOMUXC_GPIO_SD_B0_01_LPSPI1_PCS0, 0U); 
IOMUXC_SetPinMux(IOMUXC_GPIO_SD_B0_02_LPSPI1_SDO, 0U); 
IOMUXC_SetPinMux(IOMUXC_GPIO_SD_B0_03_LPSPI1_SDI, 0U); 

IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_00_LPSPI1_SCK, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_01_LPSPI1_PCS0, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_02_LPSPI1_SDO, 0x10B0U); 
IOMUXC_SetPinConfig(IOMUXC_GPIO_SD_B0_03_LPSPI1_SDI, 0x10B0U); 	

	
	
	/*
	
	
	
	IOMUXC_SW_PAD_CTL_PAD_SRE(0)|         //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b110)|     //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b10)|    //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|       //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(1)|         //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|         //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b01)|      //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b0)        //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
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

//Based On userManual section 14.4 usb 480 / static (8) - >
 
	/*Set clock source for LPSPI*/
	
	
	/*
		PAGE USERMANUAL 1084 and 1044
		LPSPI_CLK_SEL 
		Selector for lpspi clock multiplexer:
		
		00 derive clock from PLL3 PFD1 clk (664.62MHZ)
		01 derive clock from PLL3 PFD0     (720MHZ)
		10 derive clock from PLL2   		   (528MHZ)
		11 derive clock from PLL2 PFD2     (396MHZ)
	*/
	
	/* Select USB1 PLL PFD0 (480 MHz) as lpspi clock source */
	CLOCK_SetMux(kCLOCK_LpspiMux, 1);//01 derive clock from PLL3 PFD0     (720MHZ)
	CLOCK_SetDiv(kCLOCK_LpspiDiv, 8);// 720/8 = 90MHZ
	CLOCK_EnableClock(kCLOCK_Lpspi2);
	
//	ddebug("\r\n spi freq: %d",CLOCK_GetFreq(kCLOCK_Usb1PllPfd0Clk));
	return (CLOCK_GetFreq(kCLOCK_Usb1PllPfd0Clk) / (CLOCK_GetDiv(kCLOCK_LpspiDiv)+1));

}
 

//*****************************FLEXCAN CONFIGS FUNCTIONS******************************
void CAN1_InitPins(void){

	gpio_pin_config_t OUT_GPIO_CONFIG = {
	.direction = kGPIO_DigitalOutput, 
	.outputLogic = 0U,
	.interruptMode = kGPIO_NoIntmode
	};
	
	IOMUXC_SetPinMux(CAN_STB_FNC, 0U); 

	IOMUXC_SetPinConfig(CAN_STB_FNC,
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

	GPIO_PinInit(CAN_STB_PORT, CAN_STB_PIN, &OUT_GPIO_CONFIG);
	GPIO_PinWrite(CAN_STB_PORT,CAN_STB_PIN,false);//STB =TRUE =>STANDBY MODE  , STB=FALSE => NORMAL MODE

 

	CLOCK_EnableClock(kCLOCK_Iomuxc);

	IOMUXC_SetPinMux(RTE_CAN1_TD_FUNC, 1U);
	IOMUXC_SetPinMux(RTE_CAN1_RD_FUNC, 1U);

	IOMUXC_SetPinConfig(RTE_CAN1_TD_FUNC, 0x10B0U);
	IOMUXC_SetPinConfig(RTE_CAN1_RD_FUNC, 0x10B0U);
				
	
	/*
	
	
	
	IOMUXC_SW_PAD_CTL_PAD_SRE(0)|         //0b0..Slow Slew Rate  0b1..Fast Slew Rate
IOMUXC_SW_PAD_CTL_PAD_DSE(0b110)|     //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
IOMUXC_SW_PAD_CTL_PAD_SPEED(0b10)|    //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|       //0b0..Open Drain Disabled  0b1..Open Drain Enabled
IOMUXC_SW_PAD_CTL_PAD_PKE(1)|         //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
IOMUXC_SW_PAD_CTL_PAD_PUE(0)|         //0b0..Keeper   0b1..Pull
IOMUXC_SW_PAD_CTL_PAD_PUS(0b01)|      //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
IOMUXC_SW_PAD_CTL_PAD_HYS(0b0)        //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
	*/
 

}
void CAN1_DeinitPins(void){

}
uint32_t CAN1_InitFreq(void){
//Based On userManual section 14.4 usb 480 / static (8) - >
	
	
	
	CLOCK_EnableClock(kCLOCK_Can1);
	CLOCK_EnableClock(kCLOCK_Can1S);

	CLOCK_SetMux(kCLOCK_CanMux, 2U);	  // Select 80M clock divided by USB1 PLL (480 MHz) as master flexcan clock source (480/6) 6->static  
	CLOCK_SetDiv(kCLOCK_CanDiv, 1U); // Divide by 1+1 (40MHz)




	return (CLOCK_GetFreq(kCLOCK_Usb1PllPfd0Clk) / (CLOCK_GetDiv(kCLOCK_CanDiv)+1));

}
 







//******************************ADC CONFIGS FUNCTIONS*******************************
bool adcInitHardware(uint8_t adcIndex,uint8_t channelIndex){
if((adcIndex>2)||(adcIndex<1)||(channelIndex>15))return false;

ADC_Type* adcToPtr[3]=ADC_BASE_PTRS; 



uint32_t  adcIndexToPad[2][16][5]={
{
{IOMUXC_GPIO_AD_B1_11_GPIO1_IO27},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B0_12_GPIO1_IO12},
{IOMUXC_GPIO_AD_B0_13_GPIO1_IO13},
{IOMUXC_GPIO_AD_B0_14_GPIO1_IO14},
{IOMUXC_GPIO_AD_B0_15_GPIO1_IO15},
{IOMUXC_GPIO_AD_B1_00_GPIO1_IO16},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_01_GPIO1_IO17},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_02_GPIO1_IO18},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_03_GPIO1_IO19},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_04_GPIO1_IO20},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_05_GPIO1_IO21},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_06_GPIO1_IO22},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_07_GPIO1_IO23},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_08_GPIO1_IO24},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_09_GPIO1_IO25},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_10_GPIO1_IO26} //its Same For ADC1 And 2
},
{
{IOMUXC_GPIO_AD_B1_11_GPIO1_IO27},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_12_GPIO1_IO28},
{IOMUXC_GPIO_AD_B1_13_GPIO1_IO29},
{IOMUXC_GPIO_AD_B1_14_GPIO1_IO30},
{IOMUXC_GPIO_AD_B1_15_GPIO1_IO31},
{IOMUXC_GPIO_AD_B1_00_GPIO1_IO16},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_01_GPIO1_IO17},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_02_GPIO1_IO18},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_03_GPIO1_IO19},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_04_GPIO1_IO20},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_05_GPIO1_IO21},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_06_GPIO1_IO22},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_07_GPIO1_IO23},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_08_GPIO1_IO24},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_09_GPIO1_IO25},//its Same For ADC1 And 2
{IOMUXC_GPIO_AD_B1_10_GPIO1_IO26} //its Same For ADC1 And 2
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
if (kStatus_Success != ADC_DoAutoCalibration(adcToPtr[adcIndex])){
	
	ddebug("\r\nADC:%d_%d Calibration Failed",adcIndex,channelIndex);
	return false;
	
}
/*
When in software trigger mode, each conversion would be launched once calling the "ADC_ChannelConfigure()"
function, which works like writing a conversion command and executing it. For another channel's conversion,
just to change the "channelNumber" field in channel's configuration structure, and call the
"ADC_ChannelConfigure() again.
*/	


return true;
}

uint16_t adcGetValue(uint8_t adcIndex,uint8_t channelIndex){
uint32_t timer=0;
#define BOARD_ADC_CHANNEL_GROUP 0U  //both group
#define ADC_TIMEOUT 100000
if((adcIndex>2)||(adcIndex<1)||(channelIndex>15))return 0;
adc_channel_config_t adcChannelConfigStruct={.enableInterruptOnConversionCompleted = false};
ADC_Type* adcToPtr[3]=ADC_BASE_PTRS; 
adcChannelConfigStruct.channelNumber=channelIndex;		
ADC_SetChannelConfig(adcToPtr[adcIndex], BOARD_ADC_CHANNEL_GROUP, &adcChannelConfigStruct);
while (0U == ADC_GetChannelStatusFlags(adcToPtr[adcIndex], BOARD_ADC_CHANNEL_GROUP))
{
	if(timer++>ADC_TIMEOUT)return -1;
}
return ADC_GetChannelConversionValue(adcToPtr[adcIndex], BOARD_ADC_CHANNEL_GROUP);
}





bool adcInitHardwareByChannelIndex(uint8_t channelIndex){
	return adcInitHardware((channelIndex>15?2:1),(channelIndex>15?(channelIndex-16):channelIndex));
}

uint16_t adcGetValueByChannelIndex(uint8_t channelIndex){
	#define ADC_CO 0.5f
	static uint16_t preAdcValu[32]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
	adcGetValue((channelIndex>15?2:1),(channelIndex>15?(channelIndex-16):channelIndex));
	return  lowPass16UFilter(adcGetValue((channelIndex>15?2:1),(channelIndex>15?(channelIndex-16):channelIndex)),&preAdcValu[channelIndex],ADC_CO);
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
 
//*********************************OUTPUTS FUNCTIONS********************************
bool statusLedCurrentVal=false;
void setStatusLed(bool Statue){
	#if STATUS_LED_EN
	GPIO_PinWrite(STATUS_LED_PORT,STATUS_LED_PIN,Statue);
	statusLedCurrentVal=Statue;

	 /*
	if(Statue){
		XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicHigh, kXBARA1_OutputIomuxXbarInout13);
		XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicHigh, kXBARA1_OutputIomuxXbarInout17);
	}else{
		XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicLow, kXBARA1_OutputIomuxXbarInout13);
		XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicLow, kXBARA1_OutputIomuxXbarInout17);
	}
*/
	
	//GPIO_PinWrite(STARTER_BLDC_ZC_N_ACMP_PORT, STARTER_BLDC_ZC_N_ACMP_PIN,Statue);	
	 //GPIO_PinWrite(STARTER_BLDC_ZC_A_ACMP_PORT, STARTER_BLDC_ZC_A_ACMP_PIN,Statue);
	//GPIO_PinWrite(STARTER_BLDC_ZC_B_ACMP_PORT, STARTER_BLDC_ZC_B_ACMP_PIN,Statue);
	//GPIO_PinWrite(STARTER_BLDC_ZC_C_ACMP_PORT, STARTER_BLDC_ZC_C_ACMP_PIN,Statue);
	
	#endif
}
void revStatusLed(void){
	#if STATUS_LED_EN
	setStatusLed(statusLedCurrentVal);
	statusLedCurrentVal=(bool)!statusLedCurrentVal;

	#endif
}
void setIgnitionSw(bool status){	
GPIO_PinWrite(IGNITION_SW_PORT,IGNITION_SW_PIN,status);
}
 
 
void setFuelValve(bool status){ 	
	GPIO_PinWrite(FUEL_VALVE_PORT,FUEL_VALVE_PIN,status);
}
 
void setDcDc10VEnStatus(bool status){
	GPIO_PinWrite(DC_DC_10V_EN_PORT,DC_DC_10V_EN_PIN,status);
}
bool getDcDc10VEnStatus(void){
	return GPIO_PinRead(DC_DC_10V_EN_PORT,DC_DC_10V_EN_PIN);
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




bool getPressSw(void){
 	return !GPIO_ReadPinInput(OIL_PRESS_SW_PORT,OIL_PRESS_SW_PIN);
}




//********************************SIGNALS FUNCTIONS*********************************
void rpmOutInit(uint32_t frequency) {
 
	
}
void setRpmOutPwmFreq(uint32_t frequency){
 
   
}


//********************************Current Sens I2C FUNCTIONS************************
#define TIME_OUT_CUR_SENS_I2C (SystemCoreClock/10000)
bool curSensI2cWrite4Byte(uint8_t addr, uint8_t* data) {
 	#if CURRENT_SENSOR_ACS_EN
	uint32_t timeOut=0;
	uint8_t buf[5]={addr,data[0],data[1],data[2],data[3]};
	currentSensorAcsdrv->MasterTransmit (CURRENT_SENS_I2C_ADDR, buf, 5, false); 
	 

	// Wait until transfer completed 
	/*while (currentSensorAcsdrv->GetStatus().busy){
		if(timeOut++>TIME_OUT_CUR_SENS_I2C){
			ddebug("\r\n I2c Current Sens Time Out W");
			return false;
		}
	}*/
		delay(500);
	// Check if all data transferred 
	if (currentSensorAcsdrv->GetDataCount () != 5){	
			ddebug("\r\n I2c W Current Check if all data transferred(2)  %d",currentSensorAcsdrv->GetDataCount ());
		return false; 
		
	}
	delay(50);
	#endif
	return true;
}
bool curSensI2cRead4Byte(uint8_t addr,uint8_t* buf) {
  
 	#if CURRENT_SENSOR_ACS_EN	

	uint32_t timeOut=0;

	currentSensorAcsdrv->MasterTransmit (CURRENT_SENS_I2C_ADDR, &addr, 1, true); 
	// Wait until transfer completed 
	/*while (currentSensorAcsdrv->GetStatus().busy){
		if(timeOut++>TIME_OUT_CUR_SENS_I2C){
			ddebug("\r\n I2c Current Sens Time Out R");

			return false;
		}
	}*/
	delay(500);
	// Check if all data transferred 
	/*if (currentSensorAcsdrv->GetDataCount () != 1){
	ddebug("\r\n I2c R Current Check if all data transferred %d",currentSensorAcsdrv->GetDataCount ());
		return false; 
		
	}*/
	currentSensorAcsdrv->MasterReceive (CURRENT_SENS_I2C_ADDR, buf, 4, false);
	// Wait until transfer completed 
	while (currentSensorAcsdrv->GetStatus().busy){
		if(timeOut++>TIME_OUT_CUR_SENS_I2C){
			ddebug("\r\n I2c Current Sens Time Out");
			return false;
		}
	}
	// Check if all data transferred 
	if (currentSensorAcsdrv->GetDataCount () != 4){

	ddebug("\r\n I2c R Current Check if all data transferred(2)  %d",currentSensorAcsdrv->GetDataCount ());
		
		return false;
		
		
	}
	#endif
	return true;
	
 
}
 
 
//***********************************EEPROM FUNCTIONS*******************************
bool write8bitEeprom (uint16_t addr, uint8_t data){
 
	#define TIME_OUT_I2C 1000000
	uint32_t timeOut=0;
 uint8_t buf[3]={(uint8_t)(addr >> 8),(uint8_t)(addr & 0xFF),data};
  externalEepromdrv->MasterTransmit (EXTERNAL_EEPROM_I2C_ADDR, buf, 3, false); 
  // Wait until transfer completed 
  while (externalEepromdrv->GetStatus().busy){
		if(timeOut++>TIME_OUT_I2C){
			ddebug("\r\n I2c W EEp Time Out");
			return false;
		}
	}
	//ddebug("\r\n I2c W EEprom Check if all data transferred is:  %d",externalEepromdrv->GetDataCount ());	
  // Check if all data transferred 
 /* if (externalEepromdrv->GetDataCount () != 3){
		ddebug("\r\n I2c W EEprom Check if all data transferred is:  %d",externalEepromdrv->GetDataCount ());	
		return false;		
	}*/
	delay(500);
	return true;
}

bool read8bitEeprom (uint16_t addr,uint8_t* buf) { 
	

#define TIME_OUT_I2C1 10000000
	uint32_t timeOut=0;
  uint8_t a[2];
 
  a[0] = (uint8_t)(addr >> 8);
  a[1] = (uint8_t)(addr & 0xFF); 
  externalEepromdrv->MasterTransmit (EXTERNAL_EEPROM_I2C_ADDR, a, 2, true); 
  // Wait until transfer completed 
  /*while (externalEepromdrv->GetStatus().busy){
		if(timeOut++>TIME_OUT_I2C1){
			ddebug("\r\n I2c R1 EEp Time Out");
			delay(1);
			return false;
		}
	}*/
	delay(500);
  // Check if all data transferred 
  if (externalEepromdrv->GetDataCount () != 2){
			ddebug("\r\n I2c R EEprom Check if all data transferred(1) is:  %d",externalEepromdrv->GetDataCount ());	
		return false; 
	}
		
  externalEepromdrv->MasterReceive (EXTERNAL_EEPROM_I2C_ADDR, buf, 1, false);
  // Wait until transfer completed 
  while (externalEepromdrv->GetStatus().busy){
		if(timeOut++>TIME_OUT_I2C){
			ddebug("\r\n I2c R2 EEp Time Out");
			delay(1);
			return false;
		}
	}
	// Check if all data transferred 
  if (externalEepromdrv->GetDataCount () != 1){
		ddebug("\r\n I2c R EEprom Check if all data transferred(2) is:  %d",externalEepromdrv->GetDataCount ());	
		return false;		
	}
		 
  return true;
}
 

//***********************************CAN FUNCTIONS**********************************
void canLinkSignalUnitEvent(uint32_t event) {
    if (event & ARM_CAN_EVENT_UNIT_ACTIVE) {
        ddebug("\r\nCAN Unit Active");
    }
    if (event & ARM_CAN_EVENT_UNIT_WARNING) {
        ddebug("\r\nCAN Unit Warning");
    }
    if (event & ARM_CAN_EVENT_UNIT_PASSIVE) {
        ddebug("\r\nCAN Unit Passive");
    }
    if (event & ARM_CAN_EVENT_UNIT_BUS_OFF) {
        ddebug("\r\nCAN Unit Bus Off");
    }
}
void canLinkObjectEvent (uint32_t obj_idx, uint32_t event);
bool transmitCan(uint16_t canID,uint8_t dataLen,uint8_t* data){

	//ddebug("\r\nCan  Send canID:%d  dataLen:%d",canID,dataLen);
	ARM_CAN_MSG_INFO tx_msg_info;
  memset(&tx_msg_info, 0U, sizeof(ARM_CAN_MSG_INFO));                           // Clear message info structure
  tx_msg_info.id = ARM_CAN_STANDARD_ID(canID);                            // Set Normal ID for transmit message
	
	
	/*
	
 ddebug("\r\nJetcu Analize1: canID:%d dataLen:%d  nodeId:%d  dataType:%d  serviceCode:%d  messageCode:%d  Data:%d  %d  %d  %d  ",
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
		); */
		
		

  return (canLinkDriver->MessageSend(tx_obj_idx, &tx_msg_info, data, dataLen)==1U);     
	
	// ddebug("\r\nCan sent Count: %d",canLinkDriver->MessageSend(tx_obj_idx, &tx_msg_info, data, dataLen));
	//return true;
}

void canLinkObjectEvent (uint32_t obj_idx, uint32_t event) {
 static uint8_t receivedData[8]={0,0,0,0,0,0,0,0};
	ARM_CAN_MSG_INFO rx_msg_info; 
	 ddebug("\r\nCan");
  if (obj_idx == rx_obj_idx) {                  // If receive object event
    if (event == ARM_CAN_EVENT_RECEIVE) {       // If message was received successfully
      if (canLinkDriver->MessageRead(rx_obj_idx, &rx_msg_info, receivedData, 8U) > 0U) {
				ddebug("\r\n R");               
				feedReceiveData(rx_msg_info.id,rx_msg_info.dlc,receivedData);				// Read received message
        // process received message ...
      }
    }
		  if (event & ARM_CAN_EVENT_RECEIVE_OVERRUN) {
            ddebug("\r\nCAN Receive Overrun");
        }
  }
  if (obj_idx == tx_obj_idx) {                  // If transmit object event
    if (event == ARM_CAN_EVENT_SEND_COMPLETE) { // If message was sent successfully
      // acknowledge sent message ...
			  ddebug("\r\n S");
    }
  }
}


//***********************************SPI FUNCTIONS**********************************
bool writeImu(uint8_t* buffer,uint16_t len,uint8_t imuIndex ){
	lpspi_transfer_t masterXfer;

	masterXfer.txData   = buffer;
	masterXfer.rxData   = NULL;
	masterXfer.dataSize = len;
	masterXfer.configFlags =
	kLPSPI_MasterPcs0 | kLPSPI_MasterPcsContinuous | kLPSPI_MasterByteSwap;

	return false;//(LPSPI_MasterTransferBlocking(imuSensordrv, &masterXfer)==kStatus_Success); 
}
bool readImu(uint8_t* buffer,uint16_t len,uint8_t imuIndex ){
	lpspi_transfer_t masterXfer;

	masterXfer.txData   = NULL;
	masterXfer.rxData   = buffer;
	masterXfer.dataSize = len;
	masterXfer.configFlags =
	kLPSPI_MasterPcs0 | kLPSPI_MasterPcsContinuous | kLPSPI_MasterByteSwap;

	return false;//(LPSPI_MasterTransferBlocking(imuSensordrv, &masterXfer)==kStatus_Success); 
}
bool transferImu(uint8_t* bufferWrite,uint8_t* bufferRead,uint16_t len,uint8_t imuIndex ){
	lpspi_transfer_t masterXfer;

	masterXfer.txData   = bufferWrite;
	masterXfer.rxData   = bufferRead;
	masterXfer.dataSize = len;
	masterXfer.configFlags =
	kLPSPI_MasterPcs0 | kLPSPI_MasterPcsContinuous | kLPSPI_MasterByteSwap;

	return false;//(LPSPI_MasterTransferBlocking(imuSensordrv, &masterXfer)==kStatus_Success); 
}
bool transfer8bitImu(uint8_t dataWrite,uint8_t *bufferRead,uint8_t imuIndex){
	lpspi_transfer_t masterXfer;

	masterXfer.txData   = &dataWrite;
	masterXfer.rxData   = bufferRead;
	masterXfer.dataSize = 1;
	masterXfer.configFlags =
	kLPSPI_MasterPcs0 | kLPSPI_MasterPcsContinuous | kLPSPI_MasterByteSwap;

	return false;//(LPSPI_MasterTransferBlocking(imuPressSensordrv_R, &masterXfer)==kStatus_Success); 
}

//***********************************ADC FUNCTIONS**********************************
float calculateShuntCurrent(uint16_t adcValue,uint16_t zeroCurrentAdc,float shuntResistance,float ampGain) {
    
    #define ADC_MAX_VALUE 4095.0f
    #define REFRENCE_VOLTAGE 3.3f
	
	  float adcVoltage = ((float)adcValue / ADC_MAX_VALUE) * REFRENCE_VOLTAGE;
    return  -((adcVoltage - ((zeroCurrentAdc / ADC_MAX_VALUE) * REFRENCE_VOLTAGE)) / ampGain) / shuntResistance; 
 
	
 /*
    // Convert ADC value to voltage
    float adcVoltage = ((float)adcValue / adcMaxValue) * referenceVoltage;
    
    // Convert zero current ADC to voltage (middle point)
    float zeroCurrentVoltage = (zeroCurrentAdc / adcMaxValue) * referenceVoltage;
    
    // Calculate differential voltage (actual - zero point)
    float differentialVoltage = adcVoltage - zeroCurrentVoltage;
    
    // Calculate voltage across shunt resistor (before amplification)
    float shuntVoltage = differentialVoltage / ampGain;
    
    // Calculate current using Ohm's law (I = V / R)
		float current = -shuntVoltage / shuntResistance; 
    
    return current;*/
}
float calculateVoltageDivider(uint16_t adcValue, float inputVoltageResistor, float groundResistor) {
    #define ADC_MAX_VALUE 4095.0f
    #define REFRENCE_VOLTAGE 3.3f
 
		return ((((float)adcValue / ADC_MAX_VALUE) * REFRENCE_VOLTAGE) * (inputVoltageResistor + groundResistor) / groundResistor);
    /*
	    // Convert ADC reading to voltage at the divider output (ADC input)
    float adcVoltage = ((float)adcValue / (float)ADC_MAX_VALUE) * REFRENCE_VOLTAGE;
    
    // Calculate actual input voltage using voltage divider formula
    // Vout = Vin × (R2 / (R1 + R2))
    // Therefore: Vin = Vout × (R1 + R2) / R2
    float actualVoltage = adcVoltage * (inputVoltageResistor + groundResistor) / groundResistor;
    return actualVoltage;*/
}
uint16_t getOutputVoltageRaw(void){
	
	return adcGetValueByChannelIndex(DC_TO_DC_VOLTAGE_OUT_ADC_INDEX);
} 

float getOutputVoltageWithInput(uint16_t rawValue){


		return 0;//(VREF/ADC_MAX_VALUE)* ((R1_OUT + R2_OUT) / R2_OUT)*(float)ADC_GetValue(DC_TO_DC_VOLTAGE_OUT_ADC_INDEX);
 
}
float getOutputVoltage(void){
 
	return  calculateVoltageDivider(adcGetValueByChannelIndex(DC_TO_DC_VOLTAGE_OUT_ADC_INDEX),DC_TO_DC_VOLTAGE_OUT_ADC_RESISTOR_HIGH,DC_TO_DC_VOLTAGE_OUT_ADC_RESISTOR_LOW);
}


float getInputVoltage(void){
	
	
	return  calculateVoltageDivider(adcGetValueByChannelIndex(DC_TO_DC_VOLTAGE_IN_ADC_INDEX),DC_TO_DC_VOLTAGE_IN_ADC_RESISTOR_HIGH,DC_TO_DC_VOLTAGE_IN_ADC_RESISTOR_LOW);
 
}
float getETG_Sensor(void){
	
return 0;	
}
float getCIT_Sensor(void){
	
return 0;	
}
float getFopCurrentShunt_Sensor(void){
	
return 0;	
}
float getSepCurrentShunt_Sensor(void){
	
return calculateShuntCurrent(adcGetValueByChannelIndex(CURRENT_SHUNT_SEP_ADC_INDEX),2264,CURRENT_SHUNT_SEP_RESISTOR_VAL,CURRENT_SHUNT_SEP_ADC_AMP_GAIN);	
}
float getINT_Sensor(){
return 0;		
}
//***********************************RPM FUNCTIONS**********************************
void engineRpmInit(void){
 
  
}

 


uint32_t getEngineRpmBemf(void){
return 	0; 
}

void i2cHandler(uint32_t event){
	 
 
}

 






//*******************************GPT TIMER FUNCTIONS********************************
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
//********************************PIT TIMER FUNCTIONS*******************************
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
//**********************************BLDC FUNCTIONS**********************************
void delayU(uint32_t tick) {
volatile uint32_t i=0;
	for(i=0;i<(tick*10);i++);
}
typedef struct{	
 
	PWM_Type* const PWM ;
	const pwm_submodule_t bldc_A_moduleIndex,bldc_B_moduleIndex,bldc_C_moduleIndex;
	const pwm_module_control_t bldc_A_ControlModuleIndex,bldc_B_ControlModuleIndex,bldc_C_ControlModuleIndex;
	const uint8_t acmpN_Channel, acmpA_Channel, acmpB_Channel, acmpC_Channel;
	CMP_Type*  const CMP ;
	// const IRQHandler_t acmpIRQ;
	const xbar_output_signal_t OutputFlexpwmExtForce;
	
	const uint32_t startFreq,highFreq,SwitchPwmInRpm,pwmDeadTime,stepPerCycle,caclRpmEveryCycle,pwmSrcFreq;
 
	const uint32_t openloopDutyCycle,openLoopSpeedStep,openLoopInitialDelay,openLoopAlignTime;
	
	float (*currentReadFunc)(void);
	float (*inputVoltageReadFunc)(void);
	
 
	uint32_t bldcSpinDir,preTimeRpmCalculator;
 
	uint32_t rpmSetpoint,motorKV;
	float PID_P,PID_I,PID_DT,MotorResistance;
		float Integral;
 
	volatile bool frequencySwitchStatus,closedLoopStatus, bldcStatus;
	volatile BldcCommutationStepEnum commutateIndex;
	volatile uint32_t rpmStepIndexer,currentRpm,rpmChecker,currentDutyCycle;
 

}Bldc_TypeDef;
static Bldc_TypeDef SEPERATOR_BLDC={
	//LowLevel
	.PWM=SEPERATOR_BLDC_PWM_BASE_ADDR,
	.bldc_A_moduleIndex=SEPERATOR_BLDC_A_MODULE_INDEX,.bldc_B_moduleIndex=SEPERATOR_BLDC_B_MODULE_INDEX,.bldc_C_moduleIndex=SEPERATOR_BLDC_C_MODULE_INDEX,
	.bldc_A_ControlModuleIndex=SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX,.bldc_B_ControlModuleIndex=SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX,.bldc_C_ControlModuleIndex=SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX,
	.CMP=SEPERATOR_BLDC_ZC_ACMP_BASE,
	.acmpN_Channel=SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL, .acmpA_Channel=SEPERATOR_BLDC_ZC_A_ACMP_CHANNEL, .acmpB_Channel=SEPERATOR_BLDC_ZC_B_ACMP_CHANNEL, .acmpC_Channel=SEPERATOR_BLDC_ZC_C_ACMP_CHANNEL,
	.OutputFlexpwmExtForce=SEPERATOR_BLDC_PWM_XBARA_EXT_FORCE_INDEX,
	
	//HighLevel
	.startFreq=SEPERATOR_BLDC_START_PWM_FREQUENCE,
	.highFreq=SEPERATOR_BLDC_HIGH_PWM_FREQUENCE,
	.SwitchPwmInRpm=SEPERATOR_BLDC_SWITCH_PWM_FREQUENCE_RPM,
	.pwmDeadTime=SEPERATOR_BLDC_PWM_DEAD_TIME,
	.stepPerCycle=SEPERATOR_STEP_PER_CYCLE,
	.caclRpmEveryCycle=SEPERATOR_BLDC_CALC_RPM_EVEY_CYCLE,
	.pwmSrcFreq=SEPERATOR_BLDC_PWM_SRC_CLK_FREQ,
	.bldcSpinDir=SEPERATOR_BLDC_SPIN_DIRECTION,

//Global Variable
	.currentReadFunc=SEPERATOR_BLDC_MEASURED_CURRENT,
	.inputVoltageReadFunc=SEPERATOR_BLDC_MEASURED_VOLTAGE,

	.commutateIndex=COMMUTATE_STOP,
	.bldcStatus=false,
		.frequencySwitchStatus=false,
	.closedLoopStatus=false,
		.rpmStepIndexer=0,
	.preTimeRpmCalculator=0,
	
	
	
	
	.openloopDutyCycle=SEPERATOR_BLDC_OPEN_LOOP_DUTYCYCLE,
	.openLoopSpeedStep=SEPERATOR_BLDC_OPEN_LOOP_SPEED_STEP,
	.openLoopInitialDelay=SEPERATOR_BLDC_OPEN_LOOP_INITIAL_DELAY,
	.openLoopAlignTime=SEPERATOR_BLDC_OPEN_LOOP_ALIGN_TIME,
	
	
	.Integral=0,
	
	.rpmSetpoint=0,
	.motorKV=SEPERATOR_BLDC_MOTOR_KV,
	.PID_P=SEPERATOR_BLDC_PID_KP,
	.PID_I=SEPERATOR_BLDC_PID_KI,
	.PID_DT=SEPERATOR_BLDC_PID_DT,
	.MotorResistance=SEPERATOR_BLDC_MOTOR_RESISTANCE,
	
	
	
};
static Bldc_TypeDef FOP_BLDC={
	//LowLevel
	.PWM=FOP_BLDC_PWM_BASE_ADDR,
	.bldc_A_moduleIndex=FOP_BLDC_A_MODULE_INDEX,.bldc_B_moduleIndex=FOP_BLDC_B_MODULE_INDEX,.bldc_C_moduleIndex=FOP_BLDC_C_MODULE_INDEX,
	.bldc_A_ControlModuleIndex=FOP_BLDC_A_CONTROL_MODULE_INDEX,.bldc_B_ControlModuleIndex=FOP_BLDC_B_CONTROL_MODULE_INDEX,.bldc_C_ControlModuleIndex=FOP_BLDC_C_CONTROL_MODULE_INDEX,
	.CMP=FOP_BLDC_ZC_ACMP_BASE,
	.acmpN_Channel=FOP_BLDC_ZC_N_ACMP_CHANNEL, .acmpA_Channel=FOP_BLDC_ZC_A_ACMP_CHANNEL, .acmpB_Channel=FOP_BLDC_ZC_B_ACMP_CHANNEL, .acmpC_Channel=FOP_BLDC_ZC_C_ACMP_CHANNEL,
	.OutputFlexpwmExtForce=FOP_BLDC_PWM_XBARA_EXT_FORCE_INDEX,
	
	//HighLevel
	.startFreq=FOP_BLDC_START_PWM_FREQUENCE,
	.highFreq=FOP_BLDC_HIGH_PWM_FREQUENCE,
	.SwitchPwmInRpm=FOP_BLDC_SWITCH_PWM_FREQUENCE_RPM,
	.pwmDeadTime=FOP_BLDC_PWM_DEAD_TIME,
	.stepPerCycle=FOP_STEP_PER_CYCLE,
	.caclRpmEveryCycle=FOP_BLDC_CALC_RPM_EVEY_CYCLE,
	.pwmSrcFreq=FOP_BLDC_PWM_SRC_CLK_FREQ,
	.bldcSpinDir=FOP_BLDC_SPIN_DIRECTION,

//Global Variable
	.currentReadFunc=FOP_BLDC_MEASURED_CURRENT,
	.inputVoltageReadFunc=FOP_BLDC_MEASURED_VOLTAGE,

	.commutateIndex=COMMUTATE_STOP,
	.bldcStatus=false,
		.frequencySwitchStatus=false,
	.closedLoopStatus=false,
		.rpmStepIndexer=0,
	.preTimeRpmCalculator=0,
	
	
	
	
	.openloopDutyCycle=FOP_BLDC_OPEN_LOOP_DUTYCYCLE,
	.openLoopSpeedStep=FOP_BLDC_OPEN_LOOP_SPEED_STEP,
	.openLoopInitialDelay=FOP_BLDC_OPEN_LOOP_INITIAL_DELAY,
	.openLoopAlignTime=FOP_BLDC_OPEN_LOOP_ALIGN_TIME,
	
	
	.Integral=0,
	
	.rpmSetpoint=0,
	.motorKV=FOP_BLDC_MOTOR_KV,
	.PID_P=FOP_BLDC_PID_KP,
	.PID_I=FOP_BLDC_PID_KI,
	.PID_DT=FOP_BLDC_PID_DT,
	.MotorResistance=FOP_BLDC_MOTOR_RESISTANCE,
	
	
	
};
static Bldc_TypeDef STARTER_BLDC={
	//LowLevel
	.PWM=STARTER_BLDC_PWM_BASE_ADDR,
	.bldc_A_moduleIndex=STARTER_BLDC_A_MODULE_INDEX,.bldc_B_moduleIndex=STARTER_BLDC_B_MODULE_INDEX,.bldc_C_moduleIndex=STARTER_BLDC_C_MODULE_INDEX,
	.bldc_A_ControlModuleIndex=STARTER_BLDC_A_CONTROL_MODULE_INDEX,.bldc_B_ControlModuleIndex=STARTER_BLDC_B_CONTROL_MODULE_INDEX,.bldc_C_ControlModuleIndex=STARTER_BLDC_C_CONTROL_MODULE_INDEX,
	.CMP=STARTER_BLDC_ZC_ACMP_BASE,
	.acmpN_Channel=STARTER_BLDC_ZC_N_ACMP_CHANNEL, .acmpA_Channel=STARTER_BLDC_ZC_A_ACMP_CHANNEL, .acmpB_Channel=STARTER_BLDC_ZC_B_ACMP_CHANNEL, .acmpC_Channel=STARTER_BLDC_ZC_C_ACMP_CHANNEL,
	.OutputFlexpwmExtForce=STARTER_BLDC_PWM_XBARA_EXT_FORCE_INDEX,
	
	//HighLevel
	.startFreq=STARTER_BLDC_START_PWM_FREQUENCE,
	.highFreq=STARTER_BLDC_HIGH_PWM_FREQUENCE,
	.SwitchPwmInRpm=STARTER_BLDC_SWITCH_PWM_FREQUENCE_RPM,
	.pwmDeadTime=STARTER_BLDC_PWM_DEAD_TIME,
	.stepPerCycle=STARTER_STEP_PER_CYCLE,
	.caclRpmEveryCycle=STARTER_BLDC_CALC_RPM_EVEY_CYCLE,
	.pwmSrcFreq=STARTER_BLDC_PWM_SRC_CLK_FREQ,
	.bldcSpinDir=STARTER_BLDC_SPIN_DIRECTION,

//Global Variable
	.currentReadFunc=STARTER_BLDC_MEASURED_CURRENT,
	.inputVoltageReadFunc=STARTER_BLDC_MEASURED_VOLTAGE,

	.commutateIndex=COMMUTATE_STOP,
	.bldcStatus=false,
	.frequencySwitchStatus=false,
	.closedLoopStatus=false,
	.rpmStepIndexer=0,
	.preTimeRpmCalculator=0,
	
	
	
	
	.openloopDutyCycle=STARTER_BLDC_OPEN_LOOP_DUTYCYCLE,
	.openLoopSpeedStep=STARTER_BLDC_OPEN_LOOP_SPEED_STEP,
	.openLoopInitialDelay=STARTER_BLDC_OPEN_LOOP_INITIAL_DELAY,
	.openLoopAlignTime=STARTER_BLDC_OPEN_LOOP_ALIGN_TIME,
	
	
	.Integral=0,
	
	.rpmSetpoint=0,
	.motorKV=STARTER_BLDC_MOTOR_KV,
	.PID_P=STARTER_BLDC_PID_KP,
	.PID_I=STARTER_BLDC_PID_KI,
	.PID_DT=STARTER_BLDC_PID_DT,
	.MotorResistance=STARTER_BLDC_MOTOR_RESISTANCE,
	
	
	
};
void pwmBldcInit(Bldc_TypeDef* bldcBase){
 
	PWM_Type* pwmBaseAddress=bldcBase->PWM;
		
		
		uint32_t pwmFreq=bldcBase->startFreq;
		uint32_t srcClock=bldcBase->pwmSrcFreq;
		uint32_t deadTime=bldcBase->pwmDeadTime;
		
		
		
	pwm_signal_param_t pwmSignal[2];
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
	 
	PWM_StopTimer(pwmBaseAddress,  kPWM_Control_Module_0 | kPWM_Control_Module_1 | kPWM_Control_Module_2);
	
	PWM_GetDefaultConfig(&pwmConfig);

	pwmBaseAddress->MASK = 0xFFFF; // Mask all channels
	pwmConfig.reloadLogic = kPWM_ReloadPwmFullCycle;
	pwmConfig.pairOperation   = kPWM_ComplementaryPwmA;//kPWM_Independent;//


	pwmConfig.forceTrigger=kPWM_Force_External;


	if (PWM_Init(pwmBaseAddress, kPWM_Module_0, &pwmConfig) == kStatus_Fail){
			ddebug("PWM A initialization failed\n");
			return ;
	}

	if (PWM_Init(pwmBaseAddress, kPWM_Module_1, &pwmConfig) == kStatus_Fail){
			ddebug("PWM B initialization failed\n");
			return ;
	}

	if (PWM_Init(pwmBaseAddress, kPWM_Module_2, &pwmConfig) == kStatus_Fail){
			ddebug("PWM C initialization failed\n");
			return ;
	}

	// Enable fault override control
	pwmBaseAddress->FCTRL |= PWM_FCTRL_FLVL(0xF); // Override all faults for all submodules
	pwmBaseAddress->FCTRL |= PWM_FCTRL_FAUTO(0xF); // Auto fault clear for all submodules

	// Clear all fault status flags
	pwmBaseAddress->FSTS = 0xF; // Clear all fault status flags
	pwmBaseAddress->SM[0].DISMAP[0] = 0xFFFF;
 
	// Calculate the prescaler and the mod value
	while (((srcClock / (pwmConfig.prescale + 1)) / pwmFreq) > 65535U) {
			pwmConfig.prescale++;
			if (pwmConfig.prescale > 7) { // Maximum prescaler value is 7 for this hardware
					ddebug("\r\nDesired frequency is too low\n");
					return;
			}
	}

	srcClock = srcClock / (pwmConfig.prescale + 1);

	/* Set deadtime count, we set this to about 650ns */
	deadTime = ((uint64_t)srcClock * deadTime) / 1000000000;
	//deadTime=0;
	pwmSignal[0].pwmChannel       = kPWM_PwmA;
	pwmSignal[0].level            = kPWM_HighTrue; 
	pwmSignal[0].dutyCyclePercent = 0;
	pwmSignal[0].deadtimeValue    = deadTime;
	pwmSignal[0].faultState       = kPWM_PwmFaultState0;
	pwmSignal[0].pwmchannelenable = true;

	pwmSignal[1].pwmChannel = kPWM_PwmB;
	pwmSignal[1].level      = kPWM_HighTrue;
	pwmSignal[1].dutyCyclePercent = 0;
	pwmSignal[1].deadtimeValue    = deadTime;
	pwmSignal[1].faultState       = kPWM_PwmFaultState0;
	pwmSignal[1].pwmchannelenable = true;

	/*********** Configuration ************/
 

	PWM_SetupPwm(pwmBaseAddress, kPWM_Module_0, pwmSignal, 2, kPWM_SignedCenterAligned, pwmFreq,srcClock);
	PWM_SetupPwm(pwmBaseAddress, kPWM_Module_1, pwmSignal, 2, kPWM_SignedCenterAligned, pwmFreq,srcClock);
	PWM_SetupPwm(pwmBaseAddress, kPWM_Module_2, pwmSignal, 2, kPWM_SignedCenterAligned, pwmFreq,srcClock);


	pwmBaseAddress->SM[kPWM_Module_0].VAL4 =0;//Middle od High PWM
	// Bit positions: VAL0=0, VAL1=1, VAL2=2, VAL3=3, VAL4=4, VAL5=5
	pwmBaseAddress->SM[kPWM_Module_0].TCTRL =  ((uint16_t)1U << 4);
	
	/*
	ddebug("\r\n Val0:%d Val1:%d Val2:%d Val3:%d Val4:%d Val5:%d",
	pwmBaseAddress->SM[kPWM_Module_0].VAL0,
	pwmBaseAddress->SM[kPWM_Module_0].VAL1,
	pwmBaseAddress->SM[kPWM_Module_0].VAL2,
	pwmBaseAddress->SM[kPWM_Module_0].VAL3,
	pwmBaseAddress->SM[kPWM_Module_0].VAL4,
	pwmBaseAddress->SM[kPWM_Module_0].VAL5
	);
	*/

	//Set the load okay bit for all submodules to load registers from their buffer
	PWM_SetPwmLdok(pwmBaseAddress, kPWM_Control_Module_0 | kPWM_Control_Module_1 | kPWM_Control_Module_2, true);

	//Start the PWM generation from Submodules
	PWM_StartTimer(pwmBaseAddress,  kPWM_Control_Module_0 | kPWM_Control_Module_1 | kPWM_Control_Module_2);


}
void setBldcFrequency(Bldc_TypeDef* bldcBase, uint32_t newFreq, uint16_t duty) {
	
	
	 
	PWM_Type* pwmBaseAddress=bldcBase->PWM;
		
		
 
		uint32_t srcClock=bldcBase->pwmSrcFreq;
		uint32_t deadTime=bldcBase->pwmDeadTime;
	
 
    pwm_signal_param_t pwmSignal[2];
    
    // Stop PWM
    PWM_StopTimer(pwmBaseAddress, kPWM_Control_Module_0 | kPWM_Control_Module_1 | kPWM_Control_Module_2);
    
    // Get current prescaler
    uint32_t currentPrescaler = (pwmBaseAddress->SM[0].CTRL & PWM_CTRL_PRSC_MASK) >> PWM_CTRL_PRSC_SHIFT;
    
    // Calculate if we need new prescaler
    uint32_t newPrescaler = currentPrescaler;
    while (((srcClock / (newPrescaler + 1)) / newFreq) > 65535U) {
        newPrescaler++;
        if (newPrescaler > 7) {
            ddebug("Frequency too low\n");
            return;
        }
    }
    
    // If prescaler changed, update it
    if (newPrescaler != currentPrescaler) {
        pwmBaseAddress->SM[0].CTRL = (pwmBaseAddress->SM[0].CTRL & ~PWM_CTRL_PRSC_MASK) | PWM_CTRL_PRSC(newPrescaler);
        pwmBaseAddress->SM[1].CTRL = (pwmBaseAddress->SM[1].CTRL & ~PWM_CTRL_PRSC_MASK) | PWM_CTRL_PRSC(newPrescaler);
        pwmBaseAddress->SM[2].CTRL = (pwmBaseAddress->SM[2].CTRL & ~PWM_CTRL_PRSC_MASK) | PWM_CTRL_PRSC(newPrescaler);
    }
    
    uint32_t effectiveClock = srcClock / (newPrescaler + 1);
    
    // Calculate deadtime
    uint32_t calculatedDeadTime = ((uint64_t)effectiveClock * deadTime) / 1000000000;
    
    // Setup PWM signals
    pwmSignal[0].pwmChannel = kPWM_PwmA;
    pwmSignal[0].level = kPWM_HighTrue;
    pwmSignal[0].dutyCyclePercent = duty;
    pwmSignal[0].deadtimeValue = calculatedDeadTime;
    pwmSignal[0].faultState = kPWM_PwmFaultState0;
    pwmSignal[0].pwmchannelenable = true;

    pwmSignal[1].pwmChannel = kPWM_PwmB;
    pwmSignal[1].level = kPWM_HighTrue;
    pwmSignal[1].dutyCyclePercent = duty;
    pwmSignal[1].deadtimeValue = calculatedDeadTime;
    pwmSignal[1].faultState = kPWM_PwmFaultState0;
    pwmSignal[1].pwmchannelenable = true;

    // Reconfigure PWM with new frequency
    PWM_SetupPwm(pwmBaseAddress, kPWM_Module_0, pwmSignal, 2, kPWM_SignedCenterAligned, newFreq, effectiveClock);
    PWM_SetupPwm(pwmBaseAddress, kPWM_Module_1, pwmSignal, 2, kPWM_SignedCenterAligned, newFreq, effectiveClock);
    PWM_SetupPwm(pwmBaseAddress, kPWM_Module_2, pwmSignal, 2, kPWM_SignedCenterAligned, newFreq, effectiveClock);
    
    // Restore other settings
    pwmBaseAddress->SM[kPWM_Module_0].VAL4 = 0;
    pwmBaseAddress->SM[kPWM_Module_0].TCTRL = ((uint16_t)1U << 4);
    pwmBaseAddress->SWCOUT = (0x55);
    
    // Set load okay and start
    PWM_SetPwmLdok(pwmBaseAddress, kPWM_Control_Module_0 | kPWM_Control_Module_1 | kPWM_Control_Module_2, true);
    PWM_StartTimer(pwmBaseAddress, kPWM_Control_Module_0 | kPWM_Control_Module_1 | kPWM_Control_Module_2);
}
void acmpBldcInit(Bldc_TypeDef* bldcBase){

		CMP_Type* acmpBase=bldcBase->CMP;
    cmp_config_t cmpConfig;
    CMP_GetDefaultConfig(&cmpConfig);
		
		cmpConfig.enableCmp = true;
    cmpConfig.hysteresisMode = kCMP_HysteresisLevel1;
    cmpConfig.enableHighSpeed = false;
    cmpConfig.enableInvertOutput = false;
    cmpConfig.useUnfilteredOutput = false ;
    cmpConfig.enablePinOut = false;

		// Initialize CMP
		CMP_Init(acmpBase, &cmpConfig);
 
    // Configure filter
    cmp_filter_config_t filterConfig;
		filterConfig.enableSample=true;
    filterConfig.filterCount = 2U;
    filterConfig.filterPeriod =2U;
    CMP_SetFilterConfig(acmpBase, &filterConfig);

	 	CMP_EnableWindowMode(acmpBase,true);
		CMP_Enable(acmpBase,false);
		
	  // Enable interrupts for rising and falling edges
		CMP_EnableInterrupts(acmpBase, kCMP_OutputRisingInterruptEnable);
 
		
	 if(acmpBase==CMP1){
			EnableIRQ(ACMP1_IRQn); 
	 }else if(acmpBase==CMP2){
		 EnableIRQ(ACMP2_IRQn);
	 }else if(acmpBase==CMP3){
		 EnableIRQ(ACMP3_IRQn);
	 }else if(acmpBase==CMP4){
		 EnableIRQ(ACMP4_IRQn);		 
	 }
 
 
} 
 
void xbaraBldcInit(Bldc_TypeDef* bldcBase){
	PWM_Type* pwmBaseAddress=bldcBase->PWM;
	CMP_Type* acmpBase=bldcBase->CMP;
	uint32_t acmpXbara=0,pwmXbara=0;
	
	XBARA_Init(XBARA1);
	
	if(acmpBase==CMP1){
		acmpXbara=kXBARA1_OutputAcmp1Sample;
	}else if(acmpBase==CMP2){
		acmpXbara=kXBARA1_OutputAcmp2Sample;
	}else if(acmpBase==CMP3){
		acmpXbara=kXBARA1_OutputAcmp3Sample;
	}else if(acmpBase==CMP4){
		acmpXbara=kXBARA1_OutputAcmp4Sample; 
	}

	if(pwmBaseAddress==PWM1){
		pwmXbara=kXBARA1_InputFlexpwm1Pwm1OutTrig01;
	}else if(pwmBaseAddress==PWM2){
		pwmXbara=kXBARA1_InputFlexpwm2Pwm1OutTrig01;
	}else if(pwmBaseAddress==PWM3){
		pwmXbara=kXBARA1_InputFlexpwm3Pwm1OutTrig01;
	}else if(pwmBaseAddress==PWM4){
		pwmXbara=kXBARA1_InputFlexpwm4Pwm1OutTrig01;
	}
		 
		XBARA_SetSignalsConnection(XBARA1, pwmXbara, acmpXbara);

}
void setBldcDutyCycle(Bldc_TypeDef* bldcBase,uint16_t dutyCycle){ 
	
	
		
	if(dutyCycle<1){
		//bldcBase->currentRpm=0;
		bldcBase->currentDutyCycle=1;
	

		if(bldcBase->frequencySwitchStatus){			
			setBldcFrequency(bldcBase,SEPERATOR_BLDC_START_PWM_FREQUENCE,0);
			setStatusLed(false);
		}
		dutyCycle=0;
 
	//	sepStaticRpmStatus=false,sepfrequencySwitchStatus=false;
		bldcBase->frequencySwitchStatus=false;
 
	}else{
			bldcBase->currentDutyCycle=dutyCycle;
		
	}
	
 
	
	
	PWM_Type* pwmBaseAddress=bldcBase->PWM;
	//ddebug("\r\nduty:%d",dutyCycle);
	//if((dutyCycle>0)&&(dutyCycle<8))dutyCycle=8;
	PWM_UpdatePwmDutycycleHighAccuracy(pwmBaseAddress, kPWM_Module_0, kPWM_PwmA, kPWM_SignedCenterAligned, dutyCycle);
	PWM_UpdatePwmDutycycleHighAccuracy(pwmBaseAddress, kPWM_Module_1, kPWM_PwmA, kPWM_SignedCenterAligned, dutyCycle);
	PWM_UpdatePwmDutycycleHighAccuracy(pwmBaseAddress, kPWM_Module_2, kPWM_PwmA, kPWM_SignedCenterAligned, dutyCycle);

	//SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL3=SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL1; 
		//50.8.46 Software Controlled Output Register (SWCOUT)  
	pwmBaseAddress->SWCOUT =(0x55);//55 for B to LOW Driver   0xAA For A to LOW
	
	PWM_SetPwmLdok(pwmBaseAddress,
		kPWM_Control_Module_0|
		kPWM_Control_Module_1|
		kPWM_Control_Module_2,
		true
	); 
						


}
void setBldcDutyCyclePhase(Bldc_TypeDef* bldcBase,uint16_t Ph_A_Duty,uint16_t Ph_B_Duty,uint16_t Ph_C_Duty){ 

	PWM_Type* pwmBaseAddress=bldcBase->PWM;
	//ddebug("\r\nduty:%d",dutyCycle);
	//if((dutyCycle>0)&&(dutyCycle<8))dutyCycle=8;
	PWM_UpdatePwmDutycycleHighAccuracy(pwmBaseAddress, kPWM_Module_0, kPWM_PwmA, kPWM_SignedCenterAligned, Ph_A_Duty);
	PWM_UpdatePwmDutycycleHighAccuracy(pwmBaseAddress, kPWM_Module_1, kPWM_PwmA, kPWM_SignedCenterAligned, Ph_B_Duty);
	PWM_UpdatePwmDutycycleHighAccuracy(pwmBaseAddress, kPWM_Module_2, kPWM_PwmA, kPWM_SignedCenterAligned, Ph_C_Duty);

	//SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL3=SEPERATOR_BLDC_PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL1; 
		//50.8.46 Software Controlled Output Register (SWCOUT)  
	pwmBaseAddress->SWCOUT =(0x55);//55 for B to LOW Driver   0xAA For A to LOW
	
	PWM_SetPwmLdok(pwmBaseAddress,
		kPWM_Control_Module_0|
		kPWM_Control_Module_1|
		kPWM_Control_Module_2,
		true
	); 
						


}
void setBldcSignal(Bldc_TypeDef* bldcBase,BldcPwmSignalTypeEnum PhaseA,BldcPwmSignalTypeEnum PhaseB,BldcPwmSignalTypeEnum PhaseC){
 PWM_Type* pwmBaseAddress=bldcBase->PWM;
	  //XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicLow, kXBARA1_OutputFlexpwm1ExtForce);
		
		//50.8.46 Software Controlled Output Register (SWCOUT)  WE Fill it once .
		pwmBaseAddress->SWCOUT =(0x55);//55 for B to LOW Driver   0xAA For A to LOW
 
		
		//50.8.47 PWM Source Select Register (DTSRCSEL)   
		pwmBaseAddress->DTSRCSEL =(
			(uint16_t)(((PhaseA==BLDC_SIGNAL_LOW)*0xA)<<(kPWM_Module_0*4))| //Submodule A Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
			(uint16_t)(((PhaseB==BLDC_SIGNAL_LOW)*0xA)<<(kPWM_Module_1*4))| //Submodule B Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
			(uint16_t)(((PhaseC==BLDC_SIGNAL_LOW)*0xA)<<(kPWM_Module_2*4))|  //Submodule C Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
	
	
			(uint16_t)(((PhaseA==BLDC_SIGNAL_NEUTRAL)*0xA)<<(kPWM_Module_0*4))| //Submodule A Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
			(uint16_t)(((PhaseB==BLDC_SIGNAL_NEUTRAL)*0xA)<<(kPWM_Module_1*4))| //Submodule B Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
			(uint16_t)(((PhaseC==BLDC_SIGNAL_NEUTRAL)*0xA)<<(kPWM_Module_2*4))  //Submodule C Software Controlled Output 45 = PWMB (field 0)  Submodule A Software Controlled Output 23 =A (field 1) 
		);

		
		pwmBaseAddress->MASK=(
		
		(
			(uint16_t)(
			((PhaseA==BLDC_SIGNAL_NEUTRAL)*kPWM_Control_Module_0)|
			((PhaseB==BLDC_SIGNAL_NEUTRAL)*kPWM_Control_Module_1)|
			((PhaseC==BLDC_SIGNAL_NEUTRAL)*kPWM_Control_Module_2)
			)<<4 
		 )|
			
		(//INVERT PWM DISABLE
			(uint16_t)(
			((PhaseA==BLDC_SIGNAL_PWM)*kPWM_Control_Module_0)|
			((PhaseB==BLDC_SIGNAL_PWM)*kPWM_Control_Module_1)|
			((PhaseC==BLDC_SIGNAL_PWM)*kPWM_Control_Module_2)
			)<<4 
		)

		);
	

 		//XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicHigh, kXBARA1_OutputFlexpwm1ExtForce); 
} 
 
void setBldcAlign(Bldc_TypeDef* bldcBase){
	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicLow, bldcBase->OutputFlexpwmExtForce);
	//AH=0 AL=0	BH=0 BL=1	CH=P CL=!P
	setBldcSignal(bldcBase, BLDC_SIGNAL_PWM, BLDC_SIGNAL_LOW, BLDC_SIGNAL_LOW);
	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicHigh, bldcBase->OutputFlexpwmExtForce);
	bldcBase->commutateIndex=STEP1;

}
void setBldcStop(Bldc_TypeDef* bldcBase){
	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicLow, bldcBase->OutputFlexpwmExtForce);
	//AH=0 AL=0	BH=0 BL=0	CH=0 CL=0
	setBldcSignal(bldcBase, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_NEUTRAL);
 	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicHigh, bldcBase->OutputFlexpwmExtForce);
	bldcBase->commutateIndex=STEP1;
}
void setBldcBreak(Bldc_TypeDef* bldcBase){    
	
	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicLow, bldcBase->OutputFlexpwmExtForce);
	//AH=0 AL=1	BH=0 BL=1	CH=0 CL=1
	setBldcSignal(bldcBase, BLDC_SIGNAL_LOW, BLDC_SIGNAL_LOW, BLDC_SIGNAL_LOW);
	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicHigh, bldcBase->OutputFlexpwmExtForce);
	bldcBase->commutateIndex=STEP1;
}
void bldcCommutator(Bldc_TypeDef* bldcBase){
	
	bldcBase->commutateIndex%=6;
	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicLow, bldcBase->OutputFlexpwmExtForce);
	if(bldcBase->bldcSpinDir==BLDC_CW)
    switch( bldcBase->commutateIndex) {
    
        case STEP1:
        //AH=0 AL=0	BH=P BL=!P	CH=0 CL=1
        setBldcSignal(bldcBase, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_PWM, BLDC_SIGNAL_LOW);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpA_Channel, bldcBase->acmpN_Channel); //Rising
        break;
        
        case STEP2:
        //AH=P AL=!P	BH=0 BL=0	CH=0 CL=1
        setBldcSignal(bldcBase, BLDC_SIGNAL_PWM, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_LOW);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpN_Channel, bldcBase->acmpB_Channel); //Falling
        break;
                
        case STEP3:
        //AH=P AL=!P	BH=0 BL=1	CH=0 CL=0
        setBldcSignal(bldcBase, BLDC_SIGNAL_PWM, BLDC_SIGNAL_LOW, BLDC_SIGNAL_NEUTRAL);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpC_Channel, bldcBase->acmpN_Channel); //Rising
        break;
                
        case STEP4:
        //AH=0 AL=0	BH=0 BL=1	CH=P CL=!P
        setBldcSignal(bldcBase, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_LOW, BLDC_SIGNAL_PWM);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpN_Channel, bldcBase->acmpA_Channel); //Falling
        break;
                
        case STEP5:
        //AH=0 AL=1	BH=0 BL=0	CH=P CL=!P
        setBldcSignal(bldcBase, BLDC_SIGNAL_LOW, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_PWM);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpB_Channel, bldcBase->acmpN_Channel); //Rising
        break;
    
        case STEP6:
        //AH=0 AL=1	BH=P BL=!P	CH=0 CL=0
        setBldcSignal(bldcBase, BLDC_SIGNAL_LOW, BLDC_SIGNAL_PWM, BLDC_SIGNAL_NEUTRAL);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpN_Channel, bldcBase->acmpC_Channel); //Falling
        break;

 

        default:
        break;
    }
	else
		switch( bldcBase->commutateIndex) {
    
        case STEP1:
        //AH=0 AL=0	BH=P BL=!P	CH=0 CL=1
        setBldcSignal(bldcBase, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_PWM, BLDC_SIGNAL_LOW);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpN_Channel, bldcBase->acmpA_Channel); //Rising
        break;
        
				case STEP2:
        //AH=0 AL=1	BH=P BL=!P	CH=0 CL=0
        setBldcSignal(bldcBase, BLDC_SIGNAL_LOW, BLDC_SIGNAL_PWM, BLDC_SIGNAL_NEUTRAL);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpC_Channel, bldcBase->acmpN_Channel); //Falling
        break;
							
        case STEP3:
        //AH=0 AL=1	BH=0 BL=0	CH=P CL=!P
        setBldcSignal(bldcBase, BLDC_SIGNAL_LOW, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_PWM);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpN_Channel, bldcBase->acmpB_Channel); //Rising
        break;
				
				case STEP4:
        //AH=0 AL=0	BH=0 BL=1	CH=P CL=!P
        setBldcSignal(bldcBase, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_LOW, BLDC_SIGNAL_PWM);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpA_Channel, bldcBase->acmpN_Channel); //Falling
        break;
                
				case STEP5:
        //AH=P AL=!P	BH=0 BL=1	CH=0 CL=0
        setBldcSignal(bldcBase, BLDC_SIGNAL_PWM, BLDC_SIGNAL_LOW, BLDC_SIGNAL_NEUTRAL);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpN_Channel, bldcBase->acmpC_Channel); //Rising
        break;
               			
								
        case STEP6:
        //AH=P AL=!P	BH=0 BL=0	CH=0 CL=1
        setBldcSignal(bldcBase, BLDC_SIGNAL_PWM, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_LOW);
        CMP_SetInputChannels(bldcBase->CMP, bldcBase->acmpB_Channel, bldcBase->acmpN_Channel); //Falling
        break;

 

        default:
        break;
    }
		
			XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicHigh, bldcBase->OutputFlexpwmExtForce);
			bldcBase->commutateIndex++;

}
 
uint32_t calcBldcRpm(uint32_t rpmSep,uint32_t preTime){
	uint32_t calcRpm=0;
	calcRpm=((float)((float)rpmSep/SEPERATOR_STEP_PER_CYCLE)/(float)((float)getDifferentialTimeMs(preTime)/1000.0f))*60;
	return calcRpm;
}
void setBldcDriverStatus(PWM_Type* pwmBaseAddress,bool status){
/*
 	PWM_SetPwmForceOutputToZero(pwmBaseAddress,kPWM_Module_0,kPWM_PwmA, !status);
	PWM_SetPwmForceOutputToZero(pwmBaseAddress,kPWM_Module_0,kPWM_PwmB, !status);
	
	PWM_SetPwmForceOutputToZero(pwmBaseAddress,kPWM_Module_1,kPWM_PwmA, !status);
	PWM_SetPwmForceOutputToZero(pwmBaseAddress,kPWM_Module_1,kPWM_PwmB, !status);
	
	PWM_SetPwmForceOutputToZero(pwmBaseAddress,kPWM_Module_2,kPWM_PwmA, !status);
	PWM_SetPwmForceOutputToZero(pwmBaseAddress,kPWM_Module_2,kPWM_PwmB, !status);
	*/
	
	/* if(!status) {
	       // CRITICAL: Ensure VAL4 trigger stays enabled for ACMP window
        pwmBaseAddress->SM[kPWM_Module_0].TCTRL |= ((uint16_t)1U << 4);
        
    } else {	 
		 
		 
		       // CRITICAL: Restore VAL4 trigger (in case it was cleared)
        pwmBaseAddress->SM[kPWM_Module_0].VAL4 = 0;
        pwmBaseAddress->SM[kPWM_Module_0].TCTRL = ((uint16_t)1U << 4);
    }
	    // CRITICAL: Set LDOK to load the force values
        PWM_SetPwmLdok(pwmBaseAddress, 
            kPWM_Control_Module_0 | kPWM_Control_Module_1 | kPWM_Control_Module_2, 
            true);*/
		/* if(!status) {				
							XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicLow, SEPERATOR_BLDC_PWM_XBARA_EXT_FORCE_INDEX);
						setBldcSignal(pwmBaseAddress, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_NEUTRAL, BLDC_SIGNAL_NEUTRAL);
							XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicHigh, SEPERATOR_BLDC_PWM_XBARA_EXT_FORCE_INDEX);
			 
			 ddebug("\r\n W!");
			 
		 }*/
 
}
float checkBldcMotor(PWM_Type* pwmBaseAddress,void(*pwmSignalFunc)(BldcCommutationStepEnum,BldcSpinDirEnum),float (*currentReadFunc)(void),float (*inputVoltageReadFunc)(void)){
/*#define BLDC_CHECK_NUM_DATA_READ 500.0f
	#define BLDC_CHECK_DELAY_DATA_READ 100 
		#define BLDC_CHECK_DUTY 5 
	#define BLDC_MAX_RESISTANCE_TELORANCE_PER 10.0f
	
	setBldcDriverStatus(pwmBaseAddress,false);
	float preCurrentVal=0,currentAB=0,currentAC=0,currentBC=0, voltageVal=0;
	for(int i=0;i<BLDC_CHECK_NUM_DATA_READ;i++){
		preCurrentVal+=currentReadFunc();
		delay(BLDC_CHECK_DELAY_DATA_READ);
	}
	preCurrentVal/=BLDC_CHECK_NUM_DATA_READ;
	
	for(int i=0;i<BLDC_CHECK_NUM_DATA_READ;i++){
		voltageVal+=inputVoltageReadFunc();
		delay(BLDC_CHECK_DELAY_DATA_READ);
	}
	voltageVal/=BLDC_CHECK_NUM_DATA_READ;
 
	
	pwmSignalFunc(STEP3,0);//AB
	setBldcDriverStatus(pwmBaseAddress,true);
	setBldcDutyCycle(pwmBaseAddress,(65535/100)*BLDC_CHECK_DUTY);//10% PWM
	delay(BLDC_CHECK_DELAY_DATA_READ);
	for(int i=0;i<BLDC_CHECK_NUM_DATA_READ;i++){
		currentAB+=currentReadFunc();
		delay(BLDC_CHECK_DELAY_DATA_READ);
	}
	currentAB/=BLDC_CHECK_NUM_DATA_READ;
	setBldcDriverStatus(pwmBaseAddress,false);
	delay(5000);
	
	pwmSignalFunc(STEP2,0);//AC
	setBldcDriverStatus(pwmBaseAddress,true);
	delay(5000);
	for(int i=0;i<BLDC_CHECK_NUM_DATA_READ;i++){
		currentAC+=currentReadFunc();
		delay(BLDC_CHECK_DELAY_DATA_READ);
	}
	currentAC/=BLDC_CHECK_NUM_DATA_READ;
	setBldcDriverStatus(pwmBaseAddress,false);
	delay(5000);
	
	pwmSignalFunc(STEP1,0);//BC
	setBldcDriverStatus(pwmBaseAddress,true);
	delay(5000);
	for(int i=0;i<BLDC_CHECK_NUM_DATA_READ;i++){
		currentBC+=currentReadFunc();
		delay(BLDC_CHECK_DELAY_DATA_READ);
	}
	currentBC/=BLDC_CHECK_NUM_DATA_READ;
	setBldcDriverStatus(pwmBaseAddress,false);
	delay(5000);
	
	float insertedVoltage=(BLDC_CHECK_DUTY/100.0f)*voltageVal;
	
	//THE ADC MUST READ IN HIFH
	float R_AB=insertedVoltage/currentAB;
	float R_AC=insertedVoltage/currentAC;
	float R_BC=insertedVoltage/currentBC;
	float Rm=(R_AC+R_AB+R_BC)/3.0f;
	float pRm=Rm*(BLDC_MAX_RESISTANCE_TELORANCE_PER/100.0f);
	

	ddebug("\r\n Voltage: %f  insertedVoltage: %fZamp: %f  abA: %f acA: %f bcA: %f  Rab: %f Rac: %f Rbc: %f",voltageVal,insertedVoltage,preCurrentVal,currentAB,currentAC,currentBC,R_AB,R_AC,R_BC);

	setBldcDutyCycle(pwmBaseAddress,(65535/100)*0);//0% PWM
	setBldcDriverStatus(pwmBaseAddress,false);
	
	return ((fabsf(R_AB-Rm)<pRm)&&(fabsf(R_AC-Rm)<pRm)&&(fabsf(R_BC-Rm)<pRm))?Rm:0;
 */
 return 0;
}

void XbarGpioInit(void){
	// Initialize the XBAR module

	
 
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
    IOMUXC_SetPinMux(IOMUXC_GPIO_B1_03_XBAR1_INOUT17, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B1_03_XBAR1_INOUT17, XBAR_PIN_CONF);

	  IOMUXC_SetPinMux(IOMUXC_GPIO_B0_15_XBAR1_INOUT13, 0U);
    IOMUXC_SetPinConfig(IOMUXC_GPIO_B0_15_XBAR1_INOUT13, XBAR_PIN_CONF);



	//The XBAR_INn and XBAR_OUTn signals (n=4 to 19) share the same IOs. The user needs to configure the corresponding IOMUXC_GPR_GPR6[IOMUXC_XBAR_DIR_SEL_n] bit to use either XBAR_IN or XBAR_OUT.
	IOMUXC_GPR->GPR6 = ((IOMUXC_GPR->GPR6 &
	(~(IOMUXC_GPR_GPR6_IOMUXC_XBAR_DIR_SEL_17_MASK ))) 
		| IOMUXC_GPR_GPR6_IOMUXC_XBAR_DIR_SEL_17(0x01U) 
	);

	IOMUXC_GPR->GPR6 = ((IOMUXC_GPR->GPR6 &
	(~(IOMUXC_GPR_GPR6_IOMUXC_XBAR_DIR_SEL_13_MASK ))) 
		| IOMUXC_GPR_GPR6_IOMUXC_XBAR_DIR_SEL_13(0x01U) 
	);

	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputFlexpwm1Pwm1OutTrig01, kXBARA1_OutputIomuxXbarInout17);
	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputFlexpwm1Pwm1OutTrig01, kXBARA1_OutputIomuxXbarInout13);


}
void setBldcStatus(Bldc_TypeDef* bldcBase,bool status){
	bldcBase->bldcStatus=status;
	//static bool isInitiated=false;

	bldcBase->closedLoopStatus=status;
	//setBldcDriverStatus(bldcBase,status);
	 if((bldcBase->currentRpm>100)&&!status){
		 
		 
	 }else{
		 
		 CMP_Enable(bldcBase->CMP,status);
	 }
	//
}
void bldcOpenLoop(Bldc_TypeDef* bldcBase){
	setBldcDutyCycle(bldcBase,bldcBase->openloopDutyCycle);//20%
	//setBldcDriverStatus(SEPERATOR_BLDC_PWM_BASE_ADDR,true);
	bldcBase->closedLoopStatus=false;
	CMP_Enable(bldcBase->CMP, false);

	setBldcAlign(bldcBase);
	delay(bldcBase->openLoopAlignTime);
	for(int i=bldcBase->openLoopInitialDelay;i>100;i-=bldcBase->openLoopSpeedStep){
		bldcCommutator(bldcBase);
		delayU(i);
	}
	setBldcStop(bldcBase);
 
}
 
void bldcIRQFunc(Bldc_TypeDef* bldcBase){
	  if ((CMP_GetStatusFlags(bldcBase->CMP) & kCMP_OutputRisingEventFlag)==kCMP_OutputRisingEventFlag) {
		bldcBase->rpmChecker=0;
		//revStatusLed();
		if(bldcBase->closedLoopStatus){
 
			CMP_Enable(bldcBase->CMP, false);
			bldcCommutator(bldcBase);
			CMP_Enable(bldcBase->CMP, true);
 
		}
		
		if(bldcBase->rpmStepIndexer++>(bldcBase->stepPerCycle*bldcBase->caclRpmEveryCycle)){//Rpm Calc every X cycle
 
			bldcBase->currentRpm=calcBldcRpm(bldcBase->rpmStepIndexer,bldcBase->preTimeRpmCalculator);
			getMs(&bldcBase->preTimeRpmCalculator);
			bldcBase->rpmStepIndexer=0;
			
			if((bldcBase->currentRpm>bldcBase->SwitchPwmInRpm)&&!bldcBase->frequencySwitchStatus&&bldcBase->closedLoopStatus){
				bldcBase->frequencySwitchStatus=true;
				setBldcFrequency(bldcBase,bldcBase->highFreq,bldcBase->currentDutyCycle);
			}
 
		}
		
  }
	CMP_ClearStatusFlags(bldcBase->CMP, kCMP_OutputRisingEventFlag|kCMP_OutputFallingEventFlag);
	
}

void bldcCheckCounterUp(Bldc_TypeDef* bldcBase){
			bldcBase->rpmChecker++;
}
void checkBldcRuning(Bldc_TypeDef* bldcBase){
	
	if(bldcBase->rpmChecker>200){
		bldcBase->currentRpm=0;
		//ddebug("\r\nBLDC STOP");
		bldcBase->rpmChecker=200;
	}
}
float checkBldc(Bldc_TypeDef* bldcBase){
	CMP_Enable(SEPERATOR_BLDC_ZC_ACMP_BASE,false);
	return 0;// checkBldcMotor(SEPERATOR_BLDC_PWM_BASE_ADDR,seperatorBldcCommutateManual,getSepCurrentShunt_Sensor,getOutputVoltage);
 
}
void alertBldc(Bldc_TypeDef* bldcBase){
/* #define ALERT_DELAY 60000
	setBldcDriverStatus(SEPERATOR_BLDC_PWM_BASE_ADDR,true);
	setBldcFrequency(SEPERATOR_BLDC_PWM_BASE_ADDR,800,SEPERATOR_BLDC_PWM_SRC_CLK_FREQ,SEPERATOR_BLDC_PWM_DEAD_TIME,65535/2);
	
	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicLow, SEPERATOR_BLDC_PWM_XBARA_EXT_FORCE_INDEX);
  setBldcSignal(SEPERATOR_BLDC_PWM_BASE_ADDR, BLDC_SIGNAL_PWM, BLDC_SIGNAL_PWM, BLDC_SIGNAL_LOW);
	XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicHigh, SEPERATOR_BLDC_PWM_XBARA_EXT_FORCE_INDEX);
	
	for(int i=0;i<3;i++){
		 	setSeperatorBldcDutyCycle(65535/(15-i));
			delay(ALERT_DELAY+i*10000);
			setSeperatorBldcDutyCycle(0);
		 	delay((ALERT_DELAY+i*10000)/2);
	 }
		setSeperatorBldcDutyCycle(0);
	 	setBldcFrequency(SEPERATOR_BLDC_PWM_BASE_ADDR,SEPERATOR_BLDC_START_PWM_FREQUENCE,SEPERATOR_BLDC_PWM_SRC_CLK_FREQ,SEPERATOR_BLDC_PWM_DEAD_TIME,0);*/
}
void delayU1(uint32_t tick) {
volatile uint32_t i=0;
	for(i=0;i<(tick);i++);
}
static const int sine_table[360] = {
		33338,33910,34481,35052,35622,36192,36760,37327,37892,38456,
		39019,39579,40137,40694,41247,41798,42347,42892,43434,43973,
		44509,45041,45570,46094,46614,47131,47642,48150,48652,49150,
		49643,50130,50613,51090,51561,52026,52486,52940,53387,53829,
		54264,54692,55114,55528,55936,56337,56731,57117,57496,57867,
		58231,58587,58935,59276,59608,59932,60247,60554,60853,61144,
		61425,61698,61962,62217,62463,62701,62929,63148,63357,63557,
		63748,63930,64102,64264,64417,64560,64694,64817,64931,65036,
		65130,65215,65289,65354,65409,65454,65489,65514,65529,65533,
		65529,65514,65489,65454,65409,65354,65289,65215,65130,65036,
		64931,64817,64694,64560,64417,64264,64102,63930,63748,63557,
		63357,63148,62929,62701,62463,62217,61962,61698,61425,61144,
		60853,60554,60247,59932,59608,59276,58935,58587,58231,57867,
		57496,57117,56731,56337,55936,55528,55114,54692,54264,53829,
		53387,52940,52486,52026,51561,51090,50613,50130,49643,49150,
		48652,48150,47642,47131,46614,46094,45570,45041,44509,43973,
		43434,42892,42347,41798,41247,40694,40137,39579,39019,38456,
		37892,37327,36760,36192,35622,35052,34481,33910,33338,32766,
		32195,31623,31052,30481,29911,29341,28773,28206,27641,27077,
		26514,25954,25396,24839,24286,23735,23186,22641,22099,21560,
		21024,20492,19963,19439,18919,18402,17891,17383,16881,16383,
		15890,15403,14920,14443,13972,13507,13047,12593,12146,11704,
		11269,10841,10419,10005,9597,9196,8802,8416,8037,7666,
		7302,6946,6598,6257,5925,5601,5286,4979,4680,4389,
		4108,3835,3571,3316,3070,2832,2604,2385,2176,1976,
		1785,1603,1431,1269,1116,973,839,716,602,497,
		403,318,244,179,124,79,44,19,4,0,
		4,19,44,79,124,179,244,318,403,497,
		602,716,839,973,1116,1269,1431,1603,1785,1976,
		2176,2385,2604,2832,3070,3316,3571,3835,4108,4389,
		4680,4979,5286,5601,5925,6257,6598,6946,7302,7666,
		8037,8416,8802,9196,9597,10005,10419,10841,11269,11704,
		12146,12593,13047,13507,13972,14443,14920,15403,15890,16383,
		16881,17383,17891,18402,18919,19439,19963,20492,21024,21560,
		22099,22641,23186,23735,24286,24839,25396,25954,26514,27077,
		27641,28206,28773,29341,29911,30481,31052,31623,32195
};
void openLoopFOC(Bldc_TypeDef* bldcBase) {
	
 
	
	  bldcBase->closedLoopStatus = false;
    CMP_Enable(bldcBase->CMP, false);
		
		XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicLow, bldcBase->OutputFlexpwmExtForce);
		//50.8.46 Software Controlled Output Register (SWCOUT)  WE Fill it once .
		bldcBase->PWM->SWCOUT =(0x55);//55 for B to LOW Driver   0xAA For A to LOW
		//50.8.47 PWM Source Select Register (DTSRCSEL)   
		bldcBase->PWM->DTSRCSEL =(0);
		bldcBase->PWM->MASK=(0 ); 
		XBARA_SetSignalsConnection(XBARA1, kXBARA1_InputLogicHigh, bldcBase->OutputFlexpwmExtForce);
	
			float SINE_A = 0,SINE_B = 120,SINE_C = 240;
	
	  #define FOC_TORQUE 0.15f
		float speed=0;
		while(1) {  
			


			// Increment angles
			SINE_A = SINE_A + speed;// (adcGetValueByChannelIndex(CONTROL_BY_VOLTAGE_ADC_INDEX)/50);
			SINE_B = SINE_A + 120;
			SINE_C = SINE_B + 120;

			// Keep values 0-359
			if (SINE_A >= 360) SINE_A = 0;
			if (SINE_B >= 360) SINE_B -= 360;
			if (SINE_C >= 360) SINE_C -= 360;

			// Get PWM values from table (NO sin() calculation!)
			/*int SINE_A_PWM = sine_table[SINE_A];
			int SINE_B_PWM = sine_table[SINE_B];
			int SINE_C_PWM = sine_table[SINE_C];
*/
			/*
			
			 SINE_A = sinf(SINE_A*M_PI/180.0f)*32767.0f+32767;  //Multiply by PI and divide by 180 in order to pass from degrees to radians
			 SINE_B = sinf(SINE_B*M_PI/180.0f)*32767.0f+32767;  //Multiply by 127.5 and add 127.5 in order to keep the range between 0-255
			 SINE_C = sinf(SINE_C*M_PI/180.0f)*32767.0f+32767;  //Sine values between -1 and 1 are placed between 0-255 for PWM. 
*/
			int SINE_A_PWM = sin((double)SINE_A*M_PI/180)*32767+32767;  //Multiply by PI and divide by 180 in order to pass from degrees to radians
			int SINE_B_PWM = sin((double)SINE_B*M_PI/180)*32767+32767;  //Multiply by 127.5 and add 127.5 in order to keep the range between 0-255
			int SINE_C_PWM = sin((double)SINE_C*M_PI/180)*32767+32767;  //Sine values between -1 and 1 are placed between 0-255 for PWM. 





			setBldcDutyCyclePhase(bldcBase, 
													SINE_A_PWM * FOC_TORQUE, 
													SINE_B_PWM * FOC_TORQUE, 
													SINE_C_PWM * FOC_TORQUE
													);
													
													
/*
			setBldcDutyCyclePhase(bldcBase, 
													SINE_A * FOC_TORQUE, 
													SINE_B * FOC_TORQUE, 
													SINE_C * FOC_TORQUE
													);
					*/
			//ddebug("\r\n vale:%f",speed);
			//delayU1(10000);
			osDelay(OS_TICK_FREQ/4000);
			osThreadYield();
			speed+=0.0001f;
			if(speed>5)break;
			
    }
   setBldcDutyCycle(bldcBase,bldcBase->openloopDutyCycle); 
   setBldcStop(bldcBase);
}
bool setBldcRpm(Bldc_TypeDef* bldcBase,uint16_t rpm){
 

	if(rpm<2500){
		bldcBase->rpmSetpoint=0;
		setBldcStatus(bldcBase,false);
		setBldcStop(bldcBase);
		return true;
	}
	/*if(rpm<3500){
		return true;
	}*/
 
	 if(bldcBase->bldcStatus==false){
		//alertSepBldc();
		 //	bldcOpenLoop(bldcBase);
		 if(bldcBase->currentRpm<100) openLoopFOC(bldcBase);
		  setBldcStatus(bldcBase,true);
		
	}
	 
/*	if(rpm<5000){
		bldcBase->rpmSetpoint=5000;
	}else{*/
		bldcBase->rpmSetpoint=rpm;
//	}
	
	return true;
}
void bldcSpeedControlLoop(Bldc_TypeDef* bldcBase){
 
	static bool isLoopReset=false;
	
	checkBldcRuning(bldcBase);
	
	bldcCheckCounterUp(bldcBase);
	if(!bldcBase->bldcStatus){
		bldcBase->Integral=0;
		if(!isLoopReset){
			isLoopReset=true;
			setBldcDutyCycle(bldcBase,0);
		}
		return;
	}
	isLoopReset=false;
	/* setBldcDutyCycle(bldcBase, calculatePiRpmBldc(bldcBase->currentRpm,bldcBase->rpmSetpoint,&bldcBase->Integral, 
                                 bldcBase->PID_P, bldcBase->PID_I, bldcBase->PID_DT, 65535/2,
                                 65535, 0,
                                 bldcBase->inputVoltageReadFunc(),    // Your actual battery voltage measurement
                                 bldcBase->motorKV, 
                                 bldcBase->MotorResistance,
                                 bldcBase->currentReadFunc()));*/
 setBldcDutyCycle(bldcBase,bldcBase->rpmSetpoint); 
	
	

}




void sepSpeedControlLoop(void){
	
	bldcSpeedControlLoop(&SEPERATOR_BLDC);
	bldcSpeedControlLoop(&FOP_BLDC);
	bldcSpeedControlLoop(&STARTER_BLDC);
}
//*****************************SEPERATOR BLDC FUNCTIONS*****************************
void SEPERATOR_BLDC_ZC_ACMP_IRQ_HANDLER(void){
	bldcIRQFunc(&SEPERATOR_BLDC);
}

bool getSepBldcStatus(void){
	return SEPERATOR_BLDC.bldcStatus;
}
void setSeparatorGateDriverStatus(bool status){



}	
bool requestSeparatorRpm(uint16_t rpm){
	return setBldcRpm(&SEPERATOR_BLDC,rpm);
}
uint32_t getSeparatorRpm(void){
	return SEPERATOR_BLDC.currentRpm;
}
//*****************************FOP BLDC FUNCTIONS*****************************
void FOP_BLDC_ZC_ACMP_IRQ_HANDLER(void){
	bldcIRQFunc(&FOP_BLDC);
}

bool getFopBldcStatus(void){
	return FOP_BLDC.bldcStatus;
}

void setFopGateDriverStatus(bool status){



}	
bool requestFopRpm(uint16_t rpm){
	return setBldcRpm(&FOP_BLDC,rpm);
}
uint32_t getFopRpm(void){
	return FOP_BLDC.currentRpm;
}

//*****************************STARTER BLDC FUNCTIONS*****************************
void STARTER_BLDC_ZC_ACMP_IRQ_HANDLER(void){
	bldcIRQFunc(&STARTER_BLDC);
}

bool getStarterBldcStatus(void){
	return STARTER_BLDC.bldcStatus;
}

void setStarterGateDriverStatus(bool status){



}	
bool requestStarterRpm(uint16_t rpm){
	return setBldcRpm(&STARTER_BLDC,rpm);
}
uint32_t getStarterRpm(void){
	return STARTER_BLDC.currentRpm;
}

void printBldcValues(void){
 
	 ddebug("\r\nRPM:%d  RPM Setpoint:%d  Amp:%f  VoltIn: %f",getStarterRpm(),STARTER_BLDC.rpmSetpoint,STARTER_BLDC.currentReadFunc(),STARTER_BLDC.inputVoltageReadFunc());
 
		  
}
 

//*****************************DC TO DC 28V FUNCTIONS*****************************

/*void pwmDcDc28vInit(PWM_Type* pwmBaseAddress, uint8_t moduleIndex, uint32_t pwmFreq, uint32_t srcClock, uint32_t deadTime){
 
    pwm_signal_param_t pwmSignal[2];
    pwm_module_control_t controlModuleIndex = (1U << moduleIndex);
    
    pwm_config_t pwmConfig;
    
    // Get default configuration
    PWM_GetDefaultConfig(&pwmConfig);

    // Configure PWM settings
    pwmBaseAddress->MASK = 0xFFFF;
    pwmConfig.reloadLogic = kPWM_ReloadPwmFullCycle;
    pwmConfig.reloadFrequency = kPWM_LoadEveryOportunity;
    pwmConfig.pairOperation = kPWM_ComplementaryPwmA;

    // Calculate the prescaler BEFORE PWM_Init
    uint32_t effectiveClock = srcClock;
    uint32_t periodCount = (effectiveClock / pwmFreq);
    
    while (periodCount > 65535U) {
        pwmConfig.prescale++;
        if (pwmConfig.prescale > 7) {
            ddebug("\r\nDesired frequency is too low\n");
            return;
        }
        effectiveClock = srcClock / (1U << pwmConfig.prescale);
        periodCount = effectiveClock / pwmFreq;
    }

    ddebug("\r\nPrescaler: %d, Effective Clock: %u Hz, Period Count: %u\n", 
           pwmConfig.prescale, effectiveClock, periodCount);

    // Initialize PWM with correct prescaler
    if (PWM_Init(pwmBaseAddress, moduleIndex, &pwmConfig) == kStatus_Fail){
        ddebug("\r\nDC DC PWM initialization failed\n");
        return;
    }

    // Enable fault override control
    pwmBaseAddress->FCTRL |= PWM_FCTRL_FLVL(0xF);
    pwmBaseAddress->FCTRL |= PWM_FCTRL_FAUTO(0xF);
    pwmBaseAddress->FSTS = 0xF;
    pwmBaseAddress->SM[0].DISMAP[0] = 0xFFFF;

    // Calculate deadtime
    deadTime = ((uint64_t)effectiveClock * deadTime) / 1000000000;
    ddebug("\r\nDeadtime count: %u\n", deadTime);

    // Configure PWM signals
    pwmSignal[0].pwmChannel       = kPWM_PwmA;
    pwmSignal[0].level            = kPWM_HighTrue;
    pwmSignal[0].dutyCyclePercent = 50;
    pwmSignal[0].deadtimeValue    = 0;
    pwmSignal[0].faultState       = kPWM_PwmFaultState0;
    pwmSignal[0].pwmchannelenable = true;

    pwmSignal[1].pwmChannel       = kPWM_PwmB;
    pwmSignal[1].level            = kPWM_HighTrue;
    pwmSignal[1].dutyCyclePercent = 0;
    pwmSignal[1].deadtimeValue    = 0;
    pwmSignal[1].faultState       = kPWM_PwmFaultState0;
    pwmSignal[1].pwmchannelenable = true;

    // Setup PWM
    PWM_SetupPwm(pwmBaseAddress, moduleIndex, pwmSignal, 2, 
                 kPWM_SignedCenterAligned, pwmFreq, effectiveClock);

    // ===== CRITICAL FIX: Manually configure center-aligned registers =====
    
    int16_t init = (int16_t)pwmBaseAddress->SM[moduleIndex].INIT;
    int16_t val1 = (int16_t)pwmBaseAddress->SM[moduleIndex].VAL1;
    int16_t period = val1 - init;
    int16_t centerPoint = (init + val1) / 2;  // Should be close to 0
    
    // For 50% duty cycle at initialization
    int16_t halfPulse = period / 4;  // 50% duty = period/2, so half of that = period/4
    
    // Set VAL2/VAL3 for PWM_A (symmetric around center)
    pwmBaseAddress->SM[moduleIndex].VAL2 = centerPoint - halfPulse;
    pwmBaseAddress->SM[moduleIndex].VAL3 = centerPoint + halfPulse;
    
    // Set VAL4/VAL5 for PWM_B (same as PWM_A for complementary operation)
    pwmBaseAddress->SM[moduleIndex].VAL4 = centerPoint - halfPulse;
    pwmBaseAddress->SM[moduleIndex].VAL5 = centerPoint + halfPulse;
    
    // Configure CTRL2 for complementary operation
    pwmBaseAddress->SM[moduleIndex].CTRL2 |= PWM_CTRL2_INDEP(0);  // 0 = complementary mode
    
    // Set deadtime registers
    pwmBaseAddress->SM[moduleIndex].DTCNT0 = deadTime;
    pwmBaseAddress->SM[moduleIndex].DTCNT1 = deadTime;

    // Debug output
    ddebug("\r\nAfter manual configuration:\n");
    ddebug("\r\n  INIT: %d\n", init);
    ddebug("\r\n  VAL1: %d\n", val1);
    ddebug("\r\n  VAL2: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL2);
    ddebug("\r\n  VAL3: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL3);
    ddebug("\r\n  VAL4: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL4);
    ddebug("\r\n  VAL5: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL5);
    ddebug("\r\n  Period: %d\n", period);
    ddebug("\r\n  Center: %d, HalfPulse: %d\n", centerPoint, halfPulse);
    ddebug("\r\n  CTRL2: 0x%04X\n", pwmBaseAddress->SM[moduleIndex].CTRL2);

    // Set LDOK to load all configurations
    PWM_SetPwmLdok(pwmBaseAddress, controlModuleIndex, true);

    // Start the PWM timer
    PWM_StartTimer(pwmBaseAddress, controlModuleIndex);
    
    ddebug("\r\nPWM initialized successfully at %u Hz\n", pwmFreq);
}
*/
void pwmDcDc28vInit(PWM_Type* pwmBaseAddress, uint8_t moduleIndex, uint32_t pwmFreq, uint32_t srcClock, uint32_t deadTime){
 
    pwm_signal_param_t pwmSignal[2];
    pwm_module_control_t controlModuleIndex = (1U << moduleIndex);
    
    pwm_config_t pwmConfig;
    
    // Get default configuration
    PWM_GetDefaultConfig(&pwmConfig);

    // Configure PWM settings
    pwmBaseAddress->MASK = 0xFFFF; // Mask all channels initially
    pwmConfig.reloadLogic = kPWM_ReloadPwmFullCycle;
    pwmConfig.reloadFrequency = kPWM_LoadEveryOportunity;
    pwmConfig.pairOperation = kPWM_ComplementaryPwmA;

    // Calculate the prescaler BEFORE PWM_Init
    uint32_t effectiveClock = srcClock;
    uint32_t periodCount = (effectiveClock / pwmFreq);
    
    while (periodCount > 65535U) {
        pwmConfig.prescale++;
        if (pwmConfig.prescale > 7) { // Maximum prescaler value
            ddebug("\r\nDesired frequency is too low\n");
            return;
        }
        effectiveClock = srcClock / (1U << pwmConfig.prescale);
        periodCount = effectiveClock / pwmFreq;
    }

    ddebug("\r\nPrescaler: %d, Effective Clock: %u Hz, Period Count: %u\n", 
           pwmConfig.prescale, effectiveClock, periodCount);

    // Initialize PWM with correct prescaler
    if (PWM_Init(pwmBaseAddress, moduleIndex, &pwmConfig) == kStatus_Fail){
        ddebug("\r\nDC DC PWM initialization failed\n");
        return;
    }

    // Enable fault override control
    pwmBaseAddress->FCTRL |= PWM_FCTRL_FLVL(0xF);
    pwmBaseAddress->FCTRL |= PWM_FCTRL_FAUTO(0xF);
    pwmBaseAddress->FSTS = 0xF; // Clear all fault status flags
    pwmBaseAddress->SM[0].DISMAP[0] = 0xFFFF;

    // Calculate deadtime with effective clock
   // deadTime = ((uint64_t)effectiveClock * deadTime) / 1000000000;
    
    //ddebug("\r\nDeadtime count: %u\n", deadTime);

    // Configure PWM_A signal
    pwmSignal[0].pwmChannel       = kPWM_PwmA;
    pwmSignal[0].level            = kPWM_HighTrue;
    pwmSignal[0].dutyCyclePercent = 50;
    pwmSignal[0].deadtimeValue    = deadTime;
    pwmSignal[0].faultState       = kPWM_PwmFaultState0;
    pwmSignal[0].pwmchannelenable = true;

    // Configure PWM_B signal (required for complementary mode setup)
    pwmSignal[1].pwmChannel       = kPWM_PwmB;
    pwmSignal[1].level            = kPWM_HighTrue;
    pwmSignal[1].dutyCyclePercent = 0;
    pwmSignal[1].deadtimeValue    = deadTime;
    pwmSignal[1].faultState       = kPWM_PwmFaultState0;
    pwmSignal[1].pwmchannelenable = true;

    // Setup PWM with effective clock frequency
    PWM_SetupPwm(pwmBaseAddress, moduleIndex, pwmSignal, 2, 
                 kPWM_SignedCenterAligned, pwmFreq, effectiveClock);

    // Debug: Print register values after setup
   /* ddebug("\r\nAfter PWM_SetupPwm:\n");
    ddebug("\r\n  INIT: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].INIT);
    ddebug("\r\n  VAL1: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL1);
    ddebug("\r\n  VAL2: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL2);
    ddebug("\r\n  VAL3: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL3);
    ddebug("\r\n  VAL4: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL4);
    ddebug("\r\n  VAL5: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL5);
    ddebug("\r\n  Period: %d\n", (int16_t)(pwmBaseAddress->SM[moduleIndex].VAL1 - 
                                        pwmBaseAddress->SM[moduleIndex].INIT));*/

    // Set LDOK to load registers from buffer
    PWM_SetPwmLdok(pwmBaseAddress, controlModuleIndex, true);

    // Start the PWM timer
    PWM_StartTimer(pwmBaseAddress, controlModuleIndex);
    
   // ddebug("PWM initialized successfully at %u Hz\n", pwmFreq);
}
/*void pwmDcDc28vInit(PWM_Type* pwmBaseAddress,uint8_t moduleIndex,uint32_t pwmFreq,uint32_t srcClock,uint32_t deadTime){
 
	pwm_signal_param_t pwmSignal[2];

	pwm_module_control_t controlModuleIndex=(1U<<moduleIndex);
	
	pwm_config_t pwmConfig;
	
	//pwmConfig.enableDebugMode = false;
	//pwmConfig.enableWait = false;
	//pwmConfig.reloadSelect = kPWM_LocalReload;
	//pwmConfig.clockSource = kPWM_BusClock;
	//pwmConfig.prescale = kPWM_Prescale_Divide_1;
	//pwmConfig.initializationControl = kPWM_Initialize_LocalSync;
	//pwmConfig.forceTrigger = kPWM_Force_Local;
	//pwmConfig.reloadFrequency = kPWM_LoadEveryOportunity;
	//pwmConfig.reloadLogic = kPWM_ReloadImmediate;
	//pwmConfig.pairOperation = kPWM_Independent;


	 
	PWM_GetDefaultConfig(&pwmConfig);

	pwmBaseAddress->MASK = 0xFFFF; // Mask all channels
	//pwmConfig.reloadLogic = kPWM_ReloadPwmFullCycle;
	
pwmConfig.reloadLogic = kPWM_ReloadPwmFullCycle;
pwmConfig.reloadFrequency = kPWM_LoadEveryOportunity;  // Verify this is set
	
	pwmConfig.pairOperation   = kPWM_ComplementaryPwmA;//kPWM_Independent;//
 

	//	pwmConfig.forceTrigger=kPWM_Force_External;


	if (PWM_Init(pwmBaseAddress, moduleIndex, &pwmConfig) == kStatus_Fail){
			ddebug("DC DC PWM initialization failed\n");
			return ;
	}

 

	// Enable fault override control
	pwmBaseAddress->FCTRL |= PWM_FCTRL_FLVL(0xF); // Override all faults for all submodules
	pwmBaseAddress->FCTRL |= PWM_FCTRL_FAUTO(0xF); // Auto fault clear for all submodules

	// Clear all fault status flags
	pwmBaseAddress->FSTS = 0xF; // Clear all fault status flags
	pwmBaseAddress->SM[0].DISMAP[0] = 0xFFFF;
 
	// Calculate the prescaler and the mod value
	while (((srcClock / (pwmConfig.prescale + 1)) / pwmFreq) > 65535U) {
			pwmConfig.prescale++;
			if (pwmConfig.prescale > 7) { // Maximum prescaler value is 7 for this hardware
					ddebug("\r\nDesired frequency is too low\n");
					return;
			}
	}

	srcClock = srcClock / (pwmConfig.prescale + 1);

	// Set deadtime count, we set this to about 650ns 
	deadTime = ((uint64_t)srcClock * deadTime) / 1000000000;
 
	pwmSignal[0].pwmChannel       = kPWM_PwmA;
	pwmSignal[0].level            = kPWM_HighTrue;//kPWM_HighTrue
	pwmSignal[0].dutyCyclePercent = 50;
	pwmSignal[0].deadtimeValue    = 0;
	pwmSignal[0].faultState       = kPWM_PwmFaultState0;
	pwmSignal[0].pwmchannelenable = true;

	pwmSignal[1].pwmChannel = kPWM_PwmB;
	pwmSignal[1].level      = kPWM_HighTrue;
	pwmSignal[1].dutyCyclePercent = 0;
	pwmSignal[1].deadtimeValue    = 0;
	pwmSignal[1].faultState       = kPWM_PwmFaultState0;
	pwmSignal[1].pwmchannelenable = true;

	// Configuration

	//################################################################CAUTION################################################################
	//for next board you have to set A to High And B to Low For dead bound work ok and also VAL4 is not work to find middle of pwm now !



	PWM_SetupPwm(pwmBaseAddress, moduleIndex, pwmSignal, 2, kPWM_SignedCenterAligned, pwmFreq,srcClock);
 
// Enable deadtime on both PWM_A and PWM_B
//pwmBaseAddress->SM[moduleIndex].OCTRL |= (PWM_OCTRL_PWMA_IN(1) | PWM_OCTRL_PWMB_IN(1));


//pwmBaseAddress->SM[moduleIndex].DTCNT0 = 1;  // Rising edge delay
//pwmBaseAddress->SM[moduleIndex].DTCNT1 = 1;  // Falling edge delay


	//PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL3=PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL5/2; 
	//PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].VAL3=200; 
	
	//Set the load okay bit for all submodules to load registers from their buffer
	PWM_SetPwmLdok(pwmBaseAddress, controlModuleIndex , true);

	//Start the PWM generation from Submodules
	PWM_StartTimer(pwmBaseAddress,controlModuleIndex);
ddebug("INIT: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].INIT);
ddebug("VAL0: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL0);
ddebug("VAL1: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL1);
ddebug("VAL2: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL2);
ddebug("VAL3: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL3);
ddebug("VAL4: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL4);
ddebug("VAL5: %d\n", (int16_t)pwmBaseAddress->SM[moduleIndex].VAL5);	//PWM_OutputTriggerEnable
	//PWM_BASE_ADDR->SM[SEPERATOR_BLDC_A_MODULE_INDEX].TCTRL= (((uint16_t)1U << (uint16_t)kPWM_ValueRegister_0));//|((uint16_t)(1U<<14))|((uint16_t)(1U<<12));//bit15= PWAOT0=>0b - Route the PWM_OUT_TRIG0 signal to PWM_OUT_TRIG0 port / 1b - Route the PWMA output to the PWM_OUT_TRIG0 port

}

*/


void setDcToDcFreqDuty(uint32_t frequency, uint16_t duty,bool reset){
 
	PWM_UpdatePwmDutycycleHighAccuracy(DC_DC_28_PWM_BASE_ADDR, DC_DC_28_A_MODULE_INDEX, kPWM_PwmA, kPWM_SignedCenterAligned, (uint16_t)(((float)duty/1000.0f)*65534.0f));
 
	PWM_SetPwmLdok(
		DC_DC_28_PWM_BASE_ADDR,
		DC_DC_28_A_CONTROL_MODULE_INDEX,
		true 
	); 
			
}
 /*void setDcToDcFreqDuty(uint32_t frequency, uint16_t duty, bool reset){
    
    PWM_Type *base = DC_DC_28_PWM_BASE_ADDR;
    uint8_t subModule = DC_DC_28_A_MODULE_INDEX;
    
    // Get PWM period
    int16_t init = base->SM[subModule].INIT;
    int16_t val1 = base->SM[subModule].VAL1;
    uint16_t period = val1 - init;
    
    // Calculate center point
    int16_t centerPoint = init + (period / 2);
    
    // Calculate half pulse width (duty: 0-1000 => 0-100%)
    uint16_t pulseWidth = (period * duty) / 1000;
    int16_t halfPulse = pulseWidth / 2;
    
    // Only update VAL2 and VAL3 for PWM_A
    // PWM_B will automatically be complementary
    base->SM[subModule].VAL2 = centerPoint - halfPulse;  // PWM_A rising edge
    base->SM[subModule].VAL3 = centerPoint + halfPulse;  // PWM_A falling edge
    
    // Load the new values
    PWM_SetPwmLdok(DC_DC_28_PWM_BASE_ADDR, 
                   DC_DC_28_A_CONTROL_MODULE_INDEX, 
                   true);
}
 
*/

/*void setDcToDcFreqDuty(uint32_t frequency, uint16_t duty, bool reset){
    
    PWM_Type *base = DC_DC_28_PWM_BASE_ADDR;
    uint8_t subModule = DC_DC_28_A_MODULE_INDEX;
    
    // Wait for counter to reach a safe update point (e.g., VAL1 - end of up-count)
    // This ensures the update happens at a consistent point in the cycle
    while(base->SM[subModule].VAL0 < (base->SM[subModule].VAL1 - 10)) {
        // Wait until near the end of up-count
    }
    
    // Get PWM period
    int16_t init = base->SM[subModule].INIT;
    int16_t val1 = base->SM[subModule].VAL1;
    uint16_t period = val1 - init;
    
    // Calculate center point
    int16_t centerPoint = init + (period / 2);
    
    // Calculate half pulse width
    uint16_t pulseWidth = (period * duty) / 1000;
    int16_t halfPulse = pulseWidth / 2;
    
    // Update VAL registers
    base->SM[subModule].VAL2 = centerPoint - halfPulse;
    base->SM[subModule].VAL3 = centerPoint + halfPulse;
    
    // Load immediately after writing
    PWM_SetPwmLdok(DC_DC_28_PWM_BASE_ADDR, 
                   DC_DC_28_A_CONTROL_MODULE_INDEX, 
                   true);
}*/
//********************************* MAIN INITIALIZE ********************************
void initializeHardware(void){

	BOARD_ConfigMPU();
	BOARD_BootClockRUN_528M();  
	CLOCK_EnableClock(kCLOCK_Iomuxc);   
	
	gpio_pin_config_t OUT_GPIO_CONFIG = {
	.direction = kGPIO_DigitalOutput, 
	.outputLogic = 0U,
	.interruptMode = kGPIO_NoIntmode
	};
	
	gpio_pin_config_t IN_GPIO_CONFIG = {
	.direction = kGPIO_DigitalInput, 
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
	
			
			
	#if RPM_OUT_EN
 
 
			IOMUXC_SetPinMux(RPM_OUTN_FNC, 0U); 

			IOMUXC_SetPinConfig(RPM_OUTN_FNC,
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

			GPIO_PinInit(RPM_OUTN_PORT, RPM_OUTN_PIN, &OUT_GPIO_CONFIG);
			GPIO_PinWrite(RPM_OUTN_PORT,RPM_OUTN_PIN,false);
	#endif


	#if IGNITION_SW_EN
 
 
			IOMUXC_SetPinMux(IGNITION_SW_FNC, 0U); 

			IOMUXC_SetPinConfig(IGNITION_SW_FNC,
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

			GPIO_PinInit(IGNITION_SW_PORT, IGNITION_SW_PIN, &OUT_GPIO_CONFIG);
			GPIO_PinWrite(IGNITION_SW_PORT,IGNITION_SW_PIN,false);
	#endif
		
	#if FUEL_VALVE_EN
 
 
			IOMUXC_SetPinMux(FUEL_VALVE_FNC, 0U); 

			IOMUXC_SetPinConfig(FUEL_VALVE_FNC,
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

			GPIO_PinInit(FUEL_VALVE_PORT, FUEL_VALVE_PIN, &OUT_GPIO_CONFIG);
			GPIO_PinWrite(FUEL_VALVE_PORT,FUEL_VALVE_PIN,false);
	#endif	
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
			setDcDc10VEnStatus(false);
	
	#endif
			
	

	#if DC_DC_28_EN
	
	
		CLOCK_EnableClock(kCLOCK_Iomuxc);    
				 
		uint32_t DCDC_PWM_PIN_CONF= 
		(
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b111)|	 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b11)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	   //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled)
		);


		IOMUXC_SetPinMux(DC_DC_28_A_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(DC_DC_28_A_HIGH_FNC,DCDC_PWM_PIN_CONF); 
		
		IOMUXC_SetPinMux(DC_DC_28_A_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(DC_DC_28_A_LOW_FNC,DCDC_PWM_PIN_CONF); 
 
 
		pwmDcDc28vInit(DC_DC_28_PWM_BASE_ADDR,DC_DC_28_A_MODULE_INDEX,DC_DC_28_PWM_FREQUENCE,DC_DC_28_PWM_SRC_CLK_FREQ,DC_DC_28_PWM_DEAD_TIME);
	
	
	#endif
	#if OIL_PRESS_SW_EN
 
 
			IOMUXC_SetPinMux(OIL_PRESS_SW_FNC, 0U); 

			IOMUXC_SetPinConfig(OIL_PRESS_SW_FNC,
				IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
				IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
				IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
				IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
				IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
				IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
				IOMUXC_SW_PAD_CTL_PAD_PUS(0b11)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
				IOMUXC_SW_PAD_CTL_PAD_HYS(0b1)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
			); 
			//IOMUXC_GPR->GPR26 = ( (IOMUXC_GPR->GPR26 &(~(1<<9U))) |IOMUXC_GPR_GPR26_GPIO_MUX1_GPIO_SEL(0x00U) );

			GPIO_PinInit(OIL_PRESS_SW_PORT, OIL_PRESS_SW_PIN, &IN_GPIO_CONFIG);
			GPIO_ReadPinInput(OIL_PRESS_SW_PORT,OIL_PRESS_SW_PIN);
	
	#endif


	#if DC_DC_PG_10V_EN
 
 
			IOMUXC_SetPinMux(DC_TO_DC_10_V_PG_FNC, 0U); 

			IOMUXC_SetPinConfig(DC_TO_DC_10_V_PG_FNC,
				IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
				IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
				IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
				IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
				IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
				IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
				IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
				IOMUXC_SW_PAD_CTL_PAD_HYS(0b1)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
			); 
			//IOMUXC_GPR->GPR26 = ( (IOMUXC_GPR->GPR26 &(~(1<<9U))) |IOMUXC_GPR_GPR26_GPIO_MUX1_GPIO_SEL(0x00U) );

			GPIO_PinInit(DC_TO_DC_10_V_PG_PORT, DC_TO_DC_10_V_PG_PIN, &IN_GPIO_CONFIG);
			GPIO_ReadPinInput(DC_TO_DC_10_V_PG_PORT,DC_TO_DC_10_V_PG_PIN);
	
	#endif
	
	#if DC_DC_PG_5V_EN


		IOMUXC_SetPinMux(DC_TO_DC_5_V_PG_FNC, 0U); 

		IOMUXC_SetPinConfig(DC_TO_DC_5_V_PG_FNC,
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b1)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
		); 
		//IOMUXC_GPR->GPR26 = ( (IOMUXC_GPR->GPR26 &(~(1<<9U))) |IOMUXC_GPR_GPR26_GPIO_MUX1_GPIO_SEL(0x00U) );

		GPIO_PinInit(DC_TO_DC_5_V_PG_PORT, DC_TO_DC_5_V_PG_PIN, &IN_GPIO_CONFIG);
		GPIO_ReadPinInput(DC_TO_DC_5_V_PG_PORT,DC_TO_DC_5_V_PG_PIN);

#endif

	#if DC_DC_PG_3_3V_EN


		IOMUXC_SetPinMux(DC_TO_DC_3_3_V_PG_FNC, 0U); 

		IOMUXC_SetPinConfig(DC_TO_DC_3_3_V_PG_FNC,
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b1)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
		); 
		//IOMUXC_GPR->GPR26 = ( (IOMUXC_GPR->GPR26 &(~(1<<9U))) |IOMUXC_GPR_GPR26_GPIO_MUX1_GPIO_SEL(0x00U) );

		GPIO_PinInit(DC_TO_DC_3_3_V_PG_PORT, DC_TO_DC_3_3_V_PG_PIN, &IN_GPIO_CONFIG);
		GPIO_ReadPinInput(DC_TO_DC_3_3_V_PG_PORT,DC_TO_DC_3_3_V_PG_PIN);

#endif

	#if FUSE_CHECK_FOP_EN


		IOMUXC_SetPinMux(FUSE_CHECK_FOP_FNC, 0U); 

		IOMUXC_SetPinConfig(FUSE_CHECK_FOP_FNC,
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b1)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
		); 
		//IOMUXC_GPR->GPR26 = ( (IOMUXC_GPR->GPR26 &(~(1<<9U))) |IOMUXC_GPR_GPR26_GPIO_MUX1_GPIO_SEL(0x00U) );

		GPIO_PinInit(FUSE_CHECK_FOP_PORT, FUSE_CHECK_FOP_PIN, &IN_GPIO_CONFIG);
		GPIO_ReadPinInput(FUSE_CHECK_FOP_PORT,FUSE_CHECK_FOP_PIN);

#endif

	#if FUSE_CHECK_SEP_EN


		IOMUXC_SetPinMux(FUSE_CHECK_SEP_FNC, 0U); 

		IOMUXC_SetPinConfig(FUSE_CHECK_SEP_FNC,
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b1)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
		); 
		//IOMUXC_GPR->GPR26 = ( (IOMUXC_GPR->GPR26 &(~(1<<9U))) |IOMUXC_GPR_GPR26_GPIO_MUX1_GPIO_SEL(0x00U) );

		GPIO_PinInit(FUSE_CHECK_SEP_PORT, FUSE_CHECK_SEP_PIN, &IN_GPIO_CONFIG);
		GPIO_ReadPinInput(FUSE_CHECK_SEP_PORT,FUSE_CHECK_SEP_PIN);

#endif

	#if FUSE_CHECK_IGNITION_EN


		IOMUXC_SetPinMux(FUSE_CHECK_IGNITION_FNC, 0U); 

		IOMUXC_SetPinConfig(FUSE_CHECK_IGNITION_FNC,
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b1)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
		); 
	//	IOMUXC_GPR->GPR29 = ( (IOMUXC_GPR->GPR29 &(~(1<<22U))) |IOMUXC_GPR_GPR29_GPIO_MUX4_GPIO_SEL(0x00U) );
// IOMUXC_GPR->GPR14 |= (1U << 6);  // Enable GPIO function for EMC_22
/* IOMUXC_GPR->GPR26 |= (1U << 22);  // Clear bit 22 to disable EMC function
	IOMUXC_GPR->GPR27 |= (1U << 22);  // Clear bit 22 to disable EMC function
	 IOMUXC_GPR->GPR28 |= (1U << 22);  // Clear bit 22 to disable EMC function
		IOMUXC_GPR->GPR29 |= (1U << 22);  // Clear bit 22 to disable EMC function
	*/
 
		GPIO_PinInit(FUSE_CHECK_IGNITION_PORT, FUSE_CHECK_IGNITION_PIN, &IN_GPIO_CONFIG);
		GPIO_ReadPinInput(FUSE_CHECK_IGNITION_PORT,FUSE_CHECK_IGNITION_PIN);


		
		
#endif

	#if FUSE_CHECK_FUEL_VALVE_EN


		IOMUXC_SetPinMux(FUSE_CHECK_FUEL_FNC, 0U); 

		IOMUXC_SetPinConfig(FUSE_CHECK_FUEL_FNC,
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b101)|			 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b00)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	 //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b1)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled
		); 
		//IOMUXC_GPR->GPR26 = ( (IOMUXC_GPR->GPR26 &(~(1<<9U))) |IOMUXC_GPR_GPR26_GPIO_MUX1_GPIO_SEL(0x00U) );

		GPIO_PinInit(FUSE_CHECK_FUEL_VALVE_PORT, FUSE_CHECK_FUEL_VALVE_PIN, &IN_GPIO_CONFIG);
		GPIO_ReadPinInput(FUSE_CHECK_FUEL_VALVE_PORT,FUSE_CHECK_FUEL_VALVE_PIN);

#endif

		
	#if EXTERNAL_EEPROM_EN 
		externalEepromdrv->Uninitialize();
		externalEepromdrv->Initialize (NULL);
		externalEepromdrv->PowerControl (ARM_POWER_FULL);
		externalEepromdrv->Control      (ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_FAST);//ARM_I2C_BUS_SPEED_STANDARD
		externalEepromdrv->Control      (ARM_I2C_BUS_CLEAR, 0);
	#endif 
			
			

		
				 
	#if CURRENT_SENSOR_ACS_EN 
		currentSensorAcsdrv->Uninitialize();
		currentSensorAcsdrv->Initialize (NULL);
		currentSensorAcsdrv->PowerControl (ARM_POWER_FULL);
		currentSensorAcsdrv->Control      (ARM_I2C_BUS_SPEED, ARM_I2C_BUS_SPEED_STANDARD);//ARM_I2C_BUS_SPEED_STANDARD
		currentSensorAcsdrv->Control      (ARM_I2C_BUS_CLEAR, 0);
		
		delay(500);
		acsInit();
		 
	#endif 

	#if IMU_SENSOR_EN	
		//PIN_Configure (SD_CARD_CS_PORT,SD_CARD_CS_PIN,0,PIN_PINMODE_PULLDOWN,PIN_PINMODE_NORMAL);
		//GPIO_SetDir(SD_CARD_CS_PORT,SD_CARD_CS_PIN,1);
		imuSensordrv->Initialize(NULL);
		imuSensordrv->PowerControl(ARM_POWER_FULL);
		imuSensordrv->Control(ARM_SPI_MODE_MASTER | ARM_SPI_CPOL1_CPHA1 | ARM_SPI_MSB_LSB | ARM_SPI_SS_MASTER_UNUSED | ARM_SPI_DATA_BITS(8), 200000);
/*while(1){
	imuSensordrv->Send("5659",5);
delay(500);
}*/

	#endif
	

 
 	#if CIT_TEMP_EN 
 	if (!adcInitHardwareByChannelIndex(CIT_TEMP_ADC_INDEX)){
		ddebug("\r\n ADC INIT FAILED:CIT");
		while(1);
	}
	#endif
 	
	#if EGT_TEMP_EN 
 	if (!adcInitHardwareByChannelIndex(EGT_TEMP_ADC_INDEX)){
		ddebug("\r\n ADC INIT FAILED:EGT");
		while(1);
	}
	#endif
	
	#if CONTROL_BY_VOLTAGE_EN 
	if (!adcInitHardwareByChannelIndex(CONTROL_BY_VOLTAGE_ADC_INDEX)){
		ddebug("\r\n ADC INIT FAILED:CBV");
		while(1);
	}
	#endif
	
 	#if DC_TO_DC_VOLTAGE_IN_EN 
	if (!adcInitHardwareByChannelIndex(DC_TO_DC_VOLTAGE_IN_ADC_INDEX)){
		ddebug("\r\n ADC INIT FAILED:DCDC IN");
		while(1);
	}
	#endif
	
 	#if DC_TO_DC_VOLTAGE_OUT_EN 
	if (!adcInitHardwareByChannelIndex(DC_TO_DC_VOLTAGE_OUT_ADC_INDEX)){
		ddebug("\r\n ADC INIT FAILED:DCDC OUT");
		while(1);
	}
	#endif
	 
	#if CURRENT_SHUNT_FOP_SENSOR_EN 
	if (!adcInitHardwareByChannelIndex(CURRENT_SHUNT_FOP_ADC_INDEX)){
		ddebug("\r\n ADC INIT FAILED:SHUNT FOP");
		while(1);
	}
	#endif
	 	
	#if CURRENT_SHUNT_SEP_SENSOR_EN 
	if (!adcInitHardwareByChannelIndex(CURRENT_SHUNT_SEP_ADC_INDEX)){
		ddebug("\r\n ADC INIT FAILED:SHUNT SEP");
		while(1);
	}
	#endif
	
	
	
	#if SEP_BLDC_EN

	if(CLOCK_GetFreq(kCLOCK_IpgClk)!=SEPERATOR_BLDC_PWM_SRC_CLK_FREQ){
		while(true){
			
			ddebug("\r\n SEP IPG CLOCK NOT CORRECT! desire:%d  youset:%d",CLOCK_GetFreq(kCLOCK_IpgClk),SEPERATOR_BLDC_PWM_SRC_CLK_FREQ);
		}
		
	}
		CLOCK_EnableClock(kCLOCK_Iomuxc);    
		//FLEX PWM INIT 
		uint32_t SEP_PWM_PIN_CONF= 
		(
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b111)|	 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b11)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	   //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled)
		);


		IOMUXC_SetPinMux(SEPERATOR_BLDC_A_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_A_HIGH_FNC,SEP_PWM_PIN_CONF); 
		
		IOMUXC_SetPinMux(SEPERATOR_BLDC_A_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_A_LOW_FNC,SEP_PWM_PIN_CONF); 

		IOMUXC_SetPinMux(SEPERATOR_BLDC_B_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_B_HIGH_FNC,SEP_PWM_PIN_CONF); 
		
		IOMUXC_SetPinMux(SEPERATOR_BLDC_B_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_B_LOW_FNC,SEP_PWM_PIN_CONF); 

		IOMUXC_SetPinMux(SEPERATOR_BLDC_C_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_C_HIGH_FNC,SEP_PWM_PIN_CONF);
		
		IOMUXC_SetPinMux(SEPERATOR_BLDC_C_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(SEPERATOR_BLDC_C_LOW_FNC,SEP_PWM_PIN_CONF); 
		
		
		pwmBldcInit(&SEPERATOR_BLDC);
		 
		 
		//ACMP INIT 
		acmpBldcInit(&SEPERATOR_BLDC);	
		CMP_SetInputChannels(SEPERATOR_BLDC.CMP,SEPERATOR_BLDC.acmpA_Channel,SEPERATOR_BLDC.acmpN_Channel);//Rising
		
		//XBARA INIT 
		xbaraBldcInit(&SEPERATOR_BLDC);
		setBldcStatus(&SEPERATOR_BLDC,false);
 

	#endif
 
 
 	#if FOP_BLDC_EN
	
		CLOCK_EnableClock(kCLOCK_Iomuxc);    
		if(CLOCK_GetFreq(kCLOCK_IpgClk)!=FOP_BLDC_PWM_SRC_CLK_FREQ){
		while(true){
			
			ddebug("\r\n FOP IPG CLOCK NOT CORRECT! desire:%d  youset:%d",CLOCK_GetFreq(kCLOCK_IpgClk),FOP_BLDC_PWM_SRC_CLK_FREQ);
		}
		
	}
		CLOCK_EnableClock(kCLOCK_Iomuxc);    
		//FLEX PWM INIT 
		uint32_t FOP_PWM_PIN_CONF= 
		(
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b111)|	 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b11)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	   //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled)
		);


		IOMUXC_SetPinMux(FOP_BLDC_A_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(FOP_BLDC_A_HIGH_FNC,FOP_PWM_PIN_CONF); 
		
		IOMUXC_SetPinMux(FOP_BLDC_A_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(FOP_BLDC_A_LOW_FNC,FOP_PWM_PIN_CONF); 

		IOMUXC_SetPinMux(FOP_BLDC_B_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(FOP_BLDC_B_HIGH_FNC,FOP_PWM_PIN_CONF); 
		
		IOMUXC_SetPinMux(FOP_BLDC_B_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(FOP_BLDC_B_LOW_FNC,FOP_PWM_PIN_CONF); 

		IOMUXC_SetPinMux(FOP_BLDC_C_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(FOP_BLDC_C_HIGH_FNC,FOP_PWM_PIN_CONF);
		
		IOMUXC_SetPinMux(FOP_BLDC_C_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(FOP_BLDC_C_LOW_FNC,FOP_PWM_PIN_CONF); 
		
		
		pwmBldcInit(&FOP_BLDC);
		 
		 
		//ACMP INIT 
		acmpBldcInit(&FOP_BLDC);	
		CMP_SetInputChannels(FOP_BLDC.CMP,FOP_BLDC.acmpA_Channel,FOP_BLDC.acmpN_Channel);//Rising
		
		//XBARA INIT 
		xbaraBldcInit(&FOP_BLDC);
		setBldcStatus(&FOP_BLDC,false);
	
	
	#endif
	
	#if STARTER_BLDC_EN
 
				CLOCK_EnableClock(kCLOCK_Iomuxc);    
		if(CLOCK_GetFreq(kCLOCK_IpgClk)!=STARTER_BLDC_PWM_SRC_CLK_FREQ){
		while(true){
			
			ddebug("\r\n STARTER IPG CLOCK NOT CORRECT! desire:%d  youset:%d",CLOCK_GetFreq(kCLOCK_IpgClk),STARTER_BLDC_PWM_SRC_CLK_FREQ);
		}
		 
	}
		CLOCK_EnableClock(kCLOCK_Iomuxc);    
		//FLEX PWM INIT 
		uint32_t STARTER_PWM_PIN_CONF= 
		(
			IOMUXC_SW_PAD_CTL_PAD_SRE(0)|  		 //0b0..Slow Slew Rate  0b1..Fast Slew Rate
			IOMUXC_SW_PAD_CTL_PAD_DSE(0b111)|	 //0b000..output driver disabled;   0b001..R0(150 Ohm @ 3.3V, 260 Ohm@1.8V)  0b010..R0/2   0b011..R0/3   0b100..R0/4   0b101..R0/5   0b110..R0/6   0b111..R0/7
			IOMUXC_SW_PAD_CTL_PAD_SPEED(0b11)| //0b00..low(50MHz)   0b01..medium(100MHz)   0b10..fast(150MHz)   0b11..max(200MHz)
			IOMUXC_SW_PAD_CTL_PAD_ODE(0b0)|		 //0b0..Open Drain Disabled  0b1..Open Drain Enabled
			IOMUXC_SW_PAD_CTL_PAD_PKE(1)|			 //0b0..Pull/Keeper Disabled   0b1..Pull/Keeper Enabled
			IOMUXC_SW_PAD_CTL_PAD_PUE(1)|			 //0b0..Keeper   0b1..Pull
			IOMUXC_SW_PAD_CTL_PAD_PUS(0b0)|	   //0b00..100K Ohm Pull Down  0b01..47K Ohm Pull Up   0b10..100K Ohm Pull Up   0b11..22K Ohm Pull Up
			IOMUXC_SW_PAD_CTL_PAD_HYS(0b00)    //0b0..Hysteresis Disabled   0b1..Hysteresis Enabled)
		);


		IOMUXC_SetPinMux(STARTER_BLDC_A_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(STARTER_BLDC_A_HIGH_FNC,STARTER_PWM_PIN_CONF); 
		
		IOMUXC_SetPinMux(STARTER_BLDC_A_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(STARTER_BLDC_A_LOW_FNC,STARTER_PWM_PIN_CONF); 

		IOMUXC_SetPinMux(STARTER_BLDC_B_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(STARTER_BLDC_B_HIGH_FNC,STARTER_PWM_PIN_CONF); 
		
		IOMUXC_SetPinMux(STARTER_BLDC_B_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(STARTER_BLDC_B_LOW_FNC,STARTER_PWM_PIN_CONF); 

		IOMUXC_SetPinMux(STARTER_BLDC_C_HIGH_FNC, 0U); 
		IOMUXC_SetPinConfig(STARTER_BLDC_C_HIGH_FNC,STARTER_PWM_PIN_CONF);
		
		IOMUXC_SetPinMux(STARTER_BLDC_C_LOW_FNC, 0U); 
		IOMUXC_SetPinConfig(STARTER_BLDC_C_LOW_FNC,STARTER_PWM_PIN_CONF); 
		
		
		pwmBldcInit(&STARTER_BLDC);
		 
		 
		//ACMP INIT 
		acmpBldcInit(&STARTER_BLDC);	
		CMP_SetInputChannels(STARTER_BLDC.CMP,STARTER_BLDC.acmpA_Channel,STARTER_BLDC.acmpN_Channel);//Rising
		
		//XBARA INIT 
		xbaraBldcInit(&STARTER_BLDC);
		setBldcStatus(&STARTER_BLDC,false);
	#endif





	#if CAN_LINK_EN
 
    CAN1_InitPins();
    CAN1_InitFreq();
    
    canLinkDriver->Initialize(canLinkSignalUnitEvent, canLinkObjectEvent);
    canLinkDriver->PowerControl(ARM_POWER_FULL);
    canLinkDriver->SetMode(ARM_CAN_MODE_INITIALIZATION);
    canLinkDriver->SetBitrate(
		
			ARM_CAN_BITRATE_NOMINAL, 50000U,
			ARM_CAN_BIT_PROP_SEG(5U) |
			ARM_CAN_BIT_PHASE_SEG1(2U) |
			ARM_CAN_BIT_PHASE_SEG2(2U) |
			ARM_CAN_BIT_SJW(2U)
			
		);
    
		

		for (int i = 0U; i < canLinkDriver->GetCapabilities ().num_objects; i++) {                                          // Find first available object for receive and transmit
			if      ((rx_obj_idx == 0xFFFFFFFFU) && (canLinkDriver->ObjectGetCapabilities (i).rx == 1U)) { rx_obj_idx = i; }
			else if ((tx_obj_idx == 0xFFFFFFFFU) && (canLinkDriver->ObjectGetCapabilities (i).tx == 1U)) { tx_obj_idx = i; break; }
		}
		if ((rx_obj_idx == 0xFFFFFFFFU) || (tx_obj_idx == 0xFFFFFFFFU)) { 
			ddebug("\r\n Fail to Init CAN");
			while(1);
		}

		// Use exact ID filters instead of range filters
    canLinkDriver->ObjectSetFilter(rx_obj_idx, ARM_CAN_FILTER_ID_EXACT_ADD, 128, 0);
    canLinkDriver->ObjectSetFilter(rx_obj_idx, ARM_CAN_FILTER_ID_EXACT_ADD, 129, 0);
    canLinkDriver->ObjectSetFilter(rx_obj_idx, ARM_CAN_FILTER_ID_EXACT_ADD, 130, 0);
    canLinkDriver->ObjectSetFilter(rx_obj_idx, ARM_CAN_FILTER_ID_EXACT_ADD, 150, 0);
    canLinkDriver->ObjectSetFilter(rx_obj_idx, ARM_CAN_FILTER_ID_EXACT_ADD, 160, 0);
    canLinkDriver->ObjectSetFilter(rx_obj_idx, ARM_CAN_FILTER_ID_EXACT_ADD, 170, 0);
    // Add more IDs as needed for your application
    
    canLinkDriver->ObjectSetFilter(rx_obj_idx, ARM_CAN_FILTER_ID_EXACT_ADD, 2000, 0);
    canLinkDriver->ObjectSetFilter(rx_obj_idx, ARM_CAN_FILTER_ID_EXACT_ADD, 2001, 0);
    canLinkDriver->ObjectSetFilter(rx_obj_idx, ARM_CAN_FILTER_ID_EXACT_ADD, 2010, 0);
    canLinkDriver->ObjectSetFilter(rx_obj_idx, ARM_CAN_FILTER_ID_EXACT_ADD, 2020, 0);

		ddebug("\r\nCan ObjectConfigure: %d",canLinkDriver->ObjectConfigure(tx_obj_idx, ARM_CAN_OBJ_TX));                 // Configure transmit object
		ddebug("\r\nCan ObjectConfigure2: %d",canLinkDriver->ObjectConfigure(rx_obj_idx, ARM_CAN_OBJ_RX));                 // Configure receive object
		ddebug("\r\nCan SetMode: %d",canLinkDriver->SetMode (ARM_CAN_MODE_NORMAL));                              				 // Activate normal operation mode

 
    
	#endif

	


  
	setDcDc10VEnStatus(true);
 
	XbarGpioInit();
 
}








