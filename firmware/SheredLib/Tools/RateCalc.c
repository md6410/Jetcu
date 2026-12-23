#include "main.h"
 
static double Rate[MaxRateIndex]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static uint32_t RateRaw[MaxRateIndex]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static uint32_t preTime[MaxRateIndex]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static uint32_t resetTimer[MaxRateIndex]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
static RATE_TypeDef errorRate[MaxRateIndex]={{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0},{0,0,0}};

	

RATE_TypeDef *getErrorRate(uint8_t index){
	
	return &errorRate[index];
}
RATE_TypeDef getNextErrorRate(uint8_t index){
static 	RATE_TypeDef nullRate={false,0,0};
	for(int i=0;i<MaxRateIndex;i++){
		if(errorRate[i].status){		
			if(index==0){
				return errorRate[i];
			}else 	if(index>0) index--;
		}
		
	}
	return nullRate;
}
void updateRate(rates RateNum){
	if(RateNum>=MaxRateIndex)return;
	RateRaw[RateNum]++;
}
void calculateRates(void){
	static uint8_t timerError=0;
	uint8_t i=0,Status=0;
	for(i=0;i<MaxRateIndex;i++){
		if(RateRaw[i]>3){
			Rate[i]=(float)RateRaw[i]/(float)getDifferentialTimeSec(preTime[i]);
			getMs(&preTime[i]);
			RateRaw[i]=0;
			getMs(&resetTimer[i]);
		}else if(RateRaw[i]==0){
			Rate[i]=0;	
			getMs(&resetTimer[i]);			
		}else if(getDifferentialTimeSec(resetTimer[i])>2){
			Rate[i]=0;
			RateRaw[i]=0;
			getMs(&resetTimer[i]);
		}
	}

	for(i=0;i<MaxRateIndex;i++){
		if(expectedRate[i][1]){
			
			if((expectedRate[i][0]-Rate[i])>10){
				Status=2;	
				errorRate[i].status=true;
				errorRate[i].type=i;
				errorRate[i].expectedRate=expectedRate[i][0];
				errorRate[i].rates=Rate[i];
			//	ddebug("\r\n H:%d ",i);
			}else if((expectedRate[i][0]-Rate[i])>5){
				Status=1;
				errorRate[i].status=true;
				errorRate[i].type=i;
				errorRate[i].expectedRate=expectedRate[i][0];
				errorRate[i].rates=Rate[i];
				//ddebug("\r\n Q:%d ",i);
			}else{
				errorRate[i].status=errorRate[i].expectedRate=errorRate[i].rates=0;
			}
			
		}
 
	}
	if(Status==1){
		if(timerError++>3){
			//	clearError(RATES_CRITICAL_ERROR);
			//	setError(RATES_SLOW_ERROR);	
				timerError=0;			
		}

	}else if(Status==2){
		if(timerError++>3){
		//	clearError(RATES_SLOW_ERROR);
			//setError(RATES_CRITICAL_ERROR);
			timerError=0;			
		}			
	}else{	
		timerError=0;
			//clearError(RATES_CRITICAL_ERROR|RATES_SLOW_ERROR);
	}
}
float getRate(rates RateNum){
	if(RateNum>=MaxRateIndex)return 0;
	return   Rate[RateNum];
}
void printAllRate(void){
 
static const	char name[MaxRateIndex][12]={
	"mainTh","EnginePid","Engine","Sync","Data","BLDC" 
	};
uint8_t i=0;
 
	for(i=0;i<17;i++){
		if(expectedRate[i][1])ddebug("\r\n%-10s Desire: %7.2lf Mes: %7.2lf",name[i],expectedRate[i][0],Rate[i]);
	}
	 ddebug("\r");
for(i=0;i<50;i++)ddebug("-");
	
 	ddebug("\r\n CPU: %d %  Ram: %D",getCpuLoad(),getRamUsage());
};
 
void printRate(rates RateNum){
	ddebug("\r\n Rate%d: %4.2f",RateNum,getRate(RateNum));
}

void printCpuRamUsage(void){
	 	ddebug("\r\n CPU: %d %  Ram: %D",getCpuLoad(),getRamUsage());
}



