#ifndef MAIN_H 
#define MAIN_H

 
/******OS & System Headers*****/

#include <stdio.h>
#include <stdarg.h>
#include <math.h>
#include <string.h>
#include <ctype.h>
#include "TypeDefs.h"
#include "RTE_Components.h"
#include  CMSIS_device_header
#include "cmsis_os2.h"
#include "os_tick.h"
#include "rtx_os.h"
#include <RTX_Config.h>
#include <float.h> // FLT_MAX
extern osRtxInfo_t osRtxInfo;
extern osThreadId_t threadIDs[11];

/******Driver*****/
#include "Driver_USART.h"               // ARM::CMSIS Driver:USART:Custom
#include "Driver_SPI.h"                 // ARM::CMSIS Driver:SPI
#include "Driver_I2C.h"									// ARM::CMSIS Driver:I2C
#include "Driver_CAN.h"									// ARM::CMSIS Driver:CAN
#include "RTE_Device.h"                 // Keil::Device:Startup


/******FSL*****/
#include "fsl_cmp.h"


/******General*****/
#include "VarParser.h"
#include "RateCalc.h"
#include "Filter.h" 
#include "Pid.h"
#include "MathTools.h"
#include "checksum.h"
#include "Debuging.h"
#include "Delay.h"
#include "DateConvertor.h"
 
/******Hardware*****/
#include "Eeprom.h" 
#include "bldcMotor.h"
#include "ACS37800.h"
#include "ICM42688-P.h"
#include "dcToDcControl.h"

/******Tools*****/
#include "PidRoutin.h"
#include "EngineRoutin.h"
#include "Safety&Control.h"
#include "SyncData&Settings.h"

float getVolt(void);

void initializeHardware(void);

//***************************************************************************
uint32_t getRamUsage(void);
void calculateThreadRamLoad(void);
uint8_t getCpuLoad(void);
void calculateCpuLoad(void);
bool isSystemSatble(void);
bool getApDateLockStatus(void);
bool getApDistanceLockStatus(void);
#endif 

