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
#define RTE_USART1_TX_FUNC               IOMUXC_GPIO_AD_B0_12_LPUART1_TX 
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
#define RTE_USART1_RX_FUNC               IOMUXC_GPIO_AD_B0_13_LPUART1_RX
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

 
 
 
 
 
// <e> UART2 (Universal asynchronous receiver transmitter)
#define RTE_USART2                       0

//   <o> U2_TX Pin <0=>Not used <1=>GPIO_AD_B0_12 
//   <i> UART1 Serial Output pin
#define RTE_USART2_TX_ID                 1
#if    (RTE_USART2_TX_ID == 0)
#define RTE_USART2_TX_PIN_EN             0
#elif  (RTE_USART2_TX_ID == 1)
#define RTE_USART2_TX_FUNC               IOMUXC_GPIO_SD_B1_11_LPUART2_TX  
#elif  (RTE_USART2_TX_ID == 2)
#define RTE_USART2_TX_FUNC               IOMUXC_GPIO_AD_B1_02_LPUART2_TX  
#else 
#error "Invalid U1_TX Pin Configuration!"
#endif
#ifndef RTE_USART2_TX_PIN_EN
#define RTE_USART2_TX_PIN_EN             1
#endif

//   <o> U2_RX Pin <0=>Not used <1=>GPIO_AD_B0_13  
//   <i> UART1 Serial Input pin
#define RTE_USART2_RX_ID                 1
#if    (RTE_USART2_RX_ID == 0)
#define RTE_USART2_RX_PIN_EN             0
#elif  (RTE_USART2_RX_ID == 1)
#define RTE_USART2_RX_FUNC               IOMUXC_GPIO_AD_B1_03_LPUART2_RX
#elif  (RTE_USART2_RX_ID == 2)
#define RTE_USART2_RX_FUNC               IOMUXC_GPIO_SD_B1_10_LPUART2_RX
#else 
#error "Invalid U1_RX Pin Configuration!"
#endif
#ifndef RTE_USART2_RX_PIN_EN
#define RTE_USART2_RX_PIN_EN             1
#endif

//     <h> Modem Lines
//      <o> CTS <0=>Not used <1=>GPIO_AD_B0_14
#define RTE_USART2_CTS_ID                0
#if    (RTE_USART2_CTS_ID == 0)
#define RTE_USART2_CTS_PIN_EN            0
#elif  (RTE_USART2_CTS_ID == 1)
#define RTE_USART2_CTS_FUNC              IOMUXC_GPIO_AD_B0_14_LPUART1_CTS_B
#else
#error "Invalid U1_CTS Pin Configuration!"
#endif
#ifndef RTE_USART2_CTS_PIN_EN
#define RTE_USART2_CTS_PIN_EN            1
#endif
 
//       <o> RTS <0=>Not used <1=>GPIO_AD_B0_15
#define RTE_USART2_RTS_ID                0
#if    (RTE_USART2_RTS_ID == 0)
#define RTE_USART2_RTS_PIN_EN            0
#elif  (RTE_USART2_RTS_ID == 1)
#define RTE_USART2_RTS_FUNC              IOMUXC_GPIO_AD_B0_15_LPUART1_RTS_B
#else
#error "Invalid USART2_RTS Pin Configuration!"
#endif
#ifndef RTE_USART2_RTS_PIN_EN
#define RTE_USART2_RTS_PIN_EN            1
#endif

//     </h>

//   <e> DMA
//       <o1> Tx Channel     <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7
//       <o2> RX Channel    <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7

#define   RTE_USART2_DMA_EN           0
#define   RTE_USART2_DMA_TX_CH           0
#define   RTE_USART2_DMA_RX_CH           1

#if RTE_USART2_DMA_EN
#define RTE_USART2_DMA_TX_PERI_SEL    (uint8_t) kDmaRequestMuxLPUART1Tx
#define RTE_USART2_DMA_TX_DMAMUX_BASE DMAMUX
#define RTE_USART2_DMA_TX_DMA_BASE    DMA0

#define RTE_USART2_DMA_RX_PERI_SEL    (uint8_t) kDmaRequestMuxLPUART1Rx
#define RTE_USART2_DMA_RX_DMAMUX_BASE DMAMUX
#define RTE_USART2_DMA_RX_DMA_BASE    DMA0
#endif
//   </e> DMA

#if RTE_USART2
#define RTE_USART2_PIN_INIT           LPUART1_InitPins
#define RTE_USART2_PIN_DEINIT         LPUART1_DeinitPins
#endif

// </e>

// <e> UART3 (Universal asynchronous receiver transmitter)
#define RTE_USART3                       0

//   <o> U3_TX Pin <0=>Not used <1=>GPIO_EMC_13 <2=>GPIO_AD_B1_06 <3=>GPIO_B0_08
#define RTE_USART3_TX_ID                 1
#if    (RTE_USART3_TX_ID == 0)
#define RTE_USART3_TX_PIN_EN             0
#elif  (RTE_USART3_TX_ID == 1)
#define RTE_USART3_TX_FUNC               IOMUXC_GPIO_EMC_13_LPUART3_TX
#elif  (RTE_USART3_TX_ID == 2)
#define RTE_USART3_TX_FUNC               IOMUXC_GPIO_AD_B1_06_LPUART3_TX
#elif  (RTE_USART3_TX_ID == 3)
#define RTE_USART3_TX_FUNC               IOMUXC_GPIO_B0_08_LPUART3_TX
#else
#error "Invalid U3_TX Pin Configuration!"
#endif
#ifndef RTE_USART3_TX_PIN_EN
#define RTE_USART3_TX_PIN_EN             1
#endif

//   <o> U3_RX Pin <0=>Not used <1=>GPIO_EMC_14 <2=>GPIO_AD_B1_07 <3=>GPIO_B0_09
#define RTE_USART3_RX_ID                 1
#if    (RTE_USART3_RX_ID == 0)
#define RTE_USART3_RX_PIN_EN             0
#elif  (RTE_USART3_RX_ID == 1)
#define RTE_USART3_RX_FUNC               IOMUXC_GPIO_EMC_14_LPUART3_RX
#elif  (RTE_USART3_RX_ID == 2)
#define RTE_USART3_RX_FUNC               IOMUXC_GPIO_AD_B1_07_LPUART3_RX
#elif  (RTE_USART3_RX_ID == 3)
#define RTE_USART3_RX_FUNC               IOMUXC_GPIO_B0_09_LPUART3_RX
#else
#error "Invalid U3_RX Pin Configuration!"
#endif
#ifndef RTE_USART3_RX_PIN_EN
#define RTE_USART3_RX_PIN_EN             1
#endif

