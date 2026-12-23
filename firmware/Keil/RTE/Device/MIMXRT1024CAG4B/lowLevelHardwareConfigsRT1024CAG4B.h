/* -------------------------------------------------------------------------- 
 * Copyright (c) 2013-2017 Arm Limited (or its affiliates). All 
 * rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * $Date:        20. November 2017
 * $Revision:    V2.0.0
 *
 * Project:      RTE Device Configuration for NXP LPC4000
 * -------------------------------------------------------------------------- */

//-------- <<< Use Configuration Wizard in Context Menu >>> --------------------

#ifndef __RTE_DEVICE_H
#define __RTE_DEVICE_H





// <e> UART1 (Universal asynchronous receiver transmitter)
#define RTE_USART1                       1

//   <o> U1_TX Pin <0=>Not used <1=>GPIO_AD_B0_12 
//   <i> UART1 Serial Output pin
#define RTE_USART1_TX_ID                 1
#if    (RTE_USART1_TX_ID == 0)
#define RTE_USART1_TX_PIN_EN             0
#elif  (RTE_USART1_TX_ID == 1)
#define RTE_USART1_TX_FUNC               IOMUXC_GPIO_AD_B0_06_LPUART1_TX 
#else
#error "Invalid U1_TX Pin Configuration!"
#endif
#ifndef RTE_USART1_TX_PIN_EN
#define RTE_USART1_TX_PIN_EN             1
#endif

//   <o> U1_RX Pin <0=>Not used <1=>GPIO_AD_B0_13  
//   <i> UART1 Serial Input pin
#define RTE_USART1_RX_ID                 1
#if    (RTE_USART1_RX_ID == 0)
#define RTE_USART1_RX_PIN_EN             0
#elif  (RTE_USART1_RX_ID == 1)
#define RTE_USART1_RX_FUNC               IOMUXC_GPIO_AD_B0_07_LPUART1_RX
#else
#error "Invalid U1_RX Pin Configuration!"
#endif
#ifndef RTE_USART1_RX_PIN_EN
#define RTE_USART1_RX_PIN_EN             1
#endif

//     <h> Modem Lines
//      <o> CTS <0=>Not used <1=>GPIO_AD_B0_14
#define RTE_USART1_CTS_ID                0
#if    (RTE_USART1_CTS_ID == 0)
#define RTE_USART1_CTS_PIN_EN            0
#elif  (RTE_USART1_CTS_ID == 1)
#define RTE_USART1_CTS_FUNC              IOMUXC_GPIO_AD_B0_14_LPUART1_CTS_B
#else
#error "Invalid U1_CTS Pin Configuration!"
#endif
#ifndef RTE_USART1_CTS_PIN_EN
#define RTE_USART1_CTS_PIN_EN            1
#endif
 
//       <o> RTS <0=>Not used <1=>GPIO_AD_B0_15
#define RTE_USART1_RTS_ID                0
#if    (RTE_USART1_RTS_ID == 0)
#define RTE_USART1_RTS_PIN_EN            0
#elif  (RTE_USART1_RTS_ID == 1)
#define RTE_USART1_RTS_FUNC              IOMUXC_GPIO_AD_B0_15_LPUART1_RTS_B
#else
#error "Invalid USART1_RTS Pin Configuration!"
#endif
#ifndef RTE_USART1_RTS_PIN_EN
#define RTE_USART1_RTS_PIN_EN            1
#endif

//     </h>

//   <e> DMA
//       <o1> Tx Channel     <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7
//       <o2> RX Channel    <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7

#define   RTE_USART1_DMA_EN           0
#define   RTE_USART1_DMA_TX_CH           0
#define   RTE_USART1_DMA_RX_CH           1

#if RTE_USART1_DMA_EN
#define RTE_USART1_DMA_TX_PERI_SEL    (uint8_t) kDmaRequestMuxLPUART1Tx
#define RTE_USART1_DMA_TX_DMAMUX_BASE DMAMUX
#define RTE_USART1_DMA_TX_DMA_BASE    DMA0

#define RTE_USART1_DMA_RX_PERI_SEL    (uint8_t) kDmaRequestMuxLPUART1Rx
#define RTE_USART1_DMA_RX_DMAMUX_BASE DMAMUX
#define RTE_USART1_DMA_RX_DMA_BASE    DMA0
#endif
//   </e> DMA

#if RTE_USART1
#define RTE_USART1_PIN_INIT           LPUART1_InitPins
#define RTE_USART1_PIN_DEINIT         LPUART1_DeinitPins
#endif

// </e>

 
 // <e> I2C1 (Inter-integrated Circuit Interface 1)
#define RTE_I2C1                       0

//   <o> I2C1 SCL  Pin <0=>Not used <1=>GPIO_AD_B1_00  <2=>GPIO_SD_B1_04 
//   <i> I2C1 SCL pin
#define RTE_I2C1_SCL_ID                 1
#if    (RTE_I2C1_SCL_ID == 0)
#define RTE_I2C1_SCL_PIN_EN             0
#elif  (RTE_I2C1_SCL_ID == 1)
#define RTE_I2C1_SCL_FUNC               IOMUXC_GPIO_AD_B1_00_LPI2C1_SCL 
#elif  (RTE_I2C1_SCL_ID == 2)
#define RTE_I2C1_SCL_FUNC               IOMUXC_GPIO_SD_B1_04_LPI2C1_SCL 
#else
#error "Invalid I2C1 SCL Pin Configuration!"
#endif
#ifndef RTE_I2C1_SCL_PIN_EN
#define RTE_I2C1_SCL_PIN_EN             1
#endif

