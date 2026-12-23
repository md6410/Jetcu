#include "main.h"

#define MaxGlobalTime 4294967295

#define MAX_FUNC_VAL 5
DelayFunc CheckFunc[MAX_FUNC_VAL];

uint32_t getdelayGlobalTime(void){
	return osRtxInfo.kernel.tick/(OS_TICK_FREQ/1000);
} 
int8_t getNextCheckFuncNum(void){
	uint8_t i=0;
	for(i=0;i<MAX_FUNC_VAL;i++){
		if(!CheckFunc[i].isRegistered)return i;
	}
	return FULL;
}
int8_t registerCheckFunction(void (*func)(void)){	
	if(getNextCheckFuncNum()==FULL)return FULL;
	CheckFunc[getNextCheckFuncNum()].func=func;
	CheckFunc[getNextCheckFuncNum()].isRegistered=true;
	return SUCCESS;
}
void callCheckFunctions(void){
	uint8_t i=0;
	for(i=0;i<MAX_FUNC_VAL;i++){
		if(CheckFunc[i].isRegistered)CheckFunc[i].func();
	}
}
/*void delayTick (void) {
	callCheckFunctions();
	if(delayGlobalTime++>MaxGlobalTime)delayGlobalTime=0;
		
}*/



void getMs(uint32_t *timestamp){
	*timestamp=getdelayGlobalTime();
}

float getDifferentialTimeMs(uint32_t PreTime){	
	if(getdelayGlobalTime()>PreTime){		 
		return (float)((float)(getdelayGlobalTime()-PreTime));		
	}else if(getdelayGlobalTime()<PreTime){	
		return(float)((float)((MaxGlobalTime-PreTime)+getdelayGlobalTime()));
	}else return 0;
}
float getDifferentialTimeSec(uint32_t PreTime){	
	return getDifferentialTimeMs(PreTime)/1000.0f;
}
bool isTimeReachSec(uint16_t Time,uint8_t Mode,uint8_t Num){
	static uint32_t preTime[50]={0,0,0,0,0};

	if(Mode==START_NOW){
		preTime[Num]=getdelayGlobalTime();
		return true;
	}else if(Mode==CHECK_IT){
		if(getDifferentialTimeSec(preTime[Num])>=Time)return true;
		else return false;
	}
	return false;

}
bool isTimeReachMs(uint16_t Time,uint8_t Mode){
	static uint32_t preTime=0;
	if(Mode==START_NOW){
		preTime=getdelayGlobalTime();
		return true;
	}else if(Mode==CHECK_IT){
		if(getDifferentialTimeMs(preTime)>=Time)return true;
		else return false;
	}
	return false;
}
void waitSec(uint16_t Time){
	isTimeReachSec(0,START_NOW,0);	
	while(!isTimeReachSec(Time,CHECK_IT,0));
}
void waitSecUntil(uint16_t Time,int8_t *var,int8_t eq){
	isTimeReachSec(0,START_NOW,0);	
	while(!isTimeReachSec(Time,CHECK_IT,0)&&(*var!=eq));
}
void waitMs(uint16_t Time){
	isTimeReachMs(0,START_NOW);	
	while(!isTimeReachMs(Time,CHECK_IT));
}
void waitMsUntil(uint16_t Time,int8_t *var,int8_t eq){
	isTimeReachMs(0,START_NOW);	
	while(!isTimeReachMs(Time,CHECK_IT)&&(*var!=eq));
}

void delay(uint32_t tick) {
volatile uint32_t i=0;
	for(i=0;i<(tick*1000);i++);
}

