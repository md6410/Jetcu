#ifndef MATH_TOOLS_H 
#define MATH_TOOLS_H

#include "main.h"

#define M_PI		3.1415926535897932384626433f

float applyDeadbandF(const float value, const float deadband);
int32_t applyDeadband(const int32_t value, const int32_t deadband);
int8_t deadBoundSet(int8_t val, int8_t deadBound);
float pushToNumber(float number,float aim,float step);


float degreesToRadiansD(float angleRadians);
float radiansToDegreesD(float angleRadians);
	
	float degreesToRadiansF(float angleRadians);
float radiansToDegreesF(float angleRadians);


float constrainF(float number,float max,float min);
uint32_t constrainU(uint32_t number,uint32_t max,uint32_t min);
int32_t constrain(int32_t number,int32_t max,int32_t min);


#endif 