//   <o> I2C1 SDA Pin <0=>Not used <1=>GPIO_AD_B1_15  <2=>GPIO_AD_B0_01
//   <i> I2C1 SDA pin
#define RTE_I2C1_SDA_ID                 1
#if    (RTE_I2C1_SDA_ID == 0)
#define RTE_I2C1_SDA_PIN_EN             0
#elif  (RTE_I2C1_SDA_ID == 1)
#define RTE_I2C1_SDA_FUNC               IOMUXC_GPIO_AD_B1_15_LPI2C1_SDA
#elif  (RTE_I2C1_SDA_ID == 2)
#define RTE_I2C1_SDA_FUNC               IOMUXC_GPIO_AD_B1_15_LPI2C1_SDA
#else
#error "Invalid I2C1 SDA Pin Configuration!"
#endif
#ifndef RTE_I2C1_SDA_PIN_EN
#define RTE_I2C1_SDA_PIN_EN             1
#endif

//   <e> DMA
//       <o1> Tx Channel     <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7
//       <o2> RX Channel    <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7

#define   RTE_I2C1_DMA_EN           0
#define   RTE_I2C1_DMA_TX_CH           0
#define   RTE_I2C1_DMA_RX_CH           1

#if RTE_I2C1_DMA_EN
#define RTE_I2C1_DMA_TX_PERI_SEL    (uint8_t) kDmaRequestMuxLPI2C1
#define RTE_I2C1_DMA_TX_DMAMUX_BASE DMAMUX
#define RTE_I2C1_DMA_TX_DMA_BASE    DMA0

#define RTE_I2C1_DMA_RX_PERI_SEL    (uint8_t) kDmaRequestMuxLPI2C1
#define RTE_I2C1_DMA_RX_DMAMUX_BASE DMAMUX
#define RTE_I2C1_DMA_RX_DMA_BASE    DMA0
#endif
//   </e> DMA

#if RTE_I2C1
#define RTE_I2C1_PIN_INIT           LPI2C1_InitPins
#define RTE_I2C1_PIN_DEINIT         LPI2C1_DeinitPins
#endif

// </e>






// <e> SPI1 (Serial Peripheral Interface 1)
#define RTE_SPI1                       0

/*
#define RTE_SPI1_MASTER_PCS_PIN_SEL     (kLPSPI_MasterPcs0)
#define RTE_SPI1_SLAVE_PCS_PIN_SEL      (kLPSPI_SlavePcs0)

*/
//<o> SPI1 CS To SCK Delay <10-10000:1000>
#define RTE_SPI1_PCS_TO_SCK_DELAY       1000
//<o> SPI1 SCK To CS Delay  <10-10000:1000>
#define RTE_SPI1_SCK_TO_PSC_DELAY       1000
//<o> SPI1 Between Transfer Delay  <10-10000:1000>
#define RTE_SPI1_BETWEEN_TRANSFER_DELAY 1000


//   <o> SPI1 SCK  Pin <0=>Not used <1=>GPIO_SD_B0_00  <2=>GPIO_EMC_27
//   <i> SPI1 SCK pin
#define RTE_SPI1_SCK_ID                 1
#if    (RTE_SPI1_SCK_ID == 0)
#define RTE_SPI1_SCK_PIN_EN             0
#elif  (RTE_SPI1_SCK_ID == 1)
#define RTE_SPI1_SCK_FUNC               IOMUXC_GPIO_SD_B0_00_LPSPI1_SCK 
#elif  (RTE_SPI1_SCK_ID == 2)
#define RTE_SPI1_SCK_FUNC               IOMUXC_GPIO_EMC_27_LPSPI1_SCK 
#else
#error "Invalid SPI1 SCK Pin Configuration!"
#endif
#ifndef RTE_SPI1_SCK_PIN_EN
#define RTE_SPI1_SCK_PIN_EN             1
#endif

//   <o> SPI1 SDO Pin <0=>Not used <1=>GPIO_SD_B0_02  <2=>GPIO_EMC_28
//   <i> SPI1 SDO pin
#define RTE_SPI1_SDO_ID                 1
#if    (RTE_SPI1_SDO_ID == 0)
#define RTE_SPI1_SDO_PIN_EN             0
#elif  (RTE_SPI1_SDO_ID == 1)
#define RTE_SPI1_SDO_FUNC               IOMUXC_GPIO_SD_B0_02_LPSPI1_SDO
#elif  (RTE_SPI1_SDO_ID == 2)
#define RTE_SPI1_SDO_FUNC               IOMUXC_GPIO_EMC_28_LPSPI1_SDO
#else
#error "Invalid SPI1 SDO Pin Configuration!"
#endif
#ifndef RTE_SPI1_SDO_PIN_EN
#define RTE_SPI1_SDO_PIN_EN             1
#endif

//   <o> SPI1 SDI Pin <0=>Not used <1=>GPIO_SD_B0_03  <2=>GPIO_EMC_29
//   <i> SPI1 SDI pin
#define RTE_SPI1_SDI_ID                 1
#if    (RTE_SPI1_SDI_ID == 0)
#define RTE_SPI1_SDI_PIN_EN             0
#elif  (RTE_SPI1_SDI_ID == 1)
#define RTE_SPI1_SDI_FUNC               IOMUXC_GPIO_SD_B0_03_LPSPI1_SDI
#elif  (RTE_SPI1_SDI_ID == 2)
#define RTE_SPI1_SDI_FUNC               IOMUXC_GPIO_EMC_29_LPSPI1_SDI
#else
#error "Invalid SPI1 SDI Pin Configuration!"
#endif
#ifndef RTE_SPI1_SDI_PIN_EN
#define RTE_SPI1_SDI_PIN_EN             1
#endif


