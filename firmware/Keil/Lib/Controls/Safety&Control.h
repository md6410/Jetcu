#ifndef _SAFETY_AND_CONTROL_H
#define _SAFETY_AND_CONTROL_H

#include "main.h"
 
 
 
typedef struct{
		float outPutVolt,outPutVoltAdc,outPutVoltACS, outPutAmps ,outPutWatts;
		float generatorVoltage;
		float egtTempSensor,citTempSensor,intTempSensor;
}jetcu_sensor_type;
 
void updateOutputVoltage(void);
void updateInputVoltage(void);
uint32_t getValidEngineRpm(void);
jetcu_sensor_type* getJetcuSensor(void);
void safetyControlRoutin(void);

#endif




