#ifndef DEBUGING_H 
#define DEBUGING_H

#include "TypeDefs.h"
bool debugInit(void);
void uartPutChar (char ch);
void ddebug (const  char *format, ...);
void eerror (const  char *format, ...);
void sendDataUartRaw(uint8_t data,uint8_t PORT_UA,uint8_t PIN_UA,uint32_t baudrate);
void ddebugRaw (uint8_t PORT_UA,uint8_t PIN_UA,uint32_t baudrate,const  char *format, ...);
#endif 