//   <o> SPI1 CS0 Pin <0=>Not used <1=>GPIO_SD_B0_01  <2=>GPIO_EMC_30
//   <i> SPI1 CS0 pin
#define RTE_SPI1_CS0_ID                 1
#if    (RTE_SPI1_CS0_ID == 0)
#define RTE_SPI1_CS0_PIN_EN             0
#elif  (RTE_SPI1_CS0_ID == 1)
#define RTE_SPI1_CS0_FUNC               IOMUXC_GPIO_SD_B0_01_LPSPI1_PCS0
#elif  (RTE_SPI1_CS0_ID == 2)
#define RTE_SPI1_CS0_FUNC               IOMUXC_GPIO_EMC_30_LPSPI1_PCS0
#else
#error "Invalid SPI1 CS0 Pin Configuration!"
#endif
#ifndef RTE_SPI1_CS0_PIN_EN
#define RTE_SPI1_CS0_PIN_EN             1
#endif


//   <o> SPI1 CS1 Pin <0=>Not used <1=>GPIO_EMC_31 
//   <i> SPI1 CS1 pin
#define RTE_SPI1_CS1_ID                 0
#if    (RTE_SPI1_CS1_ID == 0)
#define RTE_SPI1_CS1_PIN_EN             0
#elif  (RTE_SPI1_CS1_ID == 1)
#define RTE_SPI1_CS1_FUNC               IOMUXC_GPIO_EMC_31_LPSPI1_PCS1
#else
#error "Invalid SPI1 CS1 Pin Configuration!"
#endif
#ifndef RTE_SPI1_CS1_PIN_EN
#define RTE_SPI1_CS1_PIN_EN             1
#endif

//   <o> SPI1 CS2 Pin <0=>Not used <1=>GPIO_EMC_40 
//   <i> SPI1 CS2 pin
#define RTE_SPI1_CS2_ID                 0
#if    (RTE_SPI1_CS2_ID == 0)
#define RTE_SPI1_CS2_PIN_EN             0
#elif  (RTE_SPI1_CS2_ID == 1)
#define RTE_SPI1_CS2_FUNC               IOMUXC_GPIO_EMC_40_LPSPI1_PCS2
#else
#error "Invalid SPI1 CS2 Pin Configuration!"
#endif
#ifndef RTE_SPI1_CS2_PIN_EN
#define RTE_SPI1_CS2_PIN_EN             1
#endif

//   <o> SPI1 CS3 Pin <0=>Not used <1=>GPIO_EMC_41 
//   <i> SPI1 CS3 pin
#define RTE_SPI1_CS3_ID                 0
#if    (RTE_SPI1_CS3_ID == 0)
#define RTE_SPI1_CS3_PIN_EN             0
#elif  (RTE_SPI1_CS3_ID == 1)
#define RTE_SPI1_CS3_FUNC               IOMUXC_GPIO_EMC_41_LPSPI1_PCS3
#else
#error "Invalid SPI1 CS3 Pin Configuration!"
#endif
#ifndef RTE_SPI1_CS3_PIN_EN
#define RTE_SPI1_CS3_PIN_EN             1
#endif

//   <e> DMA
//   <o1> Tx Channel    <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7
//   <o2> RX Channel    <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7

#define   RTE_SPI1_DMA_EN           0
#define   RTE_SPI1_DMA_TX_CH           0
#define   RTE_SPI1_DMA_RX_CH           1

#if RTE_SPI1_DMA_EN
#define RTE_SPI1_DMA_TX_PERI_SEL    (uint8_t) kDmaRequestMuxLPSPI1Tx
#define RTE_SPI1_DMA_TX_DMAMUX_BASE DMAMUX
#define RTE_SPI1_DMA_TX_DMA_BASE    DMA0

#define RTE_SPI1_DMA_RX_PERI_SEL    (uint8_t) kDmaRequestMuxLPSPI1Rx
#define RTE_SPI1_DMA_RX_DMAMUX_BASE DMAMUX
#define RTE_SPI1_DMA_RX_DMA_BASE    DMA0
#endif
//   </e> DMA

#if RTE_SPI1
#define RTE_SPI1_PIN_INIT           SPI1_InitPins
#define RTE_SPI1_PIN_DEINIT         SPI1_DeinitPins
#endif

// </e>







//<h> SEPERATOR BLDC 
 
 
 
 
//<h>FOC Sep PHA Current
//<o>Adc Index <0=>ADC0 <1=>ADC1  <2=>ADC2 <3=>ADC3 <4=>ADC4 <5=>ADC5 <6=>ADC6 <7=>ADC7
//</h>
#define FOC_SEP_PH_A_ADC_INDEX 12

//<h>FOC Sep PHB Current
//<o>Adc Index <0=>ADC0 <1=>ADC1  <2=>ADC2 <3=>ADC3 <4=>ADC4 <5=>ADC5 <6=>ADC6 <7=>ADC7
//</h>
#define FOC_SEP_PH_B_ADC_INDEX 11

//<h>FOC Sep PHA Current
//<o>Adc Index <0=>ADC0 <1=>ADC1  <2=>ADC2 <3=>ADC3 <4=>ADC4 <5=>ADC5 <6=>ADC6 <7=>ADC7
//</h>
#define FOC_SEP_PH_C_ADC_INDEX 9




//</h>


#define SEPERATOR_BLDC_PWM_BASE_ADDR PWM2
 
 #define SEPERATOR_BLDC_A_MODULE_INDEX kPWM_Module_0
#define SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX kPWM_Control_Module_0

