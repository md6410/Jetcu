#ifndef TYPE_DEFS
#define TYPE_DEFS

#include <stdbool.h>
#include <stdlib.h>
#include "rtx_os.h"
 




//******************************************************* 
//***********************AP OBJECT***********************
//*******************************************************

/***************OBJECTS ID*************/
typedef enum {
	RC_DATA_AP_OBJID=0,

} AP_ObjectId;
/************OBJECTS SID**************/

 
typedef enum {
	
	ENGINE_RPM_PID_OBJSID=0,
	ENGINE_START_RPM_PID_OBJSID,
	
	LAST_PID_AP_OBJSID,
} PID_AP_OSIDType;
 
 
 


//******************************************************** 
//**********************General***************************
//********************************************************


//*********************************Objects Header**********************************
 

 
//********************************* General ***************************************
 



//*********************************ENUM******************************************


#define _SBF(f,v) (v<<f)
#define _BIT(n)	(1<<n)

#define TFE     0x01
#define TNF     0x02
#define RNE     0x04
#define RFF     0x08
#define BSY     0x10


typedef enum {DISABLE = 0, ENABLE = !DISABLE} FunctionalState;
typedef enum {RESET = 0, SET = !RESET} FlagStatus, IntStatus, SetState;


 typedef enum {ERROR = 0, SUCCESS = 1,OK=1,DUPLICATE=-1,NOTOK=-2,FULL=-3,NOTFOUND=-4,INCORRECT_INPUT=-5,BUSY=-6,TIMEOUT=-7} Status;
typedef enum {
	MAIN_THREAD=0,ENGINE_PID_ROUTIN_THREAD=1,ENGINE_ROUTIN_THREAD=1,SYNC_THREAD=2,DATA_THREAD=3,BLDC_THREAD=4,DCDC_THREAD=5,

} rates;

typedef enum {
	BLDC_A=0,
	BLDC_B,
	BLDC_C,
} BldcPhaseEnum;
typedef enum {
	BLDC_CW=0,
	BLDC_CCW,
} BldcSpinDirEnum;

typedef enum {
	BLDC_SIGNAL_NEUTRAL=0,
	BLDC_SIGNAL_LOW,
	BLDC_SIGNAL_PWM,
} BldcPwmSignalTypeEnum;
typedef enum {
	STEP1=0,
	STEP2,
	STEP3,
	STEP4,
	STEP5,
	STEP6,
	
	COMMUTATE_STOP,
	COMMUTATE_BREAK,
	COMMUTATE_ALIGN,
	COMMUTATE_NOT_ALLOWED
 
} BldcCommutationStepEnum;


typedef enum {
	ALIGNMENT_MODE_BLDC=0,
	PRE_START_MODE_BLDC,
	START_MODE_BLDC,
	STOP_MODE_BLDC,
	STALL_MODE_BLDC,
	RUN_MODE_BLDC,
} BldcModelEnum;




typedef enum {
	
	ENGINE_START_STATUS_NOT_START=0,
	ENGINE_START_STATUS_WAIT_SEPARATOR_RPM,
	ENGINE_START_STATUS_CHECK_OIL_PRESSURE_SWITCH,
	ENGINE_START_STATUS_WAIT_STARTER_RPM,
	ENGINE_START_STATUS_IGNITION_FUEL_VALVE,
	ENGINE_START_STATUS_FUEL_PUMP,
	ENGINE_START_STATUS_MAX_STARTER_RPM,
	ENGINE_START_STATUS_STARTER_OFF_CHECK_ENGINE_RUNNING,
	ENGINE_START_STATUS_GO_IDLE_RPM,
	ENGINE_START_STATUS_DC_DC_ON,
	ENGINE_START_STATUS_IDLE
 
} EngineStartRoutinStatusEnum;
typedef enum {
	
	ENGINE_COOLING_STATUS_NOT_RUN=0,
	ENGINE_COOLING_STATUS_MAINTAINE_RPM_CHECK_TEMP,
 
} EngineCoolingRoutinStatusEnum;


typedef enum {
	
	ENGINE_COLD_CRANK_STATUS_NOT_RUN=0,
 ENGINE_COLD_CRANK_STATUS_ENGAGED
 
} EngineColdCrankRoutinStatusEnum;

 typedef enum {START_FAILED=-1,START_OK = 0, MOTOR_IS_RUNING = 1} bldcStatus;

	
