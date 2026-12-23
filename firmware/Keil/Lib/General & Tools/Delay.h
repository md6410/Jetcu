#ifndef DELAY
#define DELAY

#include "main.h"

//#define MaxGlobalTime 1094967295
#define START_NOW 1
#define CHECK_IT 2
  
	
	
typedef struct {	
	bool isRegistered;
	void (*func)(void);

}DelayFunc;


// Functions to get the current time
uint32_t getMicros(void);  // Get current time in microseconds
void getMs(uint32_t *timestamp);  // Get current time in milliseconds
void getUs(uint32_t *timestamp);  // Get current time in microseconds

// Differential time functions
float getDifferentialTimeMs(uint32_t preTime);  // Get differential time in milliseconds
float getDifferentialTimeUs(uint32_t preTime);  // Get differential time in microseconds
float getDifferentialTimeSec(uint32_t preTime);  // Get differential time in seconds

// Timing check functions
bool isTimeReachSec(uint16_t Time, uint8_t Mode, uint8_t Num);  // Check if specified seconds have passed
bool isTimeReachMs(uint16_t Time, uint8_t Mode);  // Check if specified milliseconds have passed
bool isTimeReachUs(uint32_t Time, uint8_t Mode);  // Check if specified microseconds have passed

// Wait functions
void waitSec(uint16_t Time);  // Wait for specified seconds
void waitSecUntil(uint16_t Time, int8_t *var, int8_t eq);  // Wait until specified seconds have passed or a condition is met
void waitMs(uint16_t Time);  // Wait for specified milliseconds
void waitMsUntil(uint16_t Time, int8_t *var, int8_t eq);  // Wait until specified milliseconds have passed or a condition is met
void waitUs(uint32_t Time);  // Wait for specified microseconds
void waitUsUntil(uint32_t Time, int8_t *var, int8_t eq);  // Wait until specified microseconds have passed or a condition is met


int8_t registerCheckFunction(void (*func)(void));
void delayInit(void);

void delay(uint32_t tick);


//void sysTickInit(uint32_t ticks);
#endif