#define SEPERATOR_BLDC_A_LOW_PORT GPIO3
#define SEPERATOR_BLDC_A_LOW_PIN 7U
#define SEPERATOR_BLDC_A_LOW_FNC IOMUXC_GPIO_EMC_39_FLEXPWM2_PWMB00

#define SEPERATOR_BLDC_A_HIGH_PORT GPIO3
#define SEPERATOR_BLDC_A_HIGH_PIN 6U
#define SEPERATOR_BLDC_A_HIGH_FNC IOMUXC_GPIO_EMC_38_FLEXPWM2_PWMA00


#define SEPERATOR_BLDC_B_MODULE_INDEX kPWM_Module_1
#define SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX kPWM_Control_Module_1

#define SEPERATOR_BLDC_B_LOW_PORT GPIO3
#define SEPERATOR_BLDC_B_LOW_PIN 5U
#define SEPERATOR_BLDC_B_LOW_FNC IOMUXC_GPIO_EMC_37_FLEXPWM2_PWMB01

#define SEPERATOR_BLDC_B_HIGH_PORT GPIO3
#define SEPERATOR_BLDC_B_HIGH_PIN 4U
#define SEPERATOR_BLDC_B_HIGH_FNC IOMUXC_GPIO_EMC_36_FLEXPWM2_PWMA01


#define SEPERATOR_BLDC_C_MODULE_INDEX kPWM_Module_2
#define SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX kPWM_Control_Module_2

#define SEPERATOR_BLDC_C_LOW_PORT GPIO2
#define SEPERATOR_BLDC_C_LOW_PIN 31U
#define SEPERATOR_BLDC_C_LOW_FNC IOMUXC_GPIO_EMC_31_FLEXPWM2_PWMB02

#define SEPERATOR_BLDC_C_HIGH_PORT GPIO2
#define SEPERATOR_BLDC_C_HIGH_PIN 30U
#define SEPERATOR_BLDC_C_HIGH_FNC IOMUXC_GPIO_EMC_30_FLEXPWM2_PWMA02







#define SEPERATOR_BLDC_PWM_OUT_XBARA_TRIGER kXBARB2_InputFlexpwm2Pwm1OutTrig01 // it must belong to XBARB only
#define SEPERATOR_BLDC_PWM_FORCEOUT_OUT_XBARA_TRIGER kXBARA1_OutputFlexpwm2ExtForce



#define SEPERATOR_BLDC_ZC_ACMP_BASE CMP3

#define SEPERATOR_BLDC_ZC_N_ACMP_PORT GPIO1
#define SEPERATOR_BLDC_ZC_N_ACMP_PIN 26U
#define SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL 5U
#define SEPERATOR_BLDC_ZC_N_ACMP_FUN IOMUXC_GPIO_AD_B1_10_GPIO1_IO26 //ACMP3 IN5

#define SEPERATOR_BLDC_ZC_A_ACMP_PORT GPIO1
#define SEPERATOR_BLDC_ZC_A_ACMP_PIN 15U
#define SEPERATOR_BLDC_ZC_A_ACMP_CHANNEL 1U
#define SEPERATOR_BLDC_ZC_A_ACMP_FUN IOMUXC_GPIO_AD_B0_15_GPIO1_IO15//ACMP3 IN1

#define SEPERATOR_BLDC_ZC_B_ACMP_PORT GPIO1
#define SEPERATOR_BLDC_ZC_B_ACMP_PIN 14U
#define SEPERATOR_BLDC_ZC_B_ACMP_CHANNEL 0U	
#define SEPERATOR_BLDC_ZC_B_ACMP_FUN IOMUXC_GPIO_AD_B0_14_GPIO1_IO14//ACMP3 IN0

#define SEPERATOR_BLDC_ZC_C_ACMP_PORT GPIO1
#define SEPERATOR_BLDC_ZC_C_ACMP_PIN 30U
#define SEPERATOR_BLDC_ZC_C_ACMP_CHANNEL 6U
#define SEPERATOR_BLDC_ZC_C_ACMP_FUN IOMUXC_GPIO_AD_B1_14_GPIO1_IO30//ACMP3 IN6


#define SEPERATOR_BLDC_ACMP_XBARA_SAMPLE kXBARA1_OutputAcmp1Sample



#define SEPERATOR_BLDC_QTMR_BASEADDR 											TMR1    
#define SEPERATOR_BLDC_COMMUTATE_QTMR_CHANNEL    				  kQTMR_Channel_0
#define SEPERATOR_BLDC_BEMF_SAFE_QTMR_CHANNEL     				kQTMR_Channel_1
#define SEPERATOR_BLDC_NO_EMF_FAILSAFE_QTMR_CHANNEL      	kQTMR_Channel_2
#define SEPERATOR_BLDC_RPM_QTMR_CHANNEL     						 	kQTMR_Channel_3
#define SEPERATOR_BLDC_QTMR_IRQ_ID     										TMR1_IRQn
#define SEPERATOR_BLDC_QTMR_IRQ_HANDLER 									TMR1_IRQHandler
#define SEPERATOR_BLDC_NO_EMF_FAILSAFE_FUNC 1



#define SEPERATOR_BLDC_QTMR_XBARA_COMMUTATE_FORCE_OUT   	kXBARA1_InputQtimer1Tmr0
#define SEPERATOR_BLDC_QTMR_XBARA_BEMF_SAFE							  kXBARB2_InputQtimer1Tmr1   // it must belong to XBARB only
 
 



//<h> Current Sensor 
	//<o>Address <0-10000:1>
	//<o1>I2c Index  <0=> I2C0 <1=> I2C1  <2=> I2C2
//</h>
#define CURRENT_SENS_I2C_ADDR 108//0xC0 by default
#define CURRENT_SENS_I2C_INDEX 2
 