//     <h> Modem Lines
//      <o> CTS <0=>Not used <1=>GPIO_AD_B1_04 <2=>GPIO_B0_10
#define RTE_USART3_CTS_ID                0
#if    (RTE_USART3_CTS_ID == 0)
#define RTE_USART3_CTS_PIN_EN            0
#elif  (RTE_USART3_CTS_ID == 1)
#define RTE_USART3_CTS_FUNC              IOMUXC_GPIO_AD_B1_04_LPUART3_CTS_B
#elif  (RTE_USART3_CTS_ID == 2)
#define RTE_USART3_CTS_FUNC              IOMUXC_GPIO_B0_10_LPUART3_CTS_B
#else
#error "Invalid U3_CTS Pin Configuration!"
#endif
#ifndef RTE_USART3_CTS_PIN_EN
#define RTE_USART3_CTS_PIN_EN            1
#endif

//      <o> RTS <0=>Not used <1=>GPIO_AD_B1_05 <2=>GPIO_B0_11
#define RTE_USART3_RTS_ID                0
#if    (RTE_USART3_RTS_ID == 0)
#define RTE_USART3_RTS_PIN_EN            0
#elif  (RTE_USART3_RTS_ID == 1)
#define RTE_USART3_RTS_FUNC              IOMUXC_GPIO_AD_B1_05_LPUART3_RTS_B
#elif  (RTE_USART3_RTS_ID == 2)
#define RTE_USART3_RTS_FUNC              IOMUXC_GPIO_B0_11_LPUART3_RTS_B
#else
#error "Invalid USART3_RTS Pin Configuration!"
#endif
#ifndef RTE_USART3_RTS_PIN_EN
#define RTE_USART3_RTS_PIN_EN            1
#endif
//     </h>

//   <e> DMA
#define   RTE_USART3_DMA_EN              0
#define   RTE_USART3_DMA_TX_CH           0
#define   RTE_USART3_DMA_RX_CH           1

#if RTE_USART3_DMA_EN
#define RTE_USART3_DMA_TX_PERI_SEL    (uint8_t) kDmaRequestMuxLPUART3Tx
#define RTE_USART3_DMA_TX_DMAMUX_BASE DMAMUX
#define RTE_USART3_DMA_TX_DMA_BASE    DMA0

#define RTE_USART3_DMA_RX_PERI_SEL    (uint8_t) kDmaRequestMuxLPUART3Rx
#define RTE_USART3_DMA_RX_DMAMUX_BASE DMAMUX
#define RTE_USART3_DMA_RX_DMA_BASE    DMA0
#endif
//   </e> DMA

#if RTE_USART3
#define RTE_USART3_PIN_INIT           LPUART3_InitPins
#define RTE_USART3_PIN_DEINIT         LPUART3_DeinitPins
#endif

// </e>




// <e> UART4 (Universal asynchronous receiver transmitter)
#define RTE_USART4                       0

//   <o> U4_TX Pin <0=>Not used <1=>GPIO_SD_B1_00 <2=>GPIO_B1_00 <3=>GPIO_EMC_19
#define RTE_USART4_TX_ID                 1
#if    (RTE_USART4_TX_ID == 0)
#define RTE_USART4_TX_PIN_EN             0
#elif  (RTE_USART4_TX_ID == 1)
#define RTE_USART4_TX_FUNC               IOMUXC_GPIO_SD_B1_00_LPUART4_TX 
#elif  (RTE_USART4_TX_ID == 2)
#define RTE_USART4_TX_FUNC               IOMUXC_GPIO_B1_00_LPUART4_TX
#elif  (RTE_USART4_TX_ID == 3)
#define RTE_USART4_TX_FUNC               IOMUXC_GPIO_EMC_19_LPUART4_TX
#else
#error "Invalid U4_TX Pin Configuration!"
#endif
#ifndef RTE_USART4_TX_PIN_EN
#define RTE_USART4_TX_PIN_EN             1
#endif

//   <o> U4_RX Pin <0=>Not used <1=>GPIO_B1_01 <2=>GPIO_SD_B1_01 <3=>GPIO_EMC_20
#define RTE_USART4_RX_ID                 1
#if    (RTE_USART4_RX_ID == 0)
#define RTE_USART4_RX_PIN_EN             0
#elif  (RTE_USART4_RX_ID == 1)
#define RTE_USART4_RX_FUNC               IOMUXC_GPIO_B1_01_LPUART4_RX
#elif  (RTE_USART4_RX_ID == 2)
#define RTE_USART4_RX_FUNC               IOMUXC_GPIO_SD_B1_01_LPUART4_RX
#elif  (RTE_USART4_RX_ID == 3)
#define RTE_USART4_RX_FUNC               IOMUXC_GPIO_EMC_20_LPUART4_RX
#else
#error "Invalid U4_RX Pin Configuration!"
#endif
#ifndef RTE_USART4_RX_PIN_EN
#define RTE_USART4_RX_PIN_EN             1
#endif

//     <h> Modem Lines
//      <o> CTS <0=>Not used <1=>GPIO_AD_B1_10 <2=>GPIO_B0_14
#define RTE_USART4_CTS_ID                0
#if    (RTE_USART4_CTS_ID == 0)
#define RTE_USART4_CTS_PIN_EN            0
#elif  (RTE_USART4_CTS_ID == 1)
#define RTE_USART4_CTS_FUNC              IOMUXC_GPIO_AD_B1_10_LPUART4_CTS_B
#elif  (RTE_USART4_CTS_ID == 2)
#define RTE_USART4_CTS_FUNC              IOMUXC_GPIO_B0_14_LPUART4_CTS_B
#else
#error "Invalid U4_CTS Pin Configuration!"
#endif
#ifndef RTE_USART4_CTS_PIN_EN
#define RTE_USART4_CTS_PIN_EN            1
#endif

//      <o> RTS <0=>Not used <1=>GPIO_AD_B1_11 <2=>GPIO_B0_15
#define RTE_USART4_RTS_ID                0
#if    (RTE_USART4_RTS_ID == 0)
#define RTE_USART4_RTS_PIN_EN            0
#elif  (RTE_USART4_RTS_ID == 1)
#define RTE_USART4_RTS_FUNC              IOMUXC_GPIO_AD_B1_11_LPUART4_RTS_B
#elif  (RTE_USART4_RTS_ID == 2)
#define RTE_USART4_RTS_FUNC              IOMUXC_GPIO_B0_15_LPUART4_RTS_B
#else
#error "Invalid USART4_RTS Pin Configuration!"
#endif
#ifndef RTE_USART4_RTS_PIN_EN
#define RTE_USART4_RTS_PIN_EN            1
#endif
//     </h>

//   <e> DMA
#define   RTE_USART4_DMA_EN              0
#define   RTE_USART4_DMA_TX_CH           0
#define   RTE_USART4_DMA_RX_CH           1

#if RTE_USART4_DMA_EN
#define RTE_USART4_DMA_TX_PERI_SEL    (uint8_t) kDmaRequestMuxLPUART4Tx
#define RTE_USART4_DMA_TX_DMAMUX_BASE DMAMUX
#define RTE_USART4_DMA_TX_DMA_BASE    DMA0