//*********************************STRUCT****************************************
 typedef struct __attribute__((packed)){	
	uint16_t cycle;
	uint8_t useExValAsD,effectOfAll_P,effectOfAll_I,effectOfAll_D;
	float spdEffCoe_P,spdEffCoe_I,spdEffCoe_D,dlpfdCo_D;
	
}Pid_TypeDef;

typedef struct {		
	int8_t outTottal,P,I,D;
}PidOut_TypeDef;


typedef struct{
  int Year;
	uint8_t	Month,Day,Hour,Minute,Second,DayOfWeek;	
}date_Time_type;

typedef struct {
bool status;
uint8_t type;
uint32_t expectedRate,rates;
	
}RATE_TypeDef ;


typedef struct {	
	float	Ax,Ay,Az,Gx,Gy,Gz,Mx,My,Mz;
	float MpTemp;
//	Object3DPoTypeDef eularData;
}IMUSensorDataTypeDef;

//*****************************************************CAN ******************************************
typedef enum {
    SPI_INTERFACE_ERROR = 0,
    I2C_INTERFACE_ERROR = 1,
    INTERNAL_UART_INTERFACE_ERROR = 2,
    ERROR_WRITING_EEPROM = 3,
    SPI_MEASURING_PROCESSOR_ERROR = 4,
    RESET_COMMUNICATION_PROCESSOR_WATCHDOG = 5,
    RESET_MEASURING_PROCESSOR_WATCHDOG = 6,
    PRODUCTION_DATA_MISSING = 15,
    OVERSPEED_LIMIT_HW_ERROR = 20,
    OVERSPEED_LIMIT_SW_ERROR = 21,
    LIMIT_TEMPERATURE_ERROR = 22,
    OIL_SEPARATOR_ERROR = 23,
    FUEL_PUMP_ERROR = 24,
    STARTER_GENERATOR_ERROR = 25,
    MIN_SPEED_NOT_REACHED_IN_TIME_LIMIT = 26,
    UNDERSPEED_NOT_REACHED_IN_TIME_LIMIT = 27,
    OIL_PRESSURE_LOSS = 28,
    LOSS_OF_SPEED_SIGNAL_OR_SPEED_DECREASE = 29,
    OPERATING_ELEMENT_LIMIT_TEMPERATURE_ERROR = 30,
    BLOCKING_OF_PROTECTIONS_ACTIVATED = 40,
    BLOCKING_OF_PROTECTIONS_DEACTIVATED = 41,
    RESTART_OF_ENGINE_PERFORMED = 42,
    CAN_BUS_INFORMATION_NOT_AVAILABLE = 43,
    COMMAND_CANNOT_BE_EXECUTED = 44

}ErrorMessageCodesEnum;




typedef enum {
	READ_ONLY=0,
	WRITE_ONLY,
	READ_WRITE,
	NO_ACCESS,
 
} RegisterAttribute;
 
typedef enum {
	NO_UNIT=0,//--
	SECOND,//s
	MINUTE,//min
	HOUR,//h
	DEGREE,//C
	VOLT,//V
	RPM,//1/min
	PERCENTAGE,//%
 
} RegisterUnit;
typedef enum {
    NODATA = 0,      // No data type
    EM_ERROR = 1,    // Emergency event data type
    FLOAT = 2,       // Single precision floating-point value according to IEEE-754-1985
    LONG = 3,        // 2's complement integer
    ULONG = 4,       // Unsigned integer
    BLONG = 5,       // Each bit defines a discrete state. 32 bits are coded into four CAN data bytes
    SHORT = 6,       // 2's complement short integer
    USHORT = 7,      // Unsigned short integer
    BSHORT = 8,      // Each bit defines a discrete state. 16 bits are coded into two CAN data bytes
    CHAR = 9,        // 2's complement char integer
    UCHAR = 10,      // Unsigned char integer
    BCHAR = 11,      // Each bit defines a discrete state. 8 bits are coded into a single CAN data byte
    SHORT2 = 12,     // 2 x 2's complement short integer
    USHORT2 = 13,    // 2 x unsigned short integer
    BSHORT2 = 14,    // 2 x discrete short
    CHAR4 = 15,      // 4 x 2's complement char integer
    UCHAR4 = 16,     // 4 x unsigned char integer
    BCHAR4 = 17,     // 4 x discrete char
    CHAR2 = 18,      // 2 x 2's complement char integer
    UCHAR2 = 19,     // 2 x unsigned char integer
    BCHAR2 = 20,     // 2 x discrete char
    MEMID = 21,      // Memory ID for upload/download
    CHKSUM = 22,     // Checksum for upload/download
    ACHAR = 23,      // ASCII character
    ACHAR2 = 24,     // 2 x ASCII character
    ACHAR4 = 25,     // 4 x ASCII character
    CHAR3 = 26,      // 3 x 2's complement char integer
    UCHAR3 = 27,     // 3 x unsigned char integer
    BCHAR3 = 28,     // 3 x discrete char
    ACHAR3 = 29,     // 4 x ASCII character
    DOUBLEH = 30,    // Most significant 32 bits of double precision floating-point value according to IEEE-754-1985
    DOUBLEL = 31,    // Least significant 32 bits of double precision floating-point value according to IEEE-754-1985
    RESVD = 32,      // Reserved for future use (32-99)
    UDEF = 100       // User-defined data types (100-255)
} RegisterDataType;


