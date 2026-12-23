#include "main.h"




static float outputVoltageSetpoint=ENGINE_NOMINAL_VOLTAGE_OUT,outputMaxCurrentSetpoint=ENGINE_MAX_SAFE_CURRENT_OUT;
static volatile float trimVoltageForCurrentLimit=0;

//Sensors
jetcu_sensor_type jetcuSensor={

.outPutVolt = 0.0, .outPutAmps = 0.0,.outPutWatts = 0.0,
.generatorVoltage=0,
.egtTempSensor=0,.citTempSensor=0,.intTempSensor=0
	
};

 
jetcu_sensor_type* getJetcuSensor(void){
	
	return &jetcuSensor;
}
void setOutputVoltage(float volt){
	if((volt>ENGINE_MAX_VOLTAGE_OUT)&&(volt<ENGINE_MIN_VOLTAGE_OUT))return;
	outputVoltageSetpoint=volt;
}
void setOutputCurrent(float amp){
	if(amp<ENGINE_MAX_SAFE_CURRENT_OUT)return;
	outputMaxCurrentSetpoint=amp;
}

uint32_t getValidEngineRpm(void){
return 	0; //getApDateLockStatus Bemf Or BLDC driver Rpm
}

//output Voltage control and limits 
/*void controlOuputVoltageRoutin(float measureVolt,bool reset){
	static float PreviousError=0, Integral=0, preDerivative=0,preOut=0;
	static PidOut_TypeDef pidOut;
	static const Pid_TypeDef rates={
		
	.cycle=OUTPUT_VOLTAGE_TRIM_LOOP_RATE,
	.useExValAsD=false,
	.dlpfdCo_D=0,
	
	.effectOfAll_P=OUTPUT_VOLTAGE_TRIM_PID_P_EFFECT,
	.spdEffCoe_P=(float)OUTPUT_VOLTAGE_TRIM_PID_P_RATE/10.0f,
	
	.effectOfAll_I=OUTPUT_VOLTAGE_TRIM_PID_I_EFFECT,
	.spdEffCoe_I=(float)OUTPUT_VOLTAGE_TRIM_PID_I_RATE/10.0f,
	
	.effectOfAll_D=OUTPUT_VOLTAGE_TRIM_PID_D_EFFECT,
	.spdEffCoe_D=(float)OUTPUT_VOLTAGE_TRIM_PID_D_RATE/10.0f,
	
	};
 
	if(reset){
		PreviousError=0, Integral=0, preDerivative=0,preOut=0;	
	}
	float tempF=((float)(trimVoltageForCurrentLimit*OUTPUT_CURRENT_TRIM_MAX_EFFECT_ON_VOLTAGE)/2048.0f);
	measureVolt=measureVolt+tempF>0?0:tempF;
	
	
	float out= calculatePid(measureVolt,outputVoltageSetpoint,&PreviousError,&Integral,&preDerivative,2048,-2048,rates,true,&pidOut,false,0);
	if(out!=preOut){
		
		preOut=out;
		
		setVoltageTrimFast((uint16_t)(2048-preOut));
	}

}*/
//output Current control and limits
void controlOuputCurrentRoutin(float measureAmp,bool reset){
	static float PreviousError=0, Integral=0, preDerivative=0,preOut=0;
	static PidOut_TypeDef pidOut;
	static const Pid_TypeDef rates={
		
	.cycle=OUTPUT_CURRENT_TRIM_LOOP_RATE,
	.useExValAsD=false,
	.dlpfdCo_D=0,
	
	.effectOfAll_P=100,
	.spdEffCoe_P=(float)OUTPUT_CURRENT_TRIM_PID_P_RATE/10.0f,
	
	.effectOfAll_I=50,
	.spdEffCoe_I=(float)OUTPUT_CURRENT_TRIM_PID_I_RATE/10.0f,
	
	.effectOfAll_D=0,
	.spdEffCoe_D=(float)OUTPUT_CURRENT_TRIM_PID_D_RATE/10.0f,
	
	};
	if(reset){
		PreviousError=0, Integral=0, preDerivative=0,preOut=0;	
	}
	
	float out= calculatePid(measureAmp,outputVoltageSetpoint,&PreviousError,&Integral,&preDerivative,2048,-2048,rates,true,&pidOut,false,0);
	if(out!=preOut){
		
		preOut=out;
		
		trimVoltageForCurrentLimit=preOut;
	}

}
//inputVoltageControl and limits
void controlInputVoltageRoutin(float measureVolt,bool reset){
	static float PreviousError=0, Integral=0, preDerivative=0,preOut=0;
	static PidOut_TypeDef pidOut;
	static const Pid_TypeDef rates={
		
	.cycle=INPUT_VOLTAGE_TRIM_LOOP_RATE,
	.useExValAsD=false,
	.dlpfdCo_D=0,
	
	.effectOfAll_P=INPUT_VOLTAGE_TRIM_PID_P_EFFECT,
	.spdEffCoe_P=(float)INPUT_VOLTAGE_TRIM_PID_P_RATE/10.0f,
	
	.effectOfAll_I=INPUT_VOLTAGE_TRIM_PID_I_EFFECT,
	.spdEffCoe_I=(float)INPUT_VOLTAGE_TRIM_PID_I_RATE/10.0f,
	
	.effectOfAll_D=INPUT_VOLTAGE_TRIM_PID_D_EFFECT,
	.spdEffCoe_D=(float)INPUT_VOLTAGE_TRIM_PID_D_RATE/10.0f,
	
	};
	if(reset){
		PreviousError=0, Integral=0, preDerivative=0,preOut=0;	
	}
 
	
	float out= calculatePid(measureVolt,GENERATOR_MAX_SAFE_VOLTAGE,&PreviousError,&Integral,&preDerivative,2048,-2048,rates,true,&pidOut,false,0);
	if(out!=preOut){
		
		preOut=out;
		
	//	setVoltageTrimFast((uint16_t)(2048-preOut));
	}

}
//TempControl And Limits
void controlEgtMaxTempRoutin(float measureTemp,bool reset){
	static float PreviousError=0, Integral=0, preDerivative=0,preOut=0;
	static PidOut_TypeDef pidOut;
	static const Pid_TypeDef rates={
		
	.cycle=INPUT_VOLTAGE_TRIM_LOOP_RATE,
	.useExValAsD=false,
	.dlpfdCo_D=0,
	
	.effectOfAll_P=EGT_MAX_TEMP_CONTROL_PID_P_EFFECT,
	.spdEffCoe_P=(float)EGT_MAX_TEMP_CONTROL_PID_P_RATE/10.0f,
	
	.effectOfAll_I=EGT_MAX_TEMP_CONTROL_PID_I_EFFECT,
	.spdEffCoe_I=(float)EGT_MAX_TEMP_CONTROL_PID_I_RATE/10.0f,
	
	.effectOfAll_D=EGT_MAX_TEMP_CONTROL_PID_D_EFFECT,
	.spdEffCoe_D=(float)EGT_MAX_TEMP_CONTROL_PID_D_RATE/10.0f,
	
	};
	if(reset){
		PreviousError=0, Integral=0, preDerivative=0,preOut=0;	
	}
 
	
	float out= calculatePid(measureTemp,GENERATOR_MAX_SAFE_VOLTAGE,&PreviousError,&Integral,&preDerivative,2048,-2048,rates,true,&pidOut,false,0);
	if(out!=preOut){
		
		preOut=out;
		
	//	setVoltageTrimFast((uint16_t)(2048-preOut));
	}

}