#define RTE_USART4_DMA_RX_PERI_SEL    (uint8_t) kDmaRequestMuxLPUART4Rx
#define RTE_USART4_DMA_RX_DMAMUX_BASE DMAMUX
#define RTE_USART4_DMA_RX_DMA_BASE    DMA0
#endif
//   </e> DMA

#if RTE_USART4
#define RTE_USART4_PIN_INIT           LPUART4_InitPins
#define RTE_USART4_PIN_DEINIT         LPUART4_DeinitPins
#endif

// </e>


 
 
 
 
 
// <e> I2C1 (Inter-integrated Circuit Interface 1)
#define RTE_I2C1                       1

//   <o> I2C1 SCL  Pin <0=>Not used <1=>GPIO_AD_B1_00  <2=>GPIO_SD_B1_04 
//   <i> I2C1 SCL pin
#define RTE_I2C1_SCL_ID                 2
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

//   <o> I2C1 SDA Pin <0=>Not used <1=>GPIO_SD_B1_05  <2=>GPIO_AD_B0_01
//   <i> I2C1 SDA pin
#define RTE_I2C1_SDA_ID                 1
#if    (RTE_I2C1_SDA_ID == 0)
#define RTE_I2C1_SDA_PIN_EN             0
#elif  (RTE_I2C1_SDA_ID == 1)
#define RTE_I2C1_SDA_FUNC               IOMUXC_GPIO_SD_B1_05_LPI2C1_SDA
#elif  (RTE_I2C1_SDA_ID == 2)
#define RTE_I2C1_SDA_FUNC               IOMUXC_GPIO_AD_B1_01_LPI2C1_SDA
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



 // <e> I2C2 (Inter-integrated Circuit Interface 2)
#define RTE_I2C2                       1 

//   <o> I2C2 SCL  Pin <0=>Not used <1=>GPIO_B0_04  <2=>GPIO_SD_B1_11 
//   <i> I2C2 SCL pin
#define RTE_I2C2_SCL_ID                 2
#if    (RTE_I2C2_SCL_ID == 0)
#define RTE_I2C2_SCL_PIN_EN             0
#elif  (RTE_I2C2_SCL_ID == 1)
#define RTE_I2C2_SCL_FUNC               IOMUXC_GPIO_B0_04_LPI2C2_SCL 
#elif  (RTE_I2C2_SCL_ID == 2)
#define RTE_I2C2_SCL_FUNC               IOMUXC_GPIO_SD_B1_11_LPI2C2_SCL 
#else
#error "Invalid I2C2 SCL Pin Configuration!"
#endif
#ifndef RTE_I2C2_SCL_PIN_EN
#define RTE_I2C2_SCL_PIN_EN             1
#endif

//   <o> I2C2 SDA Pin <0=>Not used <1=>GPIO_B0_05  <2=>GPIO_SD_B1_10
//   <i> I2C2 SDA pin
#define RTE_I2C2_SDA_ID                 2
#if    (RTE_I2C2_SDA_ID == 0)
#define RTE_I2C2_SDA_PIN_EN             0
#elif  (RTE_I2C2_SDA_ID == 1)
#define RTE_I2C2_SDA_FUNC               IOMUXC_GPIO_B0_05_LPI2C2_SDA
#elif  (RTE_I2C2_SDA_ID == 2)
#define RTE_I2C2_SDA_FUNC               IOMUXC_GPIO_SD_B1_10_LPI2C2_SDA
#else
#error "Invalid I2C2 SDA Pin Configuration!"
#endif
#ifndef RTE_I2C2_SDA_PIN_EN
#define RTE_I2C2_SDA_PIN_EN             1
#endif

//   <e> DMA
//       <o1> Tx Channel     <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7
//       <o2> RX Channel    <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7

#define   RTE_I2C2_DMA_EN           0
#define   RTE_I2C2_DMA_TX_CH           0
#define   RTE_I2C2_DMA_RX_CH           1

#if RTE_I2C2_DMA_EN
#define RTE_I2C2_DMA_TX_PERI_SEL    (uint8_t) kDmaRequestMuxLPI2C2
#define RTE_I2C2_DMA_TX_DMAMUX_BASE DMAMUX
#define RTE_I2C2_DMA_TX_DMA_BASE    DMA0

#define RTE_I2C2_DMA_RX_PERI_SEL    (uint8_t) kDmaRequestMuxLPI2C2
#define RTE_I2C2_DMA_RX_DMAMUX_BASE DMAMUX
#define RTE_I2C2_DMA_RX_DMA_BASE    DMA0
#endif
//   </e> DMA

#if RTE_I2C2
#define RTE_I2C2_PIN_INIT           LPI2C2_InitPins
#define RTE_I2C2_PIN_DEINIT         LPI2C2_DeinitPins
#endif

// </e>



 // <e> I2C3 (Inter-integrated Circuit Interface 2)
#define RTE_I2C3                       0

//   <o> I2C3 SCL  Pin <0=>Not used <1=>GPIO_AD_B1_07  <2=>GPIO_EMC_22    <3=>GPIO_SD_B0_00 
//   <i> I2C3 SCL pin
#define RTE_I2C3_SCL_ID                 1
#if    (RTE_I2C3_SCL_ID == 0)
#define RTE_I2C3_SCL_PIN_EN             0
#elif  (RTE_I2C3_SCL_ID == 1)
#define RTE_I2C3_SCL_FUNC               IOMUXC_GPIO_AD_B1_07_LPI2C3_SCL 
#elif  (RTE_I2C3_SCL_ID == 2)
#define RTE_I2C3_SCL_FUNC               IOMUXC_GPIO_EMC_22_LPI2C3_SCL 
#elif  (RTE_I2C3_SCL_ID == 3)
#define RTE_I2C3_SCL_FUNC               IOMUXC_GPIO_SD_B0_00_LPI2C3_SCL 
#else
#error "Invalid I2C3 SCL Pin Configuration!"
#endif
#ifndef RTE_I2C3_SCL_PIN_EN
#define RTE_I2C3_SCL_PIN_EN             1
#endif

//   <o> I2C3 SDA Pin <0=>Not used <1=>GPIO_AD_B1_06  <2=>GPIO_EMC_21  <3=>GPIO_SD_B0_01
//   <i> I2C3 SDA pin
#define RTE_I2C3_SDA_ID                 2
#if    (RTE_I2C3_SDA_ID == 0)
#define RTE_I2C3_SDA_PIN_EN             0
#elif  (RTE_I2C3_SDA_ID == 1)
#define RTE_I2C3_SDA_FUNC               IOMUXC_GPIO_AD_B1_06_LPI2C3_SDA
#elif  (RTE_I2C3_SDA_ID == 2)
#define RTE_I2C3_SDA_FUNC               IOMUXC_GPIO_EMC_21_LPI2C3_SDA
#elif  (RTE_I2C3_SDA_ID == 3)
#define RTE_I2C3_SDA_FUNC               IOMUXC_GPIO_SD_B0_01_LPI2C3_SDA
#else
#error "Invalid I2C3 SDA Pin Configuration!"
#endif
#ifndef RTE_I2C3_SDA_PIN_EN
#define RTE_I2C3_SDA_PIN_EN             1
#endif