//<e> 10v Dc to Dc
	//<o1>Drive Off Port <0=> PORT0 <1=> PORT1 <2=> PORT2 <3=> PORT3 <4=> PORT4
	//<o2>Drive Off Pin <0-32:1>
//</e>
#define DC_DC_EN_10V_EN 1
#define DC_DC_10V_EN_PORT GPIO2
#define DC_DC_10V_EN_PIN 12U
#define DC_DC_10V_EN_FNC IOMUXC_GPIO_EMC_12_GPIO2_IO12
 


//<h>RPM Sensor  
 
//</h>
#define RPM_SENSOR_P_PORT 0
#define RPM_SENSOR_P_PIN 8
#define RPM_SENSOR_P_FUNC 5

#define RPM_SENSOR_N_PORT 0
#define RPM_SENSOR_N_PIN 9
#define RPM_SENSOR_N_FUNC 5


//<h> ADC

//<h>CIT Temp Sensor  
//<o>Adc Index <0=>ADC0 <1=>ADC1  <2=>ADC2 <3=>ADC3 <4=>ADC4 <5=>ADC5 <6=>ADC6 <7=>ADC7
//</h>
#define CIT_TEMP_ADC_INDEX 4

//<h>EGT Sensor Temp  
//<o>Adc Index <0=>ADC0 <1=>ADC1  <2=>ADC2 <3=>ADC3 <4=>ADC4 <5=>ADC5 <6=>ADC6 <7=>ADC7 
//</h>
#define EGT_TEMP_ADC_INDEX 5

//<h>Control By VOltage   
//<o>Adc Index <0=>ADC0 <1=>ADC1  <2=>ADC2 <3=>ADC3 <4=>ADC4 <5=>ADC5 <6=>ADC6 <7=>ADC7
//</h>
#define CONTROL_BY_VOLTAGE_ADC_INDEX 1

 
//<h>Dc To Dc Voltage In   
//<o>Adc Index <0=>ADC0 <1=>ADC1  <2=>ADC2 <3=>ADC3 <4=>ADC4 <5=>ADC5 <6=>ADC6 <7=>ADC7 
//</h>
#define DC_TO_DC_VOLTAGE_IN_ADC_INDEX 8

//<h>Dc To Dc Voltage Out   
//<o>Adc Index <0=>ADC0 <1=>ADC1  <2=>ADC2 <3=>ADC3 <4=>ADC4 <5=>ADC5 <6=>ADC6 <7=>ADC7
//</h>
#define DC_TO_DC_VOLTAGE_OUT_ADC_INDEX 2




//</h>




//<h> Status LED
 
//</h> 
 
//<q> General Led
#define STATUS_LED_PORT GPIO3
#define STATUS_LED_PIN 21U
#define STATUS_LED_FNC IOMUXC_GPIO_SD_B1_01_GPIO3_IO21



//<h>Ignition Swith
		//<o> Port <0=> PORT0 <1=> PORT1 <2=> PORT2 <3=> PORT3 <4=> PORT4
		//<o1> Pin <0-32:1>
//</h> 
#define IGNITION_SW_PORT 2
#define IGNITION_SW_PIN 8
 
 
 //<h>Fuel Valve
		//<o> Port <0=> PORT0 <1=> PORT1 <2=> PORT2 <3=> PORT3 <4=> PORT4
		//<o1> Pin <0-32:1>
//</h> 
#define FUEL_VALVE_PORT 2
#define FUEL_VALVE_PIN 9
 


//<h>Oil Pressure Switch Input
	//<o> Port <0=> PORT0 <1=> PORT1 <2=> PORT2 <3=> PORT3 <4=> PORT4
	//<o1> Pin <0-32:1>
//</h> 
#define OIL_PRESS_SW_PORT 1
#define OIL_PRESS_SW_PIN 29


//<h>RPM Out
//<o>PWM PIN  <100=>P0_7(T2Mat1)  <101=>P2_4(T2Mat1) <102=>P4_29(T2Mat1) <203=>P0_8(T2Mat2) <204=>P2_3(T2Mat2) <305=>P0_9(T2Mat3) <306=>P2_2(T2Mat3)  <407=>P0_11(T3Mat1) <408=>P1_8(T3Mat1) <509=>P1_4(T3Mat2) <610=>P1_1(T3Mat3) <611=>P5_4(T3Mat3)  
//</h>
#define RPM_OUTN_TIMER_PINOUT 0

//<h> Debuging 
// <o> Debug Serial Index <1=> UART1 <2=> UART2 <3=> UART3  <4=> UART4
//</h>

#define   DEBUG_SERIAL_INDEX           1

#if (((DEBUG_SERIAL_INDEX==1)&&(RTE_UART1==0))||\
		 ((DEBUG_SERIAL_INDEX==2)&&(RTE_UART2==0))||\
		 ((DEBUG_SERIAL_INDEX==3)&&(RTE_UART3==0))||\
		 ((DEBUG_SERIAL_INDEX==4)&&(RTE_UART4==0))\
	)

//#error "This UART Not Configured for the Debug!"

#endif

 
 
//<h> CanLink 
// <o> CanLink Can Index <0=> CAN1  <1=> CAN2  


  //<h>Dc Can Link STB
	//<o2> Port <0=> PORT0 <1=> PORT1 <2=> PORT2 <3=> PORT3 <4=> PORT4
	//<o3> Pin <0-32:1>
//</h> 


//</h>

