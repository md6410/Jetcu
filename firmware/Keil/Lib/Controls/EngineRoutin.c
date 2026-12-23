#include "main.h"

static EngineModeType currentEngineMode=STOP_ENGINE_MODE;


void forceStopEngine(void);
 
void setEngineSpeed(float thr){// 0 - 100
	
	
}

EngineModeType getEngineMode(void){
	
	return currentEngineMode;
}

bool setEngineMode(EngineModeType mode){
	
	
	return true;
}

//*******************************************************************************************************
void startProcessRoutin(bool reset ){	
	
	static EngineStartRoutinStatusEnum startStatus=ENGINE_START_STATUS_NOT_START;	
	static uint32_t preTime=0,preTimeRateControl=0;
	
	if(reset){
		startStatus=ENGINE_START_STATUS_NOT_START;
		return;
	}

	
	switch(startStatus){
		
 

			case ENGINE_START_STATUS_NOT_START:
				//Initiate Start Engine
				forceStopEngine();//Stop & ResetAllValue
				setEngineSpeed(50);//IDLE SPEED
			
			
				startStatus=ENGINE_START_STATUS_WAIT_SEPARATOR_RPM;//Go to Next Stage
				getMs(&preTime);
			break;
			
			
			case ENGINE_START_STATUS_WAIT_SEPARATOR_RPM:
				
				if(getSeparatorRpm()<SEPARATOR_RPM){
					
					
					if(!requestSeparatorRpm(SEPARATOR_RPM)|(getDifferentialTimeSec(preTime)>SEPARATOR_WAIT_TIME)){			
						setEngineError(OIL_SEPARATOR_ERROR);
						forceStopEngine();//Stop & ResetAllValue
						break;
					} 
					
				}else{
					startStatus=ENGINE_START_STATUS_CHECK_OIL_PRESSURE_SWITCH;//Go to Next Stage
				}
			break;
			
			
			case ENGINE_START_STATUS_CHECK_OIL_PRESSURE_SWITCH:
				
				if(!getPressSw()){
					
					setEngineError(OIL_PRESSURE_LOSS);
					forceStopEngine();//Stop & ResetAllValue
		
				}else{
					startStatus=ENGINE_START_STATUS_WAIT_STARTER_RPM;//Go to Next Stage								
					getMs(&preTime);
				}
				
			break;
			
			
			case ENGINE_START_STATUS_WAIT_STARTER_RPM:
				
			
				if(getStarterRpm()<STARTER_MIN_RPM){
					
					
					if(!requestStarterRpm(STARTER_MIN_RPM)|(getDifferentialTimeSec(preTime)>STARTER_MIN_RPM_WAIT_TIME)){			
						setEngineError(STARTER_GENERATOR_ERROR);
						forceStopEngine();//Stop & ResetAllValue
						break;
					} 
					
				}else{
					startStatus=ENGINE_START_STATUS_IGNITION_FUEL_VALVE;//Go to Next Stage
				}
				
				
				
			break;
			
			
			case ENGINE_START_STATUS_IGNITION_FUEL_VALVE:
				setFuelValve(true);
				setIgnitionSw(true);
				startStatus=ENGINE_START_STATUS_FUEL_PUMP;//Go to Next Stage								
				getMs(&preTime);
			break;
			
	 
			case ENGINE_START_STATUS_FUEL_PUMP:
				setEngineRpmSetpointRpm(STARTER_MIN_RPM);			
				if(getDifferentialTimeSec(preTime)>IGNITION_MAX_WAIT_TIME){
					
					setEngineError(MIN_SPEED_NOT_REACHED_IN_TIME_LIMIT);//Add Extra Error later in here !
					forceStopEngine();//Stop & ResetAllValue
					
				}else if(getETG_Sensor()>=MIN_IGNITION_EGT_VAL){
					setIgnitionSw(false);
					startStatus=ENGINE_START_STATUS_MAX_STARTER_RPM;//Go to Next Stage								
					getMs(&preTime);
					
				}
 
				
				
			break;
			
				
				
			case 	ENGINE_START_STATUS_MAX_STARTER_RPM :
				
				if(getDifferentialTimeSec(preTime)>STARTER_MAX_RPM_WAIT_TIME){
						setEngineError(MIN_SPEED_NOT_REACHED_IN_TIME_LIMIT);//Add Extra Error later in here !
						setEngineMode(COOLING_ENGINE_MODE);//Cool Engine
				}else if(getValidEngineRpm()<ENGINE_MAX_START_RPM){
					 
					uint32_t tempRpm=STARTER_MIN_RPM+(((float)getDifferentialTimeMs(preTime)/1000.0f)*(float)(ENGINE_RPM_UP_TO_MAX_STARTER_RPM_RATE));
					tempRpm=tempRpm>ENGINE_MAX_START_RPM?ENGINE_MAX_START_RPM:tempRpm;
					 
					if(!requestStarterRpm(tempRpm)){
						//Lost Conection Between Starter Driver
						setEngineError(MIN_SPEED_NOT_REACHED_IN_TIME_LIMIT);//Add Extra Error later in here !
						setEngineError(I2C_INTERFACE_ERROR);//Add Extra Error later in here !
						setEngineMode(COOLING_ENGINE_MODE);//Cool Engine
						
					}
					setEngineRpmSetpointRpm(tempRpm);	
				
				
				
				}else {
					startStatus=ENGINE_START_STATUS_STARTER_OFF_CHECK_ENGINE_RUNNING;//Go to Next Stage								
					getMs(&preTime);
					
				} 
 
			break;
			
			
			
			case ENGINE_START_STATUS_STARTER_OFF_CHECK_ENGINE_RUNNING:
				
				setStarterGateDriverStatus(false);
				if(getDifferentialTimeSec(preTime)>ENGINE_CHECK_STABLE_RPM_AFTER_STARTER_OFF_WAIT_TIME){
					if(getValidEngineRpm()<(ENGINE_MAX_START_RPM-ENGINE_CHECK_STABLE_RPM_AFTER_STARTER_OFF_RPM_TELORANCE)){
						setEngineError(MIN_SPEED_NOT_REACHED_IN_TIME_LIMIT);//Add Extra Error later in here !
					  setEngineMode(COOLING_ENGINE_MODE);//Cool Engine
					}else{
						
						startStatus=ENGINE_START_STATUS_GO_IDLE_RPM;//Go to Next Stage								
						getMs(&preTime);
						getMs(&preTimeRateControl);
					}
					
				}
			break;
			 
			
			case ENGINE_START_STATUS_GO_IDLE_RPM:
				if(getDifferentialTimeSec(preTime)>ENGINE_REACH_IDLE_RPM_TIME_OUT){
						setEngineError(MIN_SPEED_NOT_REACHED_IN_TIME_LIMIT);//Add Extra Error later in here !
					  setEngineMode(COOLING_ENGINE_MODE);//Cool Engine
				}else if(getValidEngineRpm()<ENGINE_IDLE_RPM){
					 
					uint32_t tempRpm=getValidEngineRpm()+(((float)getDifferentialTimeMs(preTimeRateControl)/1000.0f)*(float)(ENGINE_RPM_UP_TO_IDLE_RPM_RATE));
					getMs(&preTimeRateControl);
					tempRpm=tempRpm>ENGINE_IDLE_RPM?ENGINE_IDLE_RPM:tempRpm;
 
					setEngineRpmSetpointRpm(tempRpm);	
 
				}else{
					startStatus=ENGINE_START_STATUS_DC_DC_ON;//Go to Next Stage								
					getMs(&preTime);
					
				}
			
				
			break;
			
			
			case ENGINE_START_STATUS_DC_DC_ON:
				if((getInputVoltage()>GENERATOR_MIN_VOLTAGE)&&(getInputVoltage()<GENERATOR_IDLE_MAX_SAFE_VOLTAGE)){
					setDcDc28VEnStatus(true);
					startStatus=ENGINE_START_STATUS_IDLE;//Go to Next Stage								
					getMs(&preTime);
				}else{
						setEngineError(STARTER_GENERATOR_ERROR);//Add Extra Error later in here !
					  setEngineMode(COOLING_ENGINE_MODE);//Cool Engine
				}
				
			break;
			
			
			case ENGINE_START_STATUS_IDLE:
					startStatus=ENGINE_START_STATUS_NOT_START;//reset for next Start
				  setEngineMode(FUNCTION_ENGINE_MODE); 
			break;
	
}
	
		
		
		
		
		
}
void coolingProcessRoutin(bool reset){
 static	EngineCoolingRoutinStatusEnum  coolingStatus=ENGINE_COOLING_STATUS_NOT_RUN;
 static uint32_t preTime=0 ;
	
	if(reset){
		coolingStatus=ENGINE_COOLING_STATUS_NOT_RUN;
		return ;
	}
	
	
	switch(coolingStatus){
		
		case ENGINE_COOLING_STATUS_NOT_RUN:
			forceStopEngine();//Turn Off All
			requestSeparatorRpm(SEPARATOR_RPM);
			setSeparatorGateDriverStatus(true);
			coolingStatus=ENGINE_COOLING_STATUS_MAINTAINE_RPM_CHECK_TEMP;
			getMs(&preTime);
		break;
		
		case ENGINE_COOLING_STATUS_MAINTAINE_RPM_CHECK_TEMP:
			if(getDifferentialTimeSec(preTime)>ENGINE_COOLING_DONE_MAX_TIME){
				forceStopEngine();//Turn Off All
			}else if(getETG_Sensor()>ENGINE_COOLING_DONE_EGT_TEMP){
				
						if(getValidEngineRpm()<(ENGINE_COOLING_MIN_RPM+ENGINE_COOLING_MIN_RPM_TELORANCE)){
							
							if(!requestStarterRpm(ENGINE_COOLING_MIN_RPM)){
								
								setEngineError(STARTER_GENERATOR_ERROR);
								forceStopEngine();//Stop & ResetAllValue
								break;
								
							}
							setStarterGateDriverStatus(true);
							
						}else{
							setStarterGateDriverStatus(false);				
						}
				
			}else{
				forceStopEngine();//Turn Off All
				setEngineMode(STOP_ENGINE_MODE); 
			}
		break;
		
		
		
	}
}
void coldCrankProcessRoutin(bool reset){
	
static	EngineColdCrankRoutinStatusEnum  coldCrankStatus=ENGINE_COLD_CRANK_STATUS_NOT_RUN;
static uint32_t preTime=0 ;
	
	if(reset){
		coldCrankStatus=ENGINE_COLD_CRANK_STATUS_NOT_RUN;
		return ;
	}
	
	
	switch(coldCrankStatus){
		
		case ENGINE_COLD_CRANK_STATUS_NOT_RUN:
			forceStopEngine();//Turn Off All
 			requestSeparatorRpm(SEPARATOR_RPM);
			setSeparatorGateDriverStatus(true);
			coldCrankStatus=ENGINE_COLD_CRANK_STATUS_ENGAGED;
			getMs(&preTime);
		break;
		
		case ENGINE_COLD_CRANK_STATUS_ENGAGED:
			
			if(getDifferentialTimeSec(preTime)>COLD_CRANK_STARTER_ENGAGED_TIME){
				setStarterGateDriverStatus(false);
				requestStarterRpm(0);
			}else{
				
				if(!requestStarterRpm(COLD_CRANK_MAX_RPM)){
					
					setEngineError(STARTER_GENERATOR_ERROR);
					forceStopEngine();//Stop & ResetAllValue
					break;
					
				}
				setStarterGateDriverStatus(true);
				
				
			}
			if(getDifferentialTimeSec(preTime)>COLD_CRANK_SEPARATOR_ENGAGED_TIME){
				setSeparatorGateDriverStatus(false);
				requestSeparatorRpm(0);
			}else{
				
				if(!requestSeparatorRpm(SEPARATOR_RPM)){
					setEngineError(OIL_SEPARATOR_ERROR);
					forceStopEngine();//Stop & ResetAllValue
					break;	
				}
				setSeparatorGateDriverStatus(true);
			}
			if((getDifferentialTimeSec(preTime)>COLD_CRANK_STARTER_ENGAGED_TIME)&&(getDifferentialTimeSec(preTime)>COLD_CRANK_SEPARATOR_ENGAGED_TIME)){
				forceStopEngine();//Turn Off All
				coldCrankStatus=ENGINE_COLD_CRANK_STATUS_NOT_RUN;
				setEngineMode(STOP_ENGINE_MODE); 
			} 
			 
 
		break;
		
	}
	
	
	
	
	
	
	
}
void forceStopEngine(void){
	// Turn Off all Equipment and reset values. this is not coolig routin included
	setEngineMode(STOP_ENGINE_MODE);
	
	coolingProcessRoutin(true);
	coldCrankProcessRoutin(true);
	startProcessRoutin(true);
	
	setEnginePID_RpmStatus(false);
	
	setFuelValve(false);
	setIgnitionSw(false);
	
	setStarterGateDriverStatus(false);	
	setSeparatorGateDriverStatus(false);	
	setFuelGateDriverStatus(false);
	
	requestStarterRpm(0);
	requestSeparatorRpm(0);
	setFuelRpm(0);
	
	setDcDc28VEnStatus(false);
	
}



void functionEngineRoutin(void){
	
	//ACCEL_DECCEL_RATE
	
}
void engineRoutin(void){
	 
	 
	switch(currentEngineMode){
		
		case STOP_ENGINE_MODE:
			forceStopEngine();
		break;
		
		
		case COLD_CRANKING_ENGINE_MODE:
			coldCrankProcessRoutin(false);
		break; 
		
		
		case COOLING_ENGINE_MODE:
			coolingProcessRoutin(false);
		break; 
		
		
		case 	START_ENGINE_MODE:			
			startProcessRoutin(false);
		break; 
		
		
		case FUNCTION_ENGINE_MODE:
				functionEngineRoutin();
		break; 

	}
	
	
	
	
	
	
}