#ifndef ENGINE_ROUTIN_H
#define ENGINE_ROUTIN_H


#include "main.h"
 
 
 
 
 typedef enum {

	STOP_ENGINE_MODE=0,
	START_ENGINE_MODE,
	FUNCTION_ENGINE_MODE,
	COLD_CRANKING_ENGINE_MODE,
	COOLING_ENGINE_MODE,
 
} EngineModeType;
 


 EngineModeType getEngineMode(void);
 void engineRoutin(void);
 
#endif