#define   CAN_LINK_CAN_INDEX           0
#define CAN_LINK_STB_PORT 0
#define CAN_LINK_STB_PIN 20
/*#if (((CAN_LINK_CAN_INDEX==0)&&(RTE_CAN_CAN1==0))||\
		 ((CAN_LINK_CAN_INDEX==1)&&(RTE_CAN_CAN2==0))\
		 )

	

 #error "This Can Not Configured for the Can Link!"

#endif*/
 


	
	
	
	/******************************************************************************************
**************************************** FLASH BOOT CONFIGS **************************************
*******************************************************************************************/
 
#include <stdint.h>
#include <stdbool.h>
#include "fsl_common.h"

/*! @name Driver version */
/*@{*/
/*! @brief XIP_BOARD driver version 2.0.1. */
#define FSL_XIP_BOARD_DRIVER_VERSION (MAKE_VERSION(2, 0, 1))
/*@}*/

/* FLEXSPI memory config block related defintions */
#define FLEXSPI_CFG_BLK_TAG     (0x42464346UL) // ascii "FCFB" Big Endian
#define FLEXSPI_CFG_BLK_VERSION (0x56010400UL) // V1.4.0
#define FLEXSPI_CFG_BLK_SIZE    (512)

/* FLEXSPI Feature related definitions */
#define FLEXSPI_FEATURE_HAS_PARALLEL_MODE 1

/* Lookup table related defintions */
#define CMD_INDEX_READ        0
#define CMD_INDEX_READSTATUS  1
#define CMD_INDEX_WRITEENABLE 2
#define CMD_INDEX_WRITE       4

#define CMD_LUT_SEQ_IDX_READ        0
#define CMD_LUT_SEQ_IDX_READSTATUS  1
#define CMD_LUT_SEQ_IDX_WRITEENABLE 3
#define CMD_LUT_SEQ_IDX_WRITE       9

#define CMD_SDR        0x01
#define CMD_DDR        0x21
#define RADDR_SDR      0x02
#define RADDR_DDR      0x22
#define CADDR_SDR      0x03
#define CADDR_DDR      0x23
#define MODE1_SDR      0x04
#define MODE1_DDR      0x24
#define MODE2_SDR      0x05
#define MODE2_DDR      0x25
#define MODE4_SDR      0x06
#define MODE4_DDR      0x26
#define MODE8_SDR      0x07
#define MODE8_DDR      0x27
#define WRITE_SDR      0x08
#define WRITE_DDR      0x28
#define READ_SDR       0x09
#define READ_DDR       0x29
#define LEARN_SDR      0x0A
#define LEARN_DDR      0x2A
#define DATSZ_SDR      0x0B
#define DATSZ_DDR      0x2B
#define DUMMY_SDR      0x0C
#define DUMMY_DDR      0x2C
#define DUMMY_RWDS_SDR 0x0D
#define DUMMY_RWDS_DDR 0x2D
#define JMP_ON_CS      0x1F
#define STOP           0

#define FLEXSPI_1PAD 0
#define FLEXSPI_2PAD 1
#define FLEXSPI_4PAD 2
#define FLEXSPI_8PAD 3

#define FLEXSPI_LUT_SEQ(cmd0, pad0, op0, cmd1, pad1, op1)                                                              \
    (FLEXSPI_LUT_OPERAND0(op0) | FLEXSPI_LUT_NUM_PADS0(pad0) | FLEXSPI_LUT_OPCODE0(cmd0) | FLEXSPI_LUT_OPERAND1(op1) | \
     FLEXSPI_LUT_NUM_PADS1(pad1) | FLEXSPI_LUT_OPCODE1(cmd1))

//!@brief Definitions for FlexSPI Serial Clock Frequency
typedef enum _FlexSpiSerialClockFreq
{
    kFlexSpiSerialClk_30MHz  = 1,
    kFlexSpiSerialClk_50MHz  = 2,
    kFlexSpiSerialClk_60MHz  = 3,
    kFlexSpiSerialClk_75MHz  = 4,
    kFlexSpiSerialClk_80MHz  = 5,
    kFlexSpiSerialClk_100MHz = 6,
    kFlexSpiSerialClk_120MHz = 7,
    kFlexSpiSerialClk_133MHz = 8,
    kFlexSpiSerialClk_166MHz = 9,
} flexspi_serial_clk_freq_t;

//!@brief FlexSPI clock configuration type
enum
{
    kFlexSpiClk_SDR, //!< Clock configure for SDR mode
    kFlexSpiClk_DDR, //!< Clock configurat for DDR mode
};

//!@brief FlexSPI Read Sample Clock Source definition
typedef enum _FlashReadSampleClkSource
{
    kFlexSPIReadSampleClk_LoopbackInternally      = 0,
    kFlexSPIReadSampleClk_LoopbackFromDqsPad      = 1,
    kFlexSPIReadSampleClk_LoopbackFromSckPad      = 2,
    kFlexSPIReadSampleClk_ExternalInputFromDqsPad = 3,
} flexspi_read_sample_clk_t;

//!@brief Misc feature bit definitions
enum
{
    kFlexSpiMiscOffset_DiffClkEnable            = 0, //!< Bit for Differential clock enable
    kFlexSpiMiscOffset_Ck2Enable                = 1, //!< Bit for CK2 enable
    kFlexSpiMiscOffset_ParallelEnable           = 2, //!< Bit for Parallel mode enable
    kFlexSpiMiscOffset_WordAddressableEnable    = 3, //!< Bit for Word Addressable enable
    kFlexSpiMiscOffset_SafeConfigFreqEnable     = 4, //!< Bit for Safe Configuration Frequency enable
    kFlexSpiMiscOffset_PadSettingOverrideEnable = 5, //!< Bit for Pad setting override enable
    kFlexSpiMiscOffset_DdrModeEnable            = 6, //!< Bit for DDR clock confiuration indication.
};

