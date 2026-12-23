#ifndef PID_ROUTIN_H
#define PID_ROUTIN_H

#include "main.h"

void printPidOut(void);
PidOut_TypeDef getPidOut(int index);

void setEnginePID_RpmStatus(bool status);
void setEngineRpmSetpointRpm(uint32_t setPointRpm);
void setEngineRpmSetpointPrecentage(float setPointPrecenrage);
 

void enginePidRoutin(void);

#endif