typedef struct {	
	RegisterDataType DataType;
	RegisterAttribute attribute;
	RegisterUnit unit;	
	uint8_t dataLen;

}Register_Suffix_TypeDef;
 

typedef struct {
	uint32_t CanID;	
	union {
			struct {
					uint8_t nodeId;
					uint8_t dataType;
					uint8_t serviceCode;
					uint8_t messageCode;
					uint8_t messageData[4];
			};
			uint8_t rawData[8]; // This array shares memory with the struct above
	};

	uint8_t dataLen;
	bool isDataValid;	
}CanAeroSpace_TypeDef;

#define MaxCanLinkTempData   5 // Max data Temp for respond and request 
typedef struct {	
	CanAeroSpace_TypeDef data;
	bool status;


}CanLinkDataTypeDef;
//*****************************************************NONE VOLATILE MEMORY ******************************************
typedef struct {
	uint32_t ModTyp;        // 4 bytes
	uint32_t ModSn;         // 4 bytes
	uint32_t UnitType;      // 4 bytes
	uint32_t UnitSn;        // 4 bytes
	uint16_t RevHw;         // 2 bytes
	uint16_t RevSw;         // 2 bytes
} ProductionData_TypeDef;

typedef struct {
	uint64_t TimeStamp;     // 8 bytes
	uint8_t Year;           // 1 byte
	uint8_t Month;          // 1 byte
	uint8_t Day;            // 1 byte
	uint8_t Hour;           // 1 byte
	uint8_t Min;            // 1 byte
	uint8_t Sec;            // 1 byte
	uint8_t padding[2];     // Padding to align total size to 16 bytes
    
} DateTime_TypeDef;

typedef struct {
float TempIn;           // 4 bytes
	float UCtrl;            // 4 bytes
	float USup;             // 4 bytes
	float UGen;             // 4 bytes
	float RpmMainPercent;   // 4 bytes
	uint32_t RpmGen;        // 4 bytes
	uint32_t RpmfPump;      // 4 bytes
	uint32_t RpmOsep;       // 4 bytes
	uint32_t RpmMain;       // 4 bytes
	uint32_t Sw;            // 4 bytes
	uint16_t Yr;            // 2 bytes
	int16_t TempOut;        // 2 bytes
	int16_t TempInt;        // 2 bytes
	int16_t TempTr;         // 2 bytes
} OperationParameters_TypeDef;

typedef struct {
    uint32_t LogStartCnt;
    uint32_t LogRuntimeTotal;
    uint32_t LogRuntimeLast;
    uint32_t LogServiceLife;
} MonitoringRuntime_TypeDef;

typedef struct {
uint8_t CmdStart;       // 1 byte
	uint8_t CmdStop;        // 1 byte
	uint8_t CmdOilsep;      // 1 byte
	uint8_t CmdCool;        // 1 byte
	uint8_t CmdColdstart;   // 1 byte
	uint8_t padding[3];     // Padding to align total size to 8 bytes
} EngineControlCommands_TypeDef;


typedef struct  {
	int16_t ErrHw;          // 2 bytes
	int16_t ErrFc;          // 2 bytes
	uint8_t ErrStop;        // 1 byte
	uint8_t padding[1];     // Padding to align total size to 6 bytes
} UnitErrors_TypeDef;

typedef struct {
    float NMain;//float
} SpeedParameters_TypeDef;

 
typedef struct {
uint8_t TestDout;       // 1 byte
	uint8_t TestDin;        // 1 byte
	uint8_t padding[2];     // Padding to align total size to 4 bytes
} DiagnosticParameters_TypeDef;
//*****************************************************END OF NONE VOLATILE MEMORY ******************************************



#endif

