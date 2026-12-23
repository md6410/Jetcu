#ifndef SYNC_DATA_SETTINGS_H
#define SYNC_DATA_SETTINGS_H

#include "main.h"

 

void setEngineError(ErrorMessageCodesEnum error);
void clearAllError(void);
void clearError(ErrorMessageCodesEnum error);
extern const uint8_t RegisterDataTypeToByteNum[33];
void feedReceiveData(uint16_t canID,uint8_t dataLen,uint8_t* data);
void syncRoutin(void);
bool syncInit(void);


#endif