//!@brief Flash Type Definition
enum
{
    kFlexSpiDeviceType_SerialNOR    = 1,    //!< Flash devices are Serial NOR
    kFlexSpiDeviceType_SerialNAND   = 2,    //!< Flash devices are Serial NAND
    kFlexSpiDeviceType_SerialRAM    = 3,    //!< Flash devices are Serial RAM/HyperFLASH
    kFlexSpiDeviceType_MCP_NOR_NAND = 0x12, //!< Flash device is MCP device, A1 is Serial NOR, A2 is Serial NAND
    kFlexSpiDeviceType_MCP_NOR_RAM  = 0x13, //!< Flash deivce is MCP device, A1 is Serial NOR, A2 is Serial RAMs
};

//!@brief Flash Pad Definitions
enum
{
    kSerialFlash_1Pad  = 1,
    kSerialFlash_2Pads = 2,
    kSerialFlash_4Pads = 4,
    kSerialFlash_8Pads = 8,
};

//!@brief FlexSPI LUT Sequence structure
typedef struct _lut_sequence
{
    uint8_t seqNum; //!< Sequence Number, valid number: 1-16
    uint8_t seqId;  //!< Sequence Index, valid number: 0-15
    uint16_t reserved;
} flexspi_lut_seq_t;

//!@brief Flash Configuration Command Type
enum
{
    kDeviceConfigCmdType_Generic,    //!< Generic command, for example: configure dummy cycles, drive strength, etc
    kDeviceConfigCmdType_QuadEnable, //!< Quad Enable command
    kDeviceConfigCmdType_Spi2Xpi,    //!< Switch from SPI to DPI/QPI/OPI mode
    kDeviceConfigCmdType_Xpi2Spi,    //!< Switch from DPI/QPI/OPI to SPI mode
    kDeviceConfigCmdType_Spi2NoCmd,  //!< Switch to 0-4-4/0-8-8 mode
    kDeviceConfigCmdType_Reset,      //!< Reset device command
};

//!@brief FlexSPI Memory Configuration Block
typedef struct _FlexSPIConfig
{
    uint32_t tag;               //!< [0x000-0x003] Tag, fixed value 0x42464346UL
    uint32_t version;           //!< [0x004-0x007] Version,[31:24] -'V', [23:16] - Major, [15:8] - Minor, [7:0] - bugfix
    uint32_t reserved0;         //!< [0x008-0x00b] Reserved for future use
    uint8_t readSampleClkSrc;   //!< [0x00c-0x00c] Read Sample Clock Source, valid value: 0/1/3
    uint8_t csHoldTime;         //!< [0x00d-0x00d] CS hold time, default value: 3
    uint8_t csSetupTime;        //!< [0x00e-0x00e] CS setup time, default value: 3
    uint8_t columnAddressWidth; //!< [0x00f-0x00f] Column Address with, for HyperBus protocol, it is fixed to 3, For
    //! Serial NAND, need to refer to datasheet
    uint8_t deviceModeCfgEnable; //!< [0x010-0x010] Device Mode Configure enable flag, 1 - Enable, 0 - Disable
    uint8_t deviceModeType; //!< [0x011-0x011] Specify the configuration command type:Quad Enable, DPI/QPI/OPI switch,
    //! Generic configuration, etc.
    uint16_t waitTimeCfgCommands; //!< [0x012-0x013] Wait time for all configuration commands, unit: 100us, Used for
    //! DPI/QPI/OPI switch or reset command
    flexspi_lut_seq_t deviceModeSeq; //!< [0x014-0x017] Device mode sequence info, [7:0] - LUT sequence id, [15:8] - LUt
    //! sequence number, [31:16] Reserved
    uint32_t deviceModeArg;    //!< [0x018-0x01b] Argument/Parameter for device configuration
    uint8_t configCmdEnable;   //!< [0x01c-0x01c] Configure command Enable Flag, 1 - Enable, 0 - Disable
    uint8_t configModeType[3]; //!< [0x01d-0x01f] Configure Mode Type, similar as deviceModeTpe
    flexspi_lut_seq_t
        configCmdSeqs[3]; //!< [0x020-0x02b] Sequence info for Device Configuration command, similar as deviceModeSeq
    uint32_t reserved1;   //!< [0x02c-0x02f] Reserved for future use
    uint32_t configCmdArgs[3];     //!< [0x030-0x03b] Arguments/Parameters for device Configuration commands
    uint32_t reserved2;            //!< [0x03c-0x03f] Reserved for future use
    uint32_t controllerMiscOption; //!< [0x040-0x043] Controller Misc Options, see Misc feature bit definitions for more
    //! details
    uint8_t deviceType;    //!< [0x044-0x044] Device Type:  See Flash Type Definition for more details
    uint8_t sflashPadType; //!< [0x045-0x045] Serial Flash Pad Type: 1 - Single, 2 - Dual, 4 - Quad, 8 - Octal
    uint8_t serialClkFreq; //!< [0x046-0x046] Serial Flash Frequencey, device specific definitions, See System Boot
    //! Chapter for more details
    uint8_t lutCustomSeqEnable; //!< [0x047-0x047] LUT customization Enable, it is required if the program/erase cannot
    //! be done using 1 LUT sequence, currently, only applicable to HyperFLASH
    uint32_t reserved3[2];           //!< [0x048-0x04f] Reserved for future use
    uint32_t sflashA1Size;           //!< [0x050-0x053] Size of Flash connected to A1
    uint32_t sflashA2Size;           //!< [0x054-0x057] Size of Flash connected to A2
    uint32_t sflashB1Size;           //!< [0x058-0x05b] Size of Flash connected to B1
    uint32_t sflashB2Size;           //!< [0x05c-0x05f] Size of Flash connected to B2
    uint32_t csPadSettingOverride;   //!< [0x060-0x063] CS pad setting override value
    uint32_t sclkPadSettingOverride; //!< [0x064-0x067] SCK pad setting override value
    uint32_t dataPadSettingOverride; //!< [0x068-0x06b] data pad setting override value
    uint32_t dqsPadSettingOverride;  //!< [0x06c-0x06f] DQS pad setting override value
    uint32_t timeoutInMs;            //!< [0x070-0x073] Timeout threshold for read status command
    uint32_t commandInterval;        //!< [0x074-0x077] CS deselect interval between two commands
    uint16_t dataValidTime[2]; //!< [0x078-0x07b] CLK edge to data valid time for PORT A and PORT B, in terms of 0.1ns
    uint16_t busyOffset;       //!< [0x07c-0x07d] Busy offset, valid value: 0-31
    uint16_t busyBitPolarity;  //!< [0x07e-0x07f] Busy flag polarity, 0 - busy flag is 1 when flash device is busy, 1 -
    //! busy flag is 0 when flash device is busy
    uint32_t lookupTable[64];           //!< [0x080-0x17f] Lookup table holds Flash command sequences
    flexspi_lut_seq_t lutCustomSeq[12]; //!< [0x180-0x1af] Customizable LUT Sequences
    uint32_t reserved4[4];              //!< [0x1b0-0x1bf] Reserved for future use
} flexspi_mem_config_t;