//   <e> DMA
//       <o1> Tx Channel     <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7
//       <o2> RX Channel    <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7

#define   RTE_I2C3_DMA_EN           0
#define   RTE_I2C3_DMA_TX_CH           0
#define   RTE_I2C3_DMA_RX_CH           1

#if RTE_I2C3_DMA_EN
#define RTE_I2C3_DMA_TX_PERI_SEL    (uint8_t) kDmaRequestMuxLPI2C3
#define RTE_I2C3_DMA_TX_DMAMUX_BASE DMAMUX
#define RTE_I2C3_DMA_TX_DMA_BASE    DMA0

#define RTE_I2C3_DMA_RX_PERI_SEL    (uint8_t) kDmaRequestMuxLPI2C3
#define RTE_I2C3_DMA_RX_DMAMUX_BASE DMAMUX
#define RTE_I2C3_DMA_RX_DMA_BASE    DMA0
#endif
//   </e> DMA

#if RTE_I2C3
#define RTE_I2C3_PIN_INIT           LPI2C3_InitPins
#define RTE_I2C3_PIN_DEINIT         LPI2C3_DeinitPins
#endif

// </e>



 // <e> I2C4 (Inter-integrated Circuit Interface 2)
#define RTE_I2C4                       0

//   <o> I2C4 SCL  Pin <0=>Not used <1=>GPIO_AD_B0_12  <2=>GPIO_EMC_12 
//   <i> I2C4 SCL pin
#define RTE_I2C4_SCL_ID                 1
#if    (RTE_I2C4_SCL_ID == 0)
#define RTE_I2C4_SCL_PIN_EN             0
#elif  (RTE_I2C4_SCL_ID == 1)
#define RTE_I2C4_SCL_FUNC               IOMUXC_GPIO_AD_B0_12_LPI2C4_SCL 
#elif  (RTE_I2C4_SCL_ID == 2)
#define RTE_I2C4_SCL_FUNC               IOMUXC_GPIO_EMC_12_LPI2C4_SCL 
#else
#error "Invalid I2C4 SCL Pin Configuration!"
#endif
#ifndef RTE_I2C4_SCL_PIN_EN
#define RTE_I2C4_SCL_PIN_EN             1
#endif

//   <o> I2C4 SDA Pin <0=>Not used <1=>GPIO_EMC_11  <2=>GPIO_AD_B0_13
//   <i> I2C4 SDA pin
#define RTE_I2C4_SDA_ID                 2
#if    (RTE_I2C4_SDA_ID == 0)
#define RTE_I2C4_SDA_PIN_EN             0
#elif  (RTE_I2C4_SDA_ID == 1)
#define RTE_I2C4_SDA_FUNC               IOMUXC_GPIO_EMC_11_LPI2C4_SDA 
#elif  (RTE_I2C4_SDA_ID == 2)
#define RTE_I2C4_SDA_FUNC               IOMUXC_GPIO_AD_B0_13_LPI2C4_SDA
#else
#error "Invalid I2C4 SDA Pin Configuration!"
#endif
#ifndef RTE_I2C4_SDA_PIN_EN
#define RTE_I2C4_SDA_PIN_EN             1
#endif

//   <e> DMA
//       <o1> Tx Channel     <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7
//       <o2> RX Channel    <0=>0 <1=>1 <2=>2 <3=>3 <4=>4 <5=>5 <6=>6 <7=>7

#define   RTE_I2C4_DMA_EN           0
#define   RTE_I2C4_DMA_TX_CH           0
#define   RTE_I2C4_DMA_RX_CH           1

#if RTE_I2C4_DMA_EN
#define RTE_I2C4_DMA_TX_PERI_SEL    (uint8_t) kDmaRequestMuxLPI2C4
#define RTE_I2C4_DMA_TX_DMAMUX_BASE DMAMUX
#define RTE_I2C4_DMA_TX_DMA_BASE    DMA0

#define RTE_I2C4_DMA_RX_PERI_SEL    (uint8_t) kDmaRequestMuxLPI2C4
#define RTE_I2C4_DMA_RX_DMAMUX_BASE DMAMUX
#define RTE_I2C4_DMA_RX_DMA_BASE    DMA0
#endif
//   </e> DMA

#if RTE_I2C4
#define RTE_I2C4_PIN_INIT           LPI2C4_InitPins
#define RTE_I2C4_PIN_DEINIT         LPI2C4_DeinitPins
#endif

// </e>







// <e> SPI1 (Serial Peripheral Interface 1)
#define RTE_SPI1                       1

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
 
 
 
// <e> CAN1 Controller [Driver_CAN1]
// <i> Configuration settings for Driver_CAN1 in component ::Drivers:CAN
#define   RTE_CAN_CAN1                  1

//   <h> Pin Configuration
//     <o> CAN1_RD <0=>Not used <1=>GPIO_SD_B1_03 <2=> 
//     <i> CAN1 receiver input.
#define   RTE_CAN1_RD_ID                1
#if      (RTE_CAN1_RD_ID == 0)
  #define RTE_CAN1_RD_PIN_EN            0
#elif    (RTE_CAN1_RD_ID == 1)
  #define RTE_CAN1_RD_PORT              GPIO3
  #define RTE_CAN1_RD_BIT               3
  #define RTE_CAN1_RD_FUNC              IOMUXC_GPIO_SD_B1_03_FLEXCAN1_RX
#elif    (RTE_CAN1_RD_ID == 2)
  #define RTE_CAN1_RD_PORT              GPIO3
  #define RTE_CAN1_RD_BIT               3
  #define RTE_CAN1_RD_FUNC              IOMUXC_GPIO_SD_B1_03_FLEXCAN1_RX
#else
  #error "Invalid RTE_CAN1_RD Pin Configuration!"
#endif
#ifndef   RTE_CAN1_RD_PIN_EN
  #define RTE_CAN1_RD_PIN_EN            1
#endif
//     <o> CAN1_TD <0=>Not used <1=>GPIO_SD_B1_02 <2=>P0_22
//     <i> CAN1 transmitter output.
#define   RTE_CAN1_TD_ID                1
#if      (RTE_CAN1_TD_ID == 0)
  #define RTE_CAN1_TD_PIN_EN            0
#elif    (RTE_CAN1_TD_ID == 1)
  #define RTE_CAN1_TD_PORT              GPIO3
  #define RTE_CAN1_TD_BIT               2
  #define RTE_CAN1_TD_FUNC              IOMUXC_GPIO_SD_B1_02_FLEXCAN1_TX
#elif    (RTE_CAN1_TD_ID == 2)
  #define RTE_CAN1_TD_PORT              GPIO3
  #define RTE_CAN1_TD_BIT               2
  #define RTE_CAN1_TD_FUNC              IOMUXC_GPIO_SD_B1_02_FLEXCAN1_TX
