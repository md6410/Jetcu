#ifndef RATE_CALC_h
#define RATE_CALC_h

#include "main.h"
 
  
RATE_TypeDef getNextErrorRate(uint8_t index);
RATE_TypeDef *getErrorRate(uint8_t index);
void updateRate(rates RateNum);
void calculateRates(void);
float getRate(rates RateNum);
void printAllRate(void);
void printRate(rates RateNum);
void printCpuRamUsage(void);

#endif



