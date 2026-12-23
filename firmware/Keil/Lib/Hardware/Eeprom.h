 

#ifndef __EEPROM_H_
#define __EEPROM_H_

 
 
#include "main.h"
 

typedef struct {	 
bool isRegistered;
uint32_t strucAddr,eepromAddr,preHash,size;
char Name[5];
}EEpromTypeDef;

 


bool writeStructToEeprom(uint16_t regAdd, uint8_t *data, uint32_t size);
bool readStructToEeprom(uint16_t regAdd, uint8_t *data, uint32_t size);
void eSyncCheck(void);
void internalEepromInit(void);
void externalEepromInit(void);
Status registerStruc(uint32_t strucAddr,uint32_t size,bool loadSavedData,char* Name);
void wipeEEprom(void);
#endif 

 
 