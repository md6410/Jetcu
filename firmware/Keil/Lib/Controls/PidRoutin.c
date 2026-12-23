#include "main.h"                         
 


static PidOut_TypeDef pidOut[LAST_PID_AP_OBJSID];
 void printPidOut(void){
	//ddebug("\r\n Pitch P:%d I:%d D:%d Total:%d ",pidOut[AIRPLANE_STAB_PITCH_PID_AP_OBJSID].P,pidOut[AIRPLANE_STAB_PITCH_PID_AP_OBJSID].I,pidOut[AIRPLANE_STAB_PITCH_PID_AP_OBJSID].D,pidOut[AIRPLANE_STAB_PITCH_PID_AP_OBJSID].outTottal);
//	ddebug("\t Roll P:%d I:%d D:%d Total:%d ",pidOut[AIRPLANE_STAB_ROLL_PID_AP_OBJSID].P,pidOut[AIRPLANE_STAB_ROLL_PID_AP_OBJSID].I,pidOut[AIRPLANE_STAB_ROLL_PID_AP_OBJSID].D,pidOut[AIRPLANE_STAB_ROLL_PID_AP_OBJSID].outTottal);
	//ddebug("\r\n X Dis%d H: %f d: %f P:%d I:%d D:%d Total:%d ",distankeeperAirplaneStatus,getDistanceFromHost(),keepDisAirplaneSetpoint,pidOut[AIRPLANE_FORMATION_DISTANCE_X_PID_AP_OBJSID].P,pidOut[AIRPLANE_FORMATION_DISTANCE_X_PID_AP_OBJSID].I,pidOut[AIRPLANE_FORMATION_DISTANCE_X_PID_AP_OBJSID].D,pidOut[AIRPLANE_FORMATION_DISTANCE_X_PID_AP_OBJSID].outTottal);

}
PidOut_TypeDef getPidOut(int index){

	return pidOut[index];
}

//*****************************************************************************************************
//*****************************************************************************************************
//																																																 	***
//																																																	***
//																			  	ENGINE RPM 																							***
//																																																	***
//																																																	***
//*****************************************************************************************************
//*****************************************************************************************************
static uint32_t engineRpmSetpoint=0;
static bool engineRpmStatus=false;

//**********************************PID ALGORITHEM********************************************
void setEnginePID_RpmStatus(bool status){
	engineRpmStatus=status;
}
 
void setEngineRpmSetpointRpm(uint32_t setPointRpm){
	engineRpmSetpoint=setPointRpm;
	engineRpmStatus=true;
}
void setEngineRpmSetpointPrecentage(float setPointPrecenrage){
	engineRpmSetpoint=(setPointPrecenrage/100.0f)*ENGINE_MAX_SAFE_RPM;
	engineRpmStatus=true;
} 
static int8_t engineRpm(float pitch,bool reset){
	static float preVal=0,Integral=0,preDerivative=0;
	bool ID_status=true;
	if(reset){
		preVal=0;
		Integral=0;
		preDerivative=0;
		return 0;
	}
 
 
	//return calculatePid(getSensorsVal()->pitch,pitch,&preVal,&Integral,&preDerivative,125,-125,*getPidSettings(AIRPLANE_STAB_PITCH_PID_AP_OBJSID),ID_status,
	//	&pidOut[AIRPLANE_STAB_PITCH_PID_AP_OBJSID],getPidSettings(AIRPLANE_STAB_PITCH_PID_AP_OBJSID)->useExValAsD!=0,getGyroAsDVal(getPidSettings(AIRPLANE_STAB_PITCH_PID_AP_OBJSID)->useExValAsD));
return 0;
}
 
static void rpmEngineRoutin(void){
		
//	if(engineRpmStatus)setFcsValue(FCS_ELE,engineRpm(engineRpmSetpoint,false));
	//else engineRpm(engineRpmSetpoint,true);

 
}
 
//***********************************ROUTINS*********************************************
void enginePidRoutin(void){
 

  rpmEngineRoutin();

 
}

 
