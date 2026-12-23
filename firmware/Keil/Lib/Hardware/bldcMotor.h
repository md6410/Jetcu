#ifndef BLDC_MOTOR_H
#define BLDC_MOTOR_H

#include "main.h"


 
 
//void setStarterGateDriverStatus(bool status); 
//bool setStarterRpm(uint16_t rpm);
//int32_t getStarterRpm(void);

 
//int32_t getSeparatorRpm(void);
//void setSeparatorGateDriverStatus(bool status);

bool setFuelRpm(uint16_t rpm);
int32_t getFuelRpm(void);
void setFuelGateDriverStatus(bool status);
 

void bldcRoutin(void);
void printSepValues(void);
bool bldcMotorInit(void);
 

#endif