#else
  #error "Invalid RTE_CAN1_TD Pin Configuration!"
#endif
#ifndef   RTE_CAN1_TD_PIN_EN
  #define RTE_CAN1_TD_PIN_EN            1
#endif



#define CAN_STB_PORT GPIO3
#define CAN_STB_PIN 01U
#define CAN_STB_FNC IOMUXC_GPIO_SD_B1_01_GPIO3_IO01


#if RTE_CAN_CAN1
#define RTE_FLEXCAN1_PIN_INIT           CAN1_InitPins
#define RTE_FLEXCAN1_PIN_DEINIT         CAN1_DeinitPins
#define RTE_FLEXCAN1_GET_FREQ 				CAN1_GetFreq
#endif



//   </h> Pin Configuration
// </e> CAN1 Controller [Driver_CAN1] 
 
 
 
 
 
 
//<h> SEPERATOR BLDC 


	
//<h> PWM
//</h>
#define SEPERATOR_BLDC_PWM_BASE_ADDR PWM1

#define SEPERATOR_BLDC_A_MODULE_INDEX kPWM_Module_0
#define SEPERATOR_BLDC_A_CONTROL_MODULE_INDEX kPWM_Control_Module_0

#define SEPERATOR_BLDC_A_HIGH_PORT GPIO4
#define SEPERATOR_BLDC_A_HIGH_PIN 23U
#define SEPERATOR_BLDC_A_HIGH_FNC IOMUXC_GPIO_EMC_23_FLEXPWM1_PWMA00

#define SEPERATOR_BLDC_A_LOW_PORT GPIO4
#define SEPERATOR_BLDC_A_LOW_PIN 24U
#define SEPERATOR_BLDC_A_LOW_FNC IOMUXC_GPIO_EMC_24_FLEXPWM1_PWMB00


#define SEPERATOR_BLDC_B_MODULE_INDEX kPWM_Module_1
#define SEPERATOR_BLDC_B_CONTROL_MODULE_INDEX kPWM_Control_Module_1

#define SEPERATOR_BLDC_B_HIGH_PORT GPIO4
#define SEPERATOR_BLDC_B_HIGH_PIN 25U
#define SEPERATOR_BLDC_B_HIGH_FNC IOMUXC_GPIO_EMC_25_FLEXPWM1_PWMA01

#define SEPERATOR_BLDC_B_LOW_PORT GPIO4
#define SEPERATOR_BLDC_B_LOW_PIN 26U
#define SEPERATOR_BLDC_B_LOW_FNC IOMUXC_GPIO_EMC_26_FLEXPWM1_PWMB01


#define SEPERATOR_BLDC_C_MODULE_INDEX kPWM_Module_2
#define SEPERATOR_BLDC_C_CONTROL_MODULE_INDEX kPWM_Control_Module_2

#define SEPERATOR_BLDC_C_HIGH_PORT GPIO4
#define SEPERATOR_BLDC_C_HIGH_PIN 27U
#define SEPERATOR_BLDC_C_HIGH_FNC IOMUXC_GPIO_EMC_27_FLEXPWM1_PWMA02

#define SEPERATOR_BLDC_C_LOW_PORT GPIO4
#define SEPERATOR_BLDC_C_LOW_PIN 28U
#define SEPERATOR_BLDC_C_LOW_FNC IOMUXC_GPIO_EMC_28_FLEXPWM1_PWMB02
//<h> ACMP
//</h>
#define SEPERATOR_BLDC_ZC_ACMP_BASE CMP2
#define SEPERATOR_BLDC_ZC_ACMP_IRQ_HANDLER ACMP2_IRQHandler

#define SEPERATOR_BLDC_ZC_N_ACMP_PORT GPIO1
#define SEPERATOR_BLDC_ZC_N_ACMP_PIN 14U
#define SEPERATOR_BLDC_ZC_N_ACMP_CHANNEL 2U
#define SEPERATOR_BLDC_ZC_N_ACMP_FUN IOMUXC_GPIO_AD_B0_14_GPIO1_IO14  

#define SEPERATOR_BLDC_ZC_A_ACMP_PORT GPIO1
#define SEPERATOR_BLDC_ZC_A_ACMP_PIN 28U
#define SEPERATOR_BLDC_ZC_A_ACMP_CHANNEL 6U
#define SEPERATOR_BLDC_ZC_A_ACMP_FUN IOMUXC_GPIO_AD_B1_12_GPIO1_IO28 

#define SEPERATOR_BLDC_ZC_B_ACMP_PORT GPIO1
#define SEPERATOR_BLDC_ZC_B_ACMP_PIN 24U
#define SEPERATOR_BLDC_ZC_B_ACMP_CHANNEL 5U	
#define SEPERATOR_BLDC_ZC_B_ACMP_FUN IOMUXC_GPIO_AD_B1_08_GPIO1_IO24 

#define SEPERATOR_BLDC_ZC_C_ACMP_PORT GPIO1
#define SEPERATOR_BLDC_ZC_C_ACMP_PIN 1U
#define SEPERATOR_BLDC_ZC_C_ACMP_CHANNEL 4U
#define SEPERATOR_BLDC_ZC_C_ACMP_FUN IOMUXC_GPIO_AD_B0_01_GPIO1_IO01 

//<h> XBARA
//</h>
#define SEPERATOR_BLDC_PWM_XBARA_EXT_FORCE_INDEX kXBARA1_OutputFlexpwm1ExtForce
//</h>


//<h> FOP BLDC 
 
//<h> PWM
//</h>
#define FOP_BLDC_PWM_BASE_ADDR PWM2

#define FOP_BLDC_A_MODULE_INDEX kPWM_Module_0
#define FOP_BLDC_A_CONTROL_MODULE_INDEX kPWM_Control_Module_0

#define FOP_BLDC_A_HIGH_PORT GPIO4
#define FOP_BLDC_A_HIGH_PIN 6U
#define FOP_BLDC_A_HIGH_FNC IOMUXC_GPIO_EMC_06_FLEXPWM2_PWMA00

#define FOP_BLDC_A_LOW_PORT GPIO4
#define FOP_BLDC_A_LOW_PIN 7U
#define FOP_BLDC_A_LOW_FNC IOMUXC_GPIO_EMC_07_FLEXPWM2_PWMB00


#define FOP_BLDC_B_MODULE_INDEX kPWM_Module_1
#define FOP_BLDC_B_CONTROL_MODULE_INDEX kPWM_Control_Module_1

#define FOP_BLDC_B_HIGH_PORT GPIO4
#define FOP_BLDC_B_HIGH_PIN 8U
#define FOP_BLDC_B_HIGH_FNC IOMUXC_GPIO_EMC_08_FLEXPWM2_PWMA01

#define FOP_BLDC_B_LOW_PORT GPIO4
#define FOP_BLDC_B_LOW_PIN 29U
#define FOP_BLDC_B_LOW_FNC IOMUXC_GPIO_EMC_09_FLEXPWM2_PWMB01


