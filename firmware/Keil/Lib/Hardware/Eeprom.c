#include "main.h"    

#define MAX_EE_STRUC_VAL 10


EEpromTypeDef strucVal[MAX_EE_STRUC_VAL]; 
uint8_t dataTemp[6000];
bool eepromSyncWithGCS=false; 
bool eSyncBusy=false,StartExport=false;
//static uint8_t eepI2cIndex;
#if EXTERNAL_EEPROM_EN


bool writeStructToEeprom(uint16_t regAdd, uint8_t *data, uint32_t size){
	uint32_t i=0;
	
	for(i=0;i<size;i++){
		write8bitEeprom(regAdd+i,data[i]);
	}
	return true;
}
bool readStructToEeprom(uint16_t regAdd, uint8_t *data, uint32_t size){
	uint32_t i=0;
	
	for(i=0;i<size;i++){
		 read8bitEeprom(regAdd+i,&data[i]);
		//ddebug("\r\n read: %d %d",i,data[i]);
	}
	return true;
}
Status checkHash(uint8_t strucNum){
	uint8_t* ptr=(uint8_t*)strucVal[strucNum].strucAddr;
//	ddebug("\r\nH %d",strucNum);
	if(!strucVal[strucNum].isRegistered){
		return NOTFOUND;
	}
	//ddebug("\r\n pre: %u cur: %u",strucVal[strucNum].preHash,crc32(ptr,strucVal[strucNum].size));
	return (bool)(strucVal[strucNum].preHash==crc32(ptr,strucVal[strucNum].size))?OK:NOTOK;
}
int8_t getStrucNum(uint32_t strucAddr){
	uint8_t i=0;
	for(i=0;i<MAX_EE_STRUC_VAL;i++){
		if(strucVal[i].strucAddr==strucAddr)return i;
	}
	return NOTFOUND;
}
int8_t getNextStrucNum(uint32_t strucAddr){
	uint8_t i=0;
	for(i=0;i<MAX_EE_STRUC_VAL;i++){
		if(!strucVal[i].isRegistered)return i;
	}
	return FULL;
}
uint32_t getNextFreeEEpromAddress(void){
	
	uint8_t i=0;
	uint32_t temp=0;
	for(i=0;i<MAX_EE_STRUC_VAL;i++){
		if(strucVal[i].isRegistered){
			temp+=strucVal[i].size;
			//ddebug("\r\n EE%d Size: %d",i,strucVal[i].size);
			//ddebug("\r\nTotal Size: %d",temp);
		}
	}
	return temp;
	
}
bool eReadStruc(uint16_t MemAddr,int strucAddr,uint32_t size){
	//int address must be volatile var

	 uint8_t* ptr=(uint8_t*)strucAddr;
	return readStructToEeprom(MemAddr,ptr,size);
 
}

#endif

void wipeEEprom(void){
	uint8_t buf;
	for(int i=0;i<EXTERNAL_EEPROM_CAPACITY;i++){
		if(write8bitEeprom(i,0)){
			delay(500);
			if(!read8bitEeprom(i,&buf)){
				ddebug("\r\n EEprom Wipe R Error");
			}else{
				ddebug("\r\n Wipe Ok @ addr: %d val: %d ",i,buf);
			}
		}else{
			ddebug("\r\n EEprom Wipe W Error");
		}
		
	buf=5;
	}
}
Status registerStruc(uint32_t strucAddr,uint32_t size,bool loadSavedData,char* Name){
	#if EXTERNAL_EEPROM_EN
	int8_t strucNum=0,i=0;
	uint32_t timerTimeOut=0;
	#define TIME_OUT_LOAD 50000
	
	if(getStrucNum(strucAddr)!=NOTFOUND)return DUPLICATE;//Value Alredy Registered
	strucNum=getNextStrucNum(strucAddr);
	if(strucNum==FULL)return FULL;//There is No More Room Available
		
	if(loadSavedData){	
		while(1){
			if(!eSyncBusy){
				if((getNextFreeEEpromAddress()+size)>EXTERNAL_EEPROM_CAPACITY){
					ddebug("\r\nEEPROM IS FULL");
					return FULL;
				}
				eReadStruc(getNextFreeEEpromAddress(),strucAddr,size);
				delay(20);
				break;
			}else if(timerTimeOut++>TIME_OUT_LOAD)return TIMEOUT;
		}
		strucVal[strucNum].preHash=crc32((uint8_t*)strucAddr,size);
	}
	strucVal[strucNum].isRegistered=true;
	strucVal[strucNum].eepromAddr=getNextFreeEEpromAddress();
	strucVal[strucNum].size=size;
	strucVal[strucNum].strucAddr=strucAddr; 
	strucVal[strucNum].Name[0]=Name[0];
	strucVal[strucNum].Name[1]=Name[1];
	strucVal[strucNum].Name[2]=Name[2];
	strucVal[strucNum].Name[3]=Name[3];
	strucVal[strucNum].Name[4]=Name[4];
	
	eSyncBusy=false;
	return  ((i<5)?SUCCESS:ERROR);
}
bool checkChangedByte(uint16_t eepromAdd,uint16_t size,uint32_t strucAddress){
	uint8_t temp=0;
	uint16_t i=0;
	uint8_t* ptr=(uint8_t*)strucAddress;
	for(i=0;i<size;i++){
		 read8bitEeprom(eepromAdd+i,&temp);
		if(ptr[i]!=temp){
		//	ddebug("\r\n mismach is in Byte Num: %d should be: %d is: %d",i,ptr[i],temp);
			return true;
		}
	}
		ddebug("\r\n mismach not Found!");
	#endif
return false;
}

void eSyncCheck(void){
	#if EXTERNAL_EEPROM_EN
	uint8_t i=0;
	uint8_t* ptr;
	if(eSyncBusy)return;
	
	for(i=0;i<MAX_EE_STRUC_VAL;i++){
		if(checkHash(i)==NOTOK)break;
	}
	if(i!=MAX_EE_STRUC_VAL){//There is Some MissMach go For Syncing
		eSyncBusy=true;
		ddebug("\r\nE Syncing: %d %s",i,strucVal[i].Name);	
		/*if(!checkChangedByte(strucVal[i].eepromAddr,strucVal[i].size,strucVal[i].strucAddr)){
			eSyncBusy=false;
			return;
		}*/
		checkChangedByte(strucVal[i].eepromAddr,strucVal[i].size,strucVal[i].strucAddr);
		ptr=(uint8_t*)strucVal[i].strucAddr;
		//ddebug("\r\nE Ptr: %d",ptr);	
		//ddebug("\r\n Check P:%X C:%X",strucVal[i].preHash,crc32(dataTemp,strucVal[i].size));

		writeStructToEeprom(strucVal[i].eepromAddr,ptr,strucVal[i].size); 
		strucVal[i].preHash=0;
		readStructToEeprom(strucVal[i].eepromAddr,dataTemp,strucVal[i].size); 		
		strucVal[i].preHash=crc32(dataTemp,strucVal[i].size);
		eSyncBusy=false;
		ddebug("\r\nEnd");	
	}
	#endif
}



