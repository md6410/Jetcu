#include "main.h"
 
 
float calculatePid(float measuredValue,float SetPoint,float *PreviousError,float *Integral,float *preDerivative,float MaxOut,float MinOut,Pid_TypeDef Rates,bool I_D_Status,PidOut_TypeDef *pidOut,bool gyroAsD_status,float gyro){

	float Derivative=0,outPut=0,Error=0,ErrorP,Time=0;
	
	if(Rates.cycle!=0)Time=1.0f/(float)Rates.cycle;
	else Time=1.0f/100.0f;
	
 
	//*************************PRo*********************
	
	ErrorP=constrainF(((SetPoint-measuredValue)*Rates.spdEffCoe_P),Rates.effectOfAll_P,-Rates.effectOfAll_P);
 
	
	
	//********************Derivative*******************

	//I_D_Status=true;
	if(gyroAsD_status){	
		Derivative=constrainF( gyro*Rates.spdEffCoe_D,Rates.effectOfAll_D,-Rates.effectOfAll_D);
	}else	{
		Error=SetPoint-measuredValue;	
		Derivative=constrainF( ((float)(Error - *PreviousError)/Time)*Rates.spdEffCoe_D,Rates.effectOfAll_D,-Rates.effectOfAll_D);
	}

	if(Rates.dlpfdCo_D>0)	Derivative=lowPassFilterF(Derivative,preDerivative,Rates.dlpfdCo_D);
	*PreviousError=Error;
	
	
	
	//*********************Integral********************
	*Integral+=Rates.spdEffCoe_I*(SetPoint-measuredValue)*Time;
	
	*Integral=constrainF(*Integral,Rates.effectOfAll_I,-Rates.effectOfAll_I);
 
 
		
	if(!I_D_Status){
	//	Derivative=0;
	//	*preDerivative=0;
		*Integral=0;
	
	}else if((Rates.spdEffCoe_I==0)||(Rates.effectOfAll_I==0)){
		*Integral=0;
	}else if((Rates.spdEffCoe_D==0)||(Rates.effectOfAll_D==0)){
		Derivative=0;
		*preDerivative=0;
	}
	
	outPut=(ErrorP)+(*Integral)+(Derivative);
	outPut=constrainF(outPut,100,-100);
	
	pidOut->P=(ErrorP)>101?127:((ErrorP)<-101?-127:ErrorP);
	pidOut->I=*Integral>101?127:(*Integral<-101?-127:*Integral);
	pidOut->D=(Derivative)>101?127:((Derivative)<-101?-127:Derivative);	

	
	
	if(outPut>0)outPut=(outPut/100.f)*MaxOut;
	else outPut=(outPut/100.f)*-MinOut;
	
	pidOut->outTottal=outPut;
	
//	time=Time, errorP=ErrorP,integral=*Integral,dervivative=Derivative,out=outPut;

	return outPut;
}

uint32_t calculatePiUint(uint32_t current, uint32_t setpoint, float *Integral, float Kp, float Ki, float dt, float maxIntegral,uint32_t maxOutput,uint32_t minOutput){
    
    float error, proportional, integral_term, output;
    
    // Calculate error
    error = (float)setpoint - (float)current;
    
    // Proportional term
    proportional = Kp * error;
    
    // Integral term with anti-windup
    *Integral += Ki * error * dt;
    
    // Prevent integral windup using provided max integral value
    if (*Integral > maxIntegral) {
        *Integral = maxIntegral;
    } else if (*Integral < -maxIntegral) {
        *Integral = -maxIntegral;
    }
    
    integral_term = *Integral;
    
    // Calculate PI output
    output = proportional + integral_term;
    
    // Add setpoint to the correction (feed-forward)
    output = (float)setpoint + output;
    
    // Constrain output  
    if (output > maxOutput) {
        output = maxOutput;
    } else if (output < minOutput) {
        output = minOutput;
    }
    
    return (uint32_t)output;
}
uint32_t calculatePiRpmBldc(uint32_t current, uint32_t setpoint, float *Integral, 
                                 float Kp, float Ki, float dt, float maxIntegral,
                                 uint32_t maxOutput, uint32_t minOutput,
                                 float measuredVoltage,    // Your actual battery voltage measurement
                                 float motorKv, 
                                 float motorResistance,
                                 float measuredCurrent) {   // Your actual current measurement
    if(setpoint==0){
			*Integral=0;
			return 0;
		}
    float error, proportional, integral_term, output;
    
    // Calculate error
    error = (float)setpoint - (float)current;
    
    // Proportional term
    proportional = Kp * error;
    
    // Integral term with anti-windup
    *Integral += Ki * error * dt;
    
    if (*Integral > maxIntegral) {
        *Integral = maxIntegral;
    } else if (*Integral < -maxIntegral) {
        *Integral = -maxIntegral;
    }
    
    integral_term = *Integral;
    
    // Calculate PI correction
    float correction = proportional + integral_term;
    
    // PHYSICS-BASED FEEDFORWARD CALCULATION:
    
    // Step 1: Calculate Back-EMF voltage needed for target RPM
    // This is the voltage the motor will "generate" when spinning at target speed
    float backEmfVoltage = (float)setpoint / motorKv;
    
    // Step 2: Calculate voltage "lost" due to motor resistance
    // When current flows through motor coils, some voltage is "used up"
    float resistanceVoltage = measuredCurrent * motorResistance;
    
    // Step 3: Total voltage needed from battery
    // We need enough voltage to overcome both Back-EMF and resistance
    float totalVoltageNeeded = backEmfVoltage + resistanceVoltage;
    
    // Step 4: Calculate what percentage of battery voltage we need
    // If battery = 12V and we need 3V, then we need 25% duty cycle
    float requiredDutyCycle = totalVoltageNeeded / measuredVoltage;
    
    // Step 5: Make sure duty cycle is valid (0% to 100%)
    if (requiredDutyCycle > 1.0f) {
        requiredDutyCycle = 1.0f;  // Maximum 100%
    } else if (requiredDutyCycle < 0.0f) {
        requiredDutyCycle = 0.0f;  // Minimum 0%
    }
    
    // Step 6: Convert percentage to PWM value (0 to 65535)
    float feedforward = requiredDutyCycle * (float)maxOutput;
    
    // Step 7: Add PI correction to feedforward
    output = feedforward + correction;
    
    // Final output limiting
    if (output > (float)maxOutput) {
        output = (float)maxOutput;
    } else if (output < (float)minOutput) {
        output = (float)minOutput;
    }
    
    return (uint32_t)output;
}