#define FOP_BLDC_C_MODULE_INDEX kPWM_Module_2
#define FOP_BLDC_C_CONTROL_MODULE_INDEX kPWM_Control_Module_2

#define FOP_BLDC_C_HIGH_PORT GPIO4
#define FOP_BLDC_C_HIGH_PIN 10U
#define FOP_BLDC_C_HIGH_FNC IOMUXC_GPIO_EMC_10_FLEXPWM2_PWMA02

#define FOP_BLDC_C_LOW_PORT GPIO4
#define FOP_BLDC_C_LOW_PIN 11U
#define FOP_BLDC_C_LOW_FNC IOMUXC_GPIO_EMC_11_FLEXPWM2_PWMB02

//<h> ACMP
//</h>
#define FOP_BLDC_ZC_ACMP_BASE CMP1
#define FOP_BLDC_ZC_ACMP_IRQ_HANDLER ACMP1_IRQHandler

#define FOP_BLDC_ZC_N_ACMP_PORT GPIO1
#define FOP_BLDC_ZC_N_ACMP_PIN 22U
#define FOP_BLDC_ZC_N_ACMP_CHANNEL 1U
#define FOP_BLDC_ZC_N_ACMP_FUN IOMUXC_GPIO_AD_B1_06_GPIO1_IO22  

#define FOP_BLDC_ZC_A_ACMP_PORT GPIO1
#define FOP_BLDC_ZC_A_ACMP_PIN 0U
#define FOP_BLDC_ZC_A_ACMP_CHANNEL 4U
#define FOP_BLDC_ZC_A_ACMP_FUN IOMUXC_GPIO_AD_B0_00_GPIO1_IO00 

#define FOP_BLDC_ZC_B_ACMP_PORT GPIO1
#define FOP_BLDC_ZC_B_ACMP_PIN 23U
#define FOP_BLDC_ZC_B_ACMP_CHANNEL 5U	
#define FOP_BLDC_ZC_B_ACMP_FUN IOMUXC_GPIO_AD_B1_07_GPIO1_IO23 

#define FOP_BLDC_ZC_C_ACMP_PORT GPIO1
#define FOP_BLDC_ZC_C_ACMP_PIN 18U
#define FOP_BLDC_ZC_C_ACMP_CHANNEL 3U
#define FOP_BLDC_ZC_C_ACMP_FUN IOMUXC_GPIO_AD_B1_02_GPIO1_IO18

//</h>



//<h> XBARA
//</h>
#define FOP_BLDC_PWM_XBARA_EXT_FORCE_INDEX kXBARA1_OutputFlexpwm2ExtForce
 



//<h> STARTER BLDC 
 
//<h> PWM
//</h>

#define STARTER_BLDC_PWM_BASE_ADDR PWM3
 
 
#define STARTER_BLDC_A_MODULE_INDEX kPWM_Module_0
#define STARTER_BLDC_A_CONTROL_MODULE_INDEX kPWM_Control_Module_0

#define STARTER_BLDC_A_HIGH_PORT GPIO4
#define STARTER_BLDC_A_HIGH_PIN 29U
#define STARTER_BLDC_A_HIGH_FNC IOMUXC_GPIO_EMC_29_FLEXPWM3_PWMA00

#define STARTER_BLDC_A_LOW_PORT GPIO4
#define STARTER_BLDC_A_LOW_PIN 30U
#define STARTER_BLDC_A_LOW_FNC IOMUXC_GPIO_EMC_30_FLEXPWM3_PWMB00

#define STARTER_BLDC_B_MODULE_INDEX kPWM_Module_1
#define STARTER_BLDC_B_CONTROL_MODULE_INDEX kPWM_Control_Module_1

#define STARTER_BLDC_B_HIGH_PORT GPIO4
#define STARTER_BLDC_B_HIGH_PIN 31U
#define STARTER_BLDC_B_HIGH_FNC IOMUXC_GPIO_EMC_31_FLEXPWM3_PWMA01

#define STARTER_BLDC_B_LOW_PORT GPIO3
#define STARTER_BLDC_B_LOW_PIN 18U
#define STARTER_BLDC_B_LOW_FNC IOMUXC_GPIO_EMC_32_FLEXPWM3_PWMB01


#define STARTER_BLDC_C_MODULE_INDEX kPWM_Module_2
#define STARTER_BLDC_C_CONTROL_MODULE_INDEX kPWM_Control_Module_2

#define STARTER_BLDC_C_HIGH_PORT GPIO3
#define STARTER_BLDC_C_HIGH_PIN 19U
#define STARTER_BLDC_C_HIGH_FNC IOMUXC_GPIO_EMC_33_FLEXPWM3_PWMA02

#define STARTER_BLDC_C_LOW_PORT GPIO3
#define STARTER_BLDC_C_LOW_PIN 20U
#define STARTER_BLDC_C_LOW_FNC IOMUXC_GPIO_EMC_34_FLEXPWM3_PWMB02


//<h> ACMP
//</h>
#define STARTER_BLDC_ZC_ACMP_BASE CMP4
#define STARTER_BLDC_ZC_ACMP_IRQ_HANDLER ACMP4_IRQHandler

#define STARTER_BLDC_ZC_N_ACMP_PORT GPIO1
#define STARTER_BLDC_ZC_N_ACMP_PIN 17U
#define STARTER_BLDC_ZC_N_ACMP_CHANNEL 0U
#define STARTER_BLDC_ZC_N_ACMP_FUN IOMUXC_GPIO_AD_B1_01_GPIO1_IO17  

#define STARTER_BLDC_ZC_A_ACMP_PORT GPIO1
#define STARTER_BLDC_ZC_A_ACMP_PIN 26U
#define STARTER_BLDC_ZC_A_ACMP_CHANNEL 5U
#define STARTER_BLDC_ZC_A_ACMP_FUN IOMUXC_GPIO_AD_B1_10_GPIO1_IO26 

#define STARTER_BLDC_ZC_B_ACMP_PORT GPIO1
#define STARTER_BLDC_ZC_B_ACMP_PIN 3U
#define STARTER_BLDC_ZC_B_ACMP_CHANNEL 4U	
#define STARTER_BLDC_ZC_B_ACMP_FUN IOMUXC_GPIO_AD_B0_03_GPIO1_IO03 

#define STARTER_BLDC_ZC_C_ACMP_PORT GPIO1
#define STARTER_BLDC_ZC_C_ACMP_PIN 16U
#define STARTER_BLDC_ZC_C_ACMP_CHANNEL 2U
#define STARTER_BLDC_ZC_C_ACMP_FUN IOMUXC_GPIO_AD_B1_00_GPIO1_IO16 

//<h> XBARA
#define STARTER_BLDC_PWM_XBARA_EXT_FORCE_INDEX kXBARA1_OutputFlexpwm3ExtForce
//</h>


//</h>

//<h> Current Sensor 
	//<o>Address <0-10000:1>
	//<o1>I2c Index  <1=> I2C1 <2=> I2C2  <3=> I2C3  <4=> I2C4
