#include "main.h"

float dcToDcCurrentVoltage=28,dcToDcMaxCurrent=0;
bool dcToDcStatus=true;
void setDcToDcStatus(bool status){
	dcToDcStatus=status;
}
void setDcDcVoltage(float Volt){
	
	dcToDcCurrentVoltage=Volt;
}
void setDcDc28VEnStatus(bool status){
	
	
}
bool getDcDc28VEnStatus(void){
	
	return dcToDcStatus;
}
	static PidOut_TypeDef pidOut;
int16_t dcTodcVoltagePidRoutin(float inputVoltage,float measureOutVolt,float measureOutAmp,float voltOutSetPoint,float maxAmp,bool reset){
	static float PreviousError=0, Integral=0, preDerivative=0,preOut=0;

	static const Pid_TypeDef rates={
		
	.cycle=DC_DC_OUTPUT_VOLTAGE_LOOP_RATE,
	.useExValAsD=false,
	.dlpfdCo_D=0,
	
	.effectOfAll_P=DC_DC_OUTPUT_VOLTAGE_PID_P_EFFECT,
	.spdEffCoe_P=(float)DC_DC_OUTPUT_VOLTAGE_PID_P_RATE/10.0f,
	
	.effectOfAll_I=DC_DC_OUTPUT_VOLTAGE_PID_I_EFFECT,
	.spdEffCoe_I=(float)DC_DC_OUTPUT_VOLTAGE_PID_I_RATE/10.0f,
	
	.effectOfAll_D=DC_DC_OUTPUT_VOLTAGE_PID_D_EFFECT,
	.spdEffCoe_D=(float)DC_DC_OUTPUT_VOLTAGE_PID_D_RATE/10.0f,
	
	};
 
	if(reset){
		PreviousError=0, Integral=0, preDerivative=0,preOut=0;	
			setDcToDcFreqDuty(DC_DC_OUTPUT_VOLTAGE_FREQUENCY,0,true);
		return 0;
	}
	

	float out= calculatePid(measureOutVolt,voltOutSetPoint,&PreviousError,&Integral,&preDerivative,300,-300,rates,true,&pidOut,false,0);
	if(out!=preOut){
		
		preOut=out;
 
			//*******************FEED FORWARD****************** 
		float ErrorF=500;
		if(inputVoltage!=0){
			ErrorF=(( voltOutSetPoint/inputVoltage)*1000.0f);
		}
	
	//ErrorF+=ErrorF*measureOutAmp*Rates.spdEffCoe_D;
	
		ErrorF=constrainF(ErrorF+preOut ,900,100);
 
		
		setDcToDcFreqDuty(DC_DC_OUTPUT_VOLTAGE_FREQUENCY,ErrorF,false);
	}

	return preOut;
}
 
 int16_t currentPidOut=0;
void printDcToDc(void){
	
		
	//	ddebug("\r\n input:%2.3f Volts: %f Amps: %f Watts: %f PID Out: %d",inputVoltage,outVolts,amps,watts,currentPidOut);
	//ddebug("\r\n  volt: %f  PID Out: %d", outVolts,currentPidOut);
	
	ddebug("\r\n involt:%f VoltsAcs:%3.2f VoltsAdc:%3.2f Volts:%3.2f Amp:%3.2f  TOT:%d  P:%d  I:%d  D:%d  Out All:%d", getJetcuSensor()->generatorVoltage, getJetcuSensor()->outPutVoltACS, getJetcuSensor()->outPutVoltAdc, getJetcuSensor()->outPutVolt,0,pidOut.outTottal,pidOut.P,pidOut.I,pidOut.D,currentPidOut);
	

}
void dcTodcRoutin(void){
 
		if(getJetcuSensor()->generatorVoltage<10){
			 	dcTodcVoltagePidRoutin(0,0,0,0,0,true);
				currentPidOut=0;
		}else{ 
			currentPidOut=dcTodcVoltagePidRoutin(getJetcuSensor()->generatorVoltage,getJetcuSensor()->outPutVolt,getJetcuSensor()->outPutAmps,dcToDcCurrentVoltage,dcToDcMaxCurrent,false);
	 	}
		
		
}




