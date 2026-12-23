#ifndef __PID_H 
#define __PID_H

#include "main.h"


float calculatePid(float measuredValue,float SetPoint,float *PreviousError,float *Integral,float *preDerivative,float MaxOut,float MinOut,Pid_TypeDef Rates,bool I_D_Status,PidOut_TypeDef *pidOut,bool gyroAsD_status,float gyro);
uint32_t calculatePiUint(uint32_t currentRpm, uint32_t setpointRpm, float *Integral, float Kp, float Ki, float dt, float maxIntegral,uint32_t maxOutput,uint32_t minOutput);
uint32_t calculatePiRpmBldc(uint32_t current, uint32_t setpoint, float *Integral, 
                                 float Kp, float Ki, float dt, float maxIntegral,
                                 uint32_t maxOutput, uint32_t minOutput,
                                 float measuredVoltage,    // Your actual battery voltage measurement
                                 float motorKv, 
                                 float motorResistance,
                                 float measuredCurrent);  // Your actual current measurement
void printPid(void);



#endif 