//</h>
#define CURRENT_SENS_I2C_ADDR 96//108
#define CURRENT_SENSOR_ACS_I2C_INDEX 2
 
 
 
 
 //<h> Dc to Dc 28V 
//</h>
#define DC_DC_28_PWM_BASE_ADDR PWM4
 
#define DC_DC_28_A_MODULE_INDEX kPWM_Module_0
#define DC_DC_28_A_CONTROL_MODULE_INDEX kPWM_Control_Module_0

#define DC_DC_28_A_HIGH_PORT GPIO4
#define DC_DC_28_A_HIGH_PIN 0U
#define DC_DC_28_A_HIGH_FNC IOMUXC_GPIO_EMC_00_FLEXPWM4_PWMA00

#define DC_DC_28_A_LOW_PORT GPIO4
#define DC_DC_28_A_LOW_PIN 1U
#define DC_DC_28_A_LOW_FNC IOMUXC_GPIO_EMC_01_FLEXPWM4_PWMB00
 



//<h> Dc to Dc 10V
//</h>

#define DC_DC_10V_EN_PORT GPIO2
#define DC_DC_10V_EN_PIN 23U
#define DC_DC_10V_EN_FNC IOMUXC_GPIO_B1_07_GPIO2_IO23
 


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
//<o>ADC1_ Index <0=>ADC1_0 <1=>ADC1_1 <2=>ADC1_2 <3=>ADC1_3 <4=>ADC1_4 <5=>ADC1_5 <6=>ADC1_6 <7=>ADC1_7 <8=>ADC1_8 <9=>ADC1_9 <10=>ADC1_10 <11=>ADC1_11 <12=>ADC1_12 <13=>ADC1_13 <14=>ADC1_14 <15=>ADC1_15 <16=>ADC2_0 <17=>ADC2_1 <18=>ADC2_2 <19=>ADC2_3 <20=>ADC2_4 <21=>ADC2_5 <22=>ADC2_6 <23=>ADC2_7 <24=>ADC2_8 <25=>ADC2_9 <26=>ADC2_10 <27=>ADC2_11 <28=>ADC2_12 <29=>ADC2_13 <30=>ADC2_14 <31=>ADC2_15
//</h>
#define CIT_TEMP_ADC_INDEX 9

//<h>EGT Sensor Temp  
//<o>ADC1_ Index <0=>ADC1_0 <1=>ADC1_1 <2=>ADC1_2 <3=>ADC1_3 <4=>ADC1_4 <5=>ADC1_5 <6=>ADC1_6 <7=>ADC1_7 <8=>ADC1_8 <9=>ADC1_9 <10=>ADC1_10 <11=>ADC1_11 <12=>ADC1_12 <13=>ADC1_13 <14=>ADC1_14 <15=>ADC1_15 <16=>ADC2_0 <17=>ADC2_1 <18=>ADC2_2 <19=>ADC2_3 <20=>ADC2_4 <21=>ADC2_5 <22=>ADC2_6 <23=>ADC2_7 <24=>ADC2_8 <25=>ADC2_9 <26=>ADC2_10 <27=>ADC2_11 <28=>ADC2_12 <29=>ADC2_13 <30=>ADC2_14 <31=>ADC2_15
//</h>
#define EGT_TEMP_ADC_INDEX 14

//<h>Control By VOltage   
//<o>ADC1_ Index <0=>ADC1_0 <1=>ADC1_1 <2=>ADC1_2 <3=>ADC1_3 <4=>ADC1_4 <5=>ADC1_5 <6=>ADC1_6 <7=>ADC1_7 <8=>ADC1_8 <9=>ADC1_9 <10=>ADC1_10 <11=>ADC1_11 <12=>ADC1_12 <13=>ADC1_13 <14=>ADC1_14 <15=>ADC1_15 <16=>ADC2_0 <17=>ADC2_1 <18=>ADC2_2 <19=>ADC2_3 <20=>ADC2_4 <21=>ADC2_5 <22=>ADC2_6 <23=>ADC2_7 <24=>ADC2_8 <25=>ADC2_9 <26=>ADC2_10 <27=>ADC2_11 <28=>ADC2_12 <29=>ADC2_13 <30=>ADC2_14 <31=>ADC2_15
//</h>
#define CONTROL_BY_VOLTAGE_ADC_INDEX 4

 
//<h>Dc To Dc Voltage In   
//<o>ADC1_ Index <0=>ADC1_0 <1=>ADC1_1 <2=>ADC1_2 <3=>ADC1_3 <4=>ADC1_4 <5=>ADC1_5 <6=>ADC1_6 <7=>ADC1_7 <8=>ADC1_8 <9=>ADC1_9 <10=>ADC1_10 <11=>ADC1_11 <12=>ADC1_12 <13=>ADC1_13 <14=>ADC1_14 <15=>ADC1_15 <16=>ADC2_0 <17=>ADC2_1 <18=>ADC2_2 <19=>ADC2_3 <20=>ADC2_4 <21=>ADC2_5 <22=>ADC2_6 <23=>ADC2_7 <24=>ADC2_8 <25=>ADC2_9 <26=>ADC2_10 <27=>ADC2_11 <28=>ADC2_12 <29=>ADC2_13 <30=>ADC2_14 <31=>ADC2_15
//</h>
#define DC_TO_DC_VOLTAGE_IN_ADC_INDEX 0
#define DC_TO_DC_VOLTAGE_IN_ADC_RESISTOR_HIGH 101000 //100KR
#define DC_TO_DC_VOLTAGE_IN_ADC_RESISTOR_LOW 3000    //
//<h>Dc To Dc Voltage Out   
//<o>ADC1_ Index <0=>ADC1_0 <1=>ADC1_1 <2=>ADC1_2 <3=>ADC1_3 <4=>ADC1_4 <5=>ADC1_5 <6=>ADC1_6 <7=>ADC1_7 <8=>ADC1_8 <9=>ADC1_9 <10=>ADC1_10 <11=>ADC1_11 <12=>ADC1_12 <13=>ADC1_13 <14=>ADC1_14 <15=>ADC1_15 <16=>ADC2_0 <17=>ADC2_1 <18=>ADC2_2 <19=>ADC2_3 <20=>ADC2_4 <21=>ADC2_5 <22=>ADC2_6 <23=>ADC2_7 <24=>ADC2_8 <25=>ADC2_9 <26=>ADC2_10 <27=>ADC2_11 <28=>ADC2_12 <29=>ADC2_13 <30=>ADC2_14 <31=>ADC2_15
//</h>
#define DC_TO_DC_VOLTAGE_OUT_ADC_INDEX 8
#define DC_TO_DC_VOLTAGE_OUT_ADC_RESISTOR_HIGH 101000 //100KR
#define DC_TO_DC_VOLTAGE_OUT_ADC_RESISTOR_LOW 6600    //6.8K
//<h>Current SHUNT FOP 
//<o>ADC1_ Index <0=>ADC1_0 <1=>ADC1_1 <2=>ADC1_2 <3=>ADC1_3 <4=>ADC1_4 <5=>ADC1_5 <6=>ADC1_6 <7=>ADC1_7 <8=>ADC1_8 <9=>ADC1_9 <10=>ADC1_10 <11=>ADC1_11 <12=>ADC1_12 <13=>ADC1_13 <14=>ADC1_14 <15=>ADC1_15 <16=>ADC2_0 <17=>ADC2_1 <18=>ADC2_2 <19=>ADC2_3 <20=>ADC2_4 <21=>ADC2_5 <22=>ADC2_6 <23=>ADC2_7 <24=>ADC2_8 <25=>ADC2_9 <26=>ADC2_10 <27=>ADC2_11 <28=>ADC2_12 <29=>ADC2_13 <30=>ADC2_14 <31=>ADC2_15
//</h>
#define CURRENT_SHUNT_FOP_ADC_INDEX 19