void updateOutputVoltage(void){
	
	#define SampleADC 20
	#define BoundADC 50
	static int16_t readIndex=0,preOutVolt=0;
	static double outVoltTemp=0;
	int8_t temp;
//readAdcValues();
 
	
	#define EF 0.31f

 
	
	if(readIndex<SampleADC){		
		outVoltTemp+=getOutputVoltage();
  		readIndex++;
	}else{
		readIndex=0;
		
		lowPassFilterF(outVoltTemp/(float)SampleADC,&jetcuSensor.outPutVoltAdc,EF);
		jetcuSensor.outPutVolt =jetcuSensor.outPutVoltAdc*(getJetcuSensor()->outPutVoltACS/jetcuSensor.outPutVoltAdc);
		
		outVoltTemp=0;
		
		
		
	}
	
 
}
void updateInputVoltage(void){
	
	#define SampleADC 20
	#define BoundADC 50
	static int16_t readIndex=0,preVolt=0;
	static double voltTemp=0;
 
	
	#define EF 0.31f

 
	
	if(readIndex<SampleADC){		
		voltTemp+=getInputVoltage();
  		readIndex++;
	}else{
		readIndex=0;
		
		lowPassFilterF(voltTemp/(float)SampleADC,&jetcuSensor.generatorVoltage,EF);
		 		
		voltTemp=0;
 
	}
	
 
}
//Update Sensors
void updateSensors(void){
	

  if(readInstantaneous(&jetcuSensor.outPutVolt, &jetcuSensor.outPutAmps, &jetcuSensor.outPutWatts)){
		
		
	}else{
		
		//error read 
	}
		
	jetcuSensor.generatorVoltage=getInputVoltage();
	jetcuSensor.egtTempSensor=getETG_Sensor();
	jetcuSensor.citTempSensor=getCIT_Sensor();
	jetcuSensor.intTempSensor=getINT_Sensor();
}


void safetyControlRoutin(void){
	
	updateSensors();
	if(getDcDc28VEnStatus()){
		
	//	controlOuputVoltageRoutin(jetcuSensor.outPutVolt,false);
		controlOuputCurrentRoutin(jetcuSensor.outPutAmps,false);
		
	}else{
		
	//	controlOuputVoltageRoutin(0,true);
		controlOuputCurrentRoutin(0,true);
		
	}
 
	if(getEngineMode()==FUNCTION_ENGINE_MODE){
		
		controlEgtMaxTempRoutin(jetcuSensor.egtTempSensor,false);
		controlInputVoltageRoutin(jetcuSensor.generatorVoltage,false);
		
	}else{
		
		controlEgtMaxTempRoutin(0,true);
		controlInputVoltageRoutin(0,true);
		
	}
	
}



