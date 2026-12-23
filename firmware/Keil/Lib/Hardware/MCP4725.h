#ifndef MCP4725_H
#define MCP4725_H



bool MCP4725_SetValueFastMode(bool (*send2ByteI2cFunc)(uint8_t*),uint16_t value);
bool MCP4725_SetValueAndEEPROM(bool (*send3ByteI2cFunc)(uint8_t*),uint16_t value);
bool MCP4725_GetValue(bool (*readI2cFunc)(uint8_t*),uint16_t* value);

/*
#define getCurentTrim(x) MCP4725_GetValue(curTrimI2cRead,x)
#define setCurentTrimFast(x) MCP4725_SetValueFastMode(curTrimI2cWrite2Byte,x)
#define setCurentTrimEE(x) MCP4725_SetValueAndEEPROM(curTrimI2cWrite3Byte,x)
*/
 
#define getVoltageTrim(x) MCP4725_GetValue(voltTrimI2cRead,x)
#define setVoltageTrimFast(x) MCP4725_SetValueFastMode(voltTrimI2cWrite2Byte,x)
#define setVoltageTrimEE(x) MCP4725_SetValueAndEEPROM(voltTrimI2cWrite3Byte,x)


void createFullSine(void);

#endif