//<h>Current SHUNT SEP
//<o>ADC1_ Index <0=>ADC1_0 <1=>ADC1_1 <2=>ADC1_2 <3=>ADC1_3 <4=>ADC1_4 <5=>ADC1_5 <6=>ADC1_6 <7=>ADC1_7 <8=>ADC1_8 <9=>ADC1_9 <10=>ADC1_10 <11=>ADC1_11 <12=>ADC1_12 <13=>ADC1_13 <14=>ADC1_14 <15=>ADC1_15 <16=>ADC2_0 <17=>ADC2_1 <18=>ADC2_2 <19=>ADC2_3 <20=>ADC2_4 <21=>ADC2_5 <22=>ADC2_6 <23=>ADC2_7 <24=>ADC2_8 <25=>ADC2_9 <26=>ADC2_10 <27=>ADC2_11 <28=>ADC2_12 <29=>ADC2_13 <30=>ADC2_14 <31=>ADC2_15
//</h>
#define CURRENT_SHUNT_SEP_ADC_INDEX 26
#define CURRENT_SHUNT_SEP_ADC_AMP_GAIN 10.0f
#define CURRENT_SHUNT_SEP_RESISTOR_VAL 0.01f
//</h>


//<h> Status LED
 
//</h> 
 
//<h> General Led
#define STATUS_LED_PORT GPIO4
#define STATUS_LED_PIN 16U
#define STATUS_LED_FNC IOMUXC_GPIO_EMC_16_GPIO4_IO16

//</h> 

//<h>Ignition Swith
//</h> 
#define IGNITION_SW_PORT GPIO3
#define IGNITION_SW_PIN 27
#define IGNITION_SW_FNC IOMUXC_GPIO_EMC_41_GPIO3_IO27
 
//<h>Fuel Valve
//</h> 
#define FUEL_VALVE_PORT GPIO3
#define FUEL_VALVE_PIN 26
#define FUEL_VALVE_FNC IOMUXC_GPIO_EMC_40_GPIO3_IO26

//<h>RPM Out
//</h>
#define RPM_OUTN_PORT GPIO2
#define RPM_OUTN_PIN 19
#define RPM_OUTN_FNC IOMUXC_GPIO_B1_03_GPIO2_IO19


//<h>Oil Pressure Switch Input
//</h> 
#define OIL_PRESS_SW_PORT GPIO3
#define OIL_PRESS_SW_PIN 0
#define OIL_PRESS_SW_FNC IOMUXC_GPIO_SD_B1_00_GPIO3_IO00

//<h>Fuse Check FOP
//</h> 
#define FUSE_CHECK_FOP_PORT GPIO2
#define FUSE_CHECK_FOP_PIN 31
#define FUSE_CHECK_FOP_FNC IOMUXC_GPIO_B1_15_GPIO2_IO31


//<h>Fuse Check SEP
//</h> 
#define FUSE_CHECK_SEP_PORT GPIO2
#define FUSE_CHECK_SEP_PIN 26
#define FUSE_CHECK_SEP_FNC IOMUXC_GPIO_B1_10_GPIO2_IO26

//<h>Fuse Check Ignition
//</h> 
#define FUSE_CHECK_IGNITION_PORT GPIO4
#define FUSE_CHECK_IGNITION_PIN 22
#define FUSE_CHECK_IGNITION_FNC IOMUXC_GPIO_EMC_22_GPIO4_IO22

//<h>Fuse Check Fuel Valve
//</h> 
#define FUSE_CHECK_FUEL_VALVE_PORT GPIO2
#define FUSE_CHECK_FUEL_VALVE_PIN 25
#define FUSE_CHECK_FUEL_FNC IOMUXC_GPIO_B1_09_GPIO2_IO25

//<h>DcToDc 3.3V PowerGood
//</h> 
#define DC_TO_DC_3_3_V_PG_PORT GPIO4
#define DC_TO_DC_3_3_V_PG_PIN 12
#define DC_TO_DC_3_3_V_PG_FNC IOMUXC_GPIO_EMC_12_GPIO4_IO12

//<h>DcToDc 5V PowerGood
//</h> 
#define DC_TO_DC_5_V_PG_PORT GPIO4
#define DC_TO_DC_5_V_PG_PIN 15
#define DC_TO_DC_5_V_PG_FNC IOMUXC_GPIO_EMC_15_GPIO4_IO15

//<h>DcToDc 10V PowerGood
//</h> 
#define DC_TO_DC_10_V_PG_PORT GPIO2
#define DC_TO_DC_10_V_PG_PIN 30
#define DC_TO_DC_10_V_PG_FNC IOMUXC_GPIO_B1_14_GPIO2_IO30



//<h> External EEprom 
	//<o>Address <0-10000:1>
	//<o1>I2c Index  <1=> I2C1 <2=> I2C2  <3=> I2C3  <4=> I2C4
	//<o2>Capacity <0-1000000:1>
//</h>
#define EXTERNAL_EEPROM_I2C_ADDR  (0x50) //0x50 by default
#define EXTERNAL_EEPROM_I2C_INDEX 1
#define EXTERNAL_EEPROM_CAPACITY 16380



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
 
//</h> 


//</h>

#define   CAN_LINK_CAN_INDEX           0
 
#if (((CAN_LINK_CAN_INDEX==0)&&(RTE_CAN_CAN1==0))||\
		 ((CAN_LINK_CAN_INDEX==1)&&(RTE_CAN_CAN2==0))\
		 )

	

 #error "This Can Not Configured for the Can Link!"

#endif
 


	
//<h> IMU
	//<o1>SPI Index  <1=> SPI1 <2=> SPI2  <3=> SPI3  <4=> SPI4 
	//<o2>IMU SENSOR TYPE  <0=> MPU9255 <1=> ICM42688-P 
//</h>

#define IMU_SENSOR_SPI_INDEX 1
#define IMU_SENSOR_TYPE 1
#define IMU_SENSOR_CLOCK_FNC IOMUXC_GPIO_EMC_02_GPIO4_IO02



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
