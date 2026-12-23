/*
 * Copyright (c) 2013-2023 Arm Limited. All rights reserved.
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
 * -----------------------------------------------------------------------------
 *
 * $Revision:   V5.2.0
 *
 * Project:     CMSIS-RTOS RTX
 * Title:       RTX Configuration
 *
 * -----------------------------------------------------------------------------
 */
 
#include "cmsis_compiler.h"
#include "rtx_os.h"
 
#include "rtx_os.h"
 #include "main.h"
 
static uint32_t ramUsage=0;
static volatile uint32_t cpuLoadRaw=0;
static uint8_t cpuLoad=0;
uint8_t getCpuLoad(void){
	
	
	return cpuLoad;
}
uint32_t getRamUsage(void){
		return ramUsage;
}
void calculateThreadRamLoad(void){
	uint8_t i=0;
//	uint32_t freeRam;
 ramUsage=0;
	for(i=0;i<10;i++){
		if(threadIDs[i]!=NULL){
			if(osThreadGetStackSpace(threadIDs[i])<100){
				eerror("\r\nMem Low : %d",i);
			//	setError(LOW_RAM_ERROR);
			}
			ramUsage+=osThreadGetStackSize(threadIDs[i])-osThreadGetStackSpace(threadIDs[i]);
		}
	}
 
	
}
void calculateCpuLoad(void){
 static uint32_t tempTimecheck=0;
	static uint8_t failTimer=0,preCpuUsage=0;
	
	if(cpuLoadRaw==0){	
		if(getDifferentialTimeMs(tempTimecheck)>10000){
			getMs(&tempTimecheck);
			cpuLoad=100;
		}else if((cpuLoad<100)&&(getDifferentialTimeMs(tempTimecheck)>1000)){
			cpuLoad=preCpuUsage+(uint8_t)((float)(1.0f-(float)(1000.0f/getDifferentialTimeMs(tempTimecheck)))*100);
			//ddebug("\r\n T: %f",getDiffrencialTimeMs(tempTimecheck));
		}
		
	}else if(cpuLoadRaw>800){
		getMs(&tempTimecheck);
		preCpuUsage=cpuLoad=(uint8_t)((double)(1.0-(double)(1000.0/(double)cpuLoadRaw))*100);
		cpuLoadRaw=0;
	}
	if(cpuLoad>90){
		if(failTimer++>2){
			failTimer=0;
			//setError(CPU_HIGH_ERROR);
		}	
	}else{
		//clearError(CPU_HIGH_ERROR);
		failTimer=0;
	}
}
 

// OS Idle Thread
__WEAK __NO_RETURN void osRtxIdleThread (void *argument) {
  (void)argument;
 static uint32_t contIdle=0,tempTime=0;
  for (;;) {
 
		if(contIdle++>17000000){
			cpuLoadRaw=(uint8_t)(getDifferentialTimeMs(tempTime));
			getMs(&tempTime);
			contIdle=0;
		}
	//	RateRaw[19]++;
		//updateRate(19);
	}
}
 
// OS Error Callback function
__WEAK uint32_t osRtxErrorNotify (uint32_t code, void *object_id) {
  (void)object_id;

  switch (code) {
    case osRtxErrorStackOverflow:
			//setError(STACK_OVER_ERROR);
      // Stack overflow detected for thread (thread_id=object_id)
      break;
    case osRtxErrorISRQueueOverflow:
			//setError(STACK_OVER_ERROR);
      // ISR Queue overflow detected when inserting object (object_id)
      break;
    case osRtxErrorTimerQueueOverflow:
			//setError(STACK_OVER_ERROR);
      // User Timer Callback Queue overflow detected for timer (timer_id=object_id)
      break;
    case osRtxErrorClibSpace:
      // Standard C/C++ library libspace not available: increase OS_THREAD_LIBSPACE_NUM
      break;
    case osRtxErrorClibMutex:
      // Standard C/C++ library mutex initialization failed
      break;
    default:
      // Reserved
      break;
  }
  for (;;) {}
//return 0U;
}