/*  */
#define NOR_CMD_INDEX_READ        CMD_INDEX_READ        //!< 0
#define NOR_CMD_INDEX_READSTATUS  CMD_INDEX_READSTATUS  //!< 1
#define NOR_CMD_INDEX_WRITEENABLE CMD_INDEX_WRITEENABLE //!< 2
#define NOR_CMD_INDEX_ERASESECTOR 3                     //!< 3
#define NOR_CMD_INDEX_PAGEPROGRAM CMD_INDEX_WRITE       //!< 4
#define NOR_CMD_INDEX_CHIPERASE   5                     //!< 5
#define NOR_CMD_INDEX_DUMMY       6                     //!< 6
#define NOR_CMD_INDEX_ERASEBLOCK  7                     //!< 7

#define NOR_CMD_LUT_SEQ_IDX_READ CMD_LUT_SEQ_IDX_READ //!< 0  READ LUT sequence id in lookupTable stored in config block
#define NOR_CMD_LUT_SEQ_IDX_READSTATUS \
    CMD_LUT_SEQ_IDX_READSTATUS //!< 1  Read Status LUT sequence id in lookupTable stored in config block
#define NOR_CMD_LUT_SEQ_IDX_READSTATUS_XPI \
    2 //!< 2  Read status DPI/QPI/OPI sequence id in lookupTable stored in config block
#define NOR_CMD_LUT_SEQ_IDX_WRITEENABLE \
    CMD_LUT_SEQ_IDX_WRITEENABLE //!< 3  Write Enable sequence id in lookupTable stored in config block
#define NOR_CMD_LUT_SEQ_IDX_WRITEENABLE_XPI \
    4 //!< 4  Write Enable DPI/QPI/OPI sequence id in lookupTable stored in config block
#define NOR_CMD_LUT_SEQ_IDX_ERASESECTOR 5 //!< 5  Erase Sector sequence id in lookupTable stored in config block
#define NOR_CMD_LUT_SEQ_IDX_ERASEBLOCK  8 //!< 8 Erase Block sequence id in lookupTable stored in config block
#define NOR_CMD_LUT_SEQ_IDX_PAGEPROGRAM \
    CMD_LUT_SEQ_IDX_WRITE                //!< 9  Program sequence id in lookupTable stored in config block
#define NOR_CMD_LUT_SEQ_IDX_CHIPERASE 11 //!< 11 Chip Erase sequence in lookupTable id stored in config block
#define NOR_CMD_LUT_SEQ_IDX_READ_SFDP 13 //!< 13 Read SFDP sequence in lookupTable id stored in config block
#define NOR_CMD_LUT_SEQ_IDX_RESTORE_NOCMD \
    14 //!< 14 Restore 0-4-4/0-8-8 mode sequence id in lookupTable stored in config block
#define NOR_CMD_LUT_SEQ_IDX_EXIT_NOCMD \
    15 //!< 15 Exit 0-4-4/0-8-8 mode sequence id in lookupTable stored in config blobk

/*
 *  Serial NOR configuration block
 */
typedef struct _flexspi_nor_config
{
    flexspi_mem_config_t memConfig; //!< Common memory configuration info via FlexSPI
    uint32_t pageSize;              //!< Page size of Serial NOR
    uint32_t sectorSize;            //!< Sector size of Serial NOR
    uint8_t ipcmdSerialClkFreq;     //!< Clock frequency for IP command
    uint8_t isUniformBlockSize;     //!< Sector/Block size is the same
    uint8_t reserved0[2];           //!< Reserved for future use
    uint8_t serialNorType;          //!< Serial NOR Flash type: 0/1/2/3
    uint8_t needExitNoCmdMode;      //!< Need to exit NoCmd mode before other IP command
    uint8_t halfClkForNonReadCmd;   //!< Half the Serial Clock for non-read command: true/false
    uint8_t needRestoreNoCmdMode;   //!< Need to Restore NoCmd mode after IP commmand execution
    uint32_t blockSize;             //!< Block size
    uint32_t reserve2[11];          //!< Reserved for future use
} flexspi_nor_config_t;














#endif  /* __RTE_DEVICE_H */
