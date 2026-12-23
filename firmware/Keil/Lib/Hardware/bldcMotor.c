#include "main.h"

uint32_t sepRpmSetpoint=0;
float amp=0,volt=0;


#include "fsl_pwm.h"

 
void printSepValues(void){
 
	 ddebug("\r\nRPM:%d  RPM Setpoint:%d  Amp:%f  VoltIn: %f",getSeparatorRpm(),sepRpmSetpoint,amp,volt);
 
		  
}
 


void setFuelGateDriverStatus(bool status){
	
	
}
 

 
bool setFuelRpm(uint16_t rpm){
	
	
	
	return true;
	
}
int32_t getFuelRpm(void){
	
	
	return 0;
}
 
void bldcRoutin(void){
	
	
sepSpeedControlLoop();
		
}
bool bldcMotorInit(void){
 
//  sepOpenLoop();

return true;
}