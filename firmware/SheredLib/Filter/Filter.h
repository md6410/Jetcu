#ifndef FILTER_H
#define FILTER_H


#include "main.h"
 

int lowPassFilter(int Data,int *preData,float Coefficient );
//0<Alfa<1
float complementryFilterD(double* preData,double noisyValue,double driftAbleValueRate,double dT,float alfa);
double lowPassFilterD(double Data,double *preData,float Coefficient );

int8_t lowPass8Filter(int8_t Data,int8_t *preData,float Coefficient );
int16_t lowPass16Filter(int16_t Data,int16_t *preData,float Coefficient );
uint16_t lowPass16UFilter(uint16_t Data,uint16_t *preData,float Coefficient );
float lowPassFilterF(float Data,float *preData,float Coefficient );
float complementryFilter(float* preData,float noisyValue,float driftAbleValueRate,float dT,float alfa);
int32_t quickMedianFilter3(int32_t * v);
int16_t quickMedianFilter3Int16(int16_t * v);
bool medianFilterU(uint32_t* data,uint32_t* returnData,uint32_t len,int boundRange);
bool medianFilterR(int32_t* data,int32_t* returnData,uint32_t len,int boundRange);
int32_t medianFilter(int32_t* data,uint32_t len,int boundRange);
float quickMedianFilter3F(float * v);
#endif




