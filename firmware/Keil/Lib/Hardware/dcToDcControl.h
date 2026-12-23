#ifndef DC_TO_DC_CONTROL_H
#define DC_TO_DC_CONTROL_H

#include "main.h"

bool getDcDc28VEnStatus(void);
void setDcDc28VEnStatus(bool status);
void setDcToDcStatus(bool status);
void setDcDcVoltage(float Volt);
void printDcToDc(void);
void dcTodcRoutin(void);



#endif
