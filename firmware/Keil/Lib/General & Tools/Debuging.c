#include "main.h"

#if   DEBUG_EN != 0
 

// uint8_t dataT[40];
 
void delayUa(uint32_t tick) {
volatile uint32_t i=0;
for(i=0;i<(tick*1);i++);
}
void sendDataUartRaw(uint8_t data,uint8_t PORT_UA,uint8_t PIN_UA,uint32_t baudrate){ 
 /*
	uint32_t DELAY_UA=1020.0f/(float)((float)baudrate/9600.0f);
 
//	PIN_Configure (PORT_UA,PIN_UA,0,PIN_PINMODE_PULLDOWN,PIN_PINMODE_NORMAL);
	GPIO_SetDir(PORT_UA,PIN_UA,1);


	GPIO_PinWrite(PORT_UA,PIN_UA,1);
	delayUa(DELAY_UA/2);
	GPIO_PinWrite(PORT_UA,PIN_UA,0);


	for(int i=0; i<8;i++){
	 
	delayUa(DELAY_UA);
	GPIO_PinWrite(PORT_UA,PIN_UA,((data&(1<<i))==(1<<i)));
		
	}

	delayUa(DELAY_UA);
	GPIO_PinWrite(PORT_UA,PIN_UA,1);
	delayUa(DELAY_UA);
	delayUa(DELAY_UA);*/
}




 

void  uartPutChar (char ch){
	
	
	// static ARM_DRIVER_USART * USARTdrv = &Driver_USART0;
	// USARTdrv->Send("\nPress Enter to receive a message", 34);
 
}


void  uartPutString (const char * str){

    while ((*str) != 0) 
    {
        if (*str == '\n') {
            uartPutChar(*str++);
            uartPutChar('\r');
        } else {
            uartPutChar(*str++);
        }    
    }

}
void  uartPutStringRaw (const char * str,uint8_t PORT_UA,uint8_t PIN_UA,uint32_t baudrate){

    while ((*str) != 0) 
    {
        if (*str == '\n') {
            sendDataUartRaw(*str++,PORT_UA,PIN_UA,baudrate);
            sendDataUartRaw('\r',PORT_UA,PIN_UA,baudrate);
        } else {
            sendDataUartRaw(*str++,PORT_UA,PIN_UA,baudrate);
        }    
    }

}

void  ddebugRaw (uint8_t PORT_UA,uint8_t PIN_UA,uint32_t baudrate,const  char *format, ...){
 static  char  buffer[400 + 1];            

	va_list     vArgs;
#if (DEBUG_EN==1)
    va_start(vArgs, format);
    vsprintf((char *)buffer, (char const *)format, vArgs);
    va_end(vArgs);
    uartPutStringRaw( buffer,PORT_UA,PIN_UA,baudrate);
	//while(ARM_DRIVER_ERROR_BUSY==debugUartdrv->Send(buffer, strlen(buffer)));
	
#endif
}
void  ddebug (const  char *format, ...){
	static  char  buffer[200 + 1];            
 
	va_list     vArgs;
	#if (DEBUG_EN==1)
		va_start(vArgs, format);
		vsprintf((char *)buffer, (char const *)format, vArgs);
		va_end(vArgs);
	 debugUartWrite((uint8_t*)buffer, strlen(buffer));  
	
	#endif
}

void  eerror (const  char *format, ...){
 /*static  char  buffer[400 + 1];            

	va_list     vArgs;
//Error	ddebug("\r\nError:");
    va_start(vArgs, format);
    vsprintf((char *)buffer, (char const *)format, vArgs);
    va_end(vArgs);
    uartPutString( buffer);
	//while(ARM_DRIVER_ERROR_BUSY==debugUartdrv->Send(buffer, strlen(buffer)));
	
 */
}


#else
void  ddebug (const  char *format, ...){
	
}
void  eerror (const  char *format, ...){
	
}
void  ddebugRaw (uint8_t PORT_UA,uint8_t PIN_UA,uint32_t baudrate,const  char *format, ...){
	
}
#endif


