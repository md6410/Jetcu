
#include "main.h"

 
 
#define CONVERT_TO_REGISTER_SUFFIX(dataLen, DataType, attribute,unit)  ((((dataLen - 1) & 0x3) |  ((DataType & 0x1F) << 2) | ((attribute & 0x3) << 7)) | ((unit & 0x7) << 9))
#define EXTRACT_NUMBER_OF_DATA(registerSuffix) (((registerSuffix) & 0x3) + 1)
#define EXTRACT_DATA_TYPE(registerSuffix)  (((registerSuffix) >> 2) & 0x1F)
#define EXTRACT_ATTRIBUTE(registerSuffix) (((registerSuffix) >> 7) & 0x3)
#define EXTRACT_UNIT(registerSuffix) (((registerSuffix) >> 9) & 0x7)

//**************************************************************************************
CanLinkDataTypeDef receivedData[MaxCanLinkTempData]={
	{false, },
	{false, },
	{false, },
	{false, },
	{false, },
};

static uint8_t messageCodeIndex=0;
const uint8_t RegisterDataTypeToByteNum[33]={
	  0,//NODATA = 0,      // No data type
    2,//EM_ERROR = 1,    // Emergency event data type
    2,//FLOAT = 2,       // Single precision floating-point value according to IEEE-754-1985
    4,//LONG = 3,        // 2's complement integer
    4,//ULONG = 4,       // Unsigned integer
    4,//BLONG = 5,       // Each bit defines a discrete state. 32 bits are coded into four CAN data bytes
    2,//SHORT = 6,       // 2's complement short integer
    2,//USHORT = 7,      // Unsigned short integer
    2,//BSHORT = 8,      // Each bit defines a discrete state. 16 bits are coded into two CAN data bytes
    1,//CHAR = 9,        // 2's complement char integer
    1,//UCHAR = 10,      // Unsigned char integer
    1,//BCHAR = 11,      // Each bit defines a discrete state. 8 bits are coded into a single CAN data byte
    4,//SHORT2 = 12,     // 2 x 2's complement short integer
    4,//USHORT2 = 13,    // 2 x unsigned short integer
    4,//BSHORT2 = 14,    // 2 x discrete short
    4,//CHAR4 = 15,      // 4 x 2's complement char integer
    4,//UCHAR4 = 16,     // 4 x unsigned char integer
    4,//BCHAR4 = 17,     // 4 x discrete char
    2,//CHAR2 = 18,      // 2 x 2's complement char integer
		2,//UCHAR2 = 19,     // 2 x unsigned char integer
    2,//BCHAR2 = 20,     // 2 x discrete char
    4,//MEMID = 21,      // Memory ID for upload/download
    4,//CHKSUM = 22,     // Checksum for upload/download
    1,//ACHAR = 23,      // ASCII character
    2,//ACHAR2 = 24,     // 2 x ASCII character
    4,//ACHAR4 = 25,     // 4 x ASCII character
    3,//CHAR3 = 26,      // 3 x 2's complement char integer
    3,//UCHAR3 = 27,     // 3 x unsigned char integer
    3,//BCHAR3 = 28,     // 3 x discrete char
    3,//ACHAR3 = 29,     // 4 x ASCII character
    4,//DOUBLEH = 30,    // Most significant 32 bits of double precision floating-point value according to IEEE-754-1985
    4,//DOUBLEL = 31,    // Least significant 32 bits of double precision floating-point value according to IEEE-754-1985
    4,//RESVD = 32,      // Reserved for future use (32-99)

	
	
};

uint8_t currentError[24][2] = {
	
    {0, SPI_INTERFACE_ERROR},
    {0, I2C_INTERFACE_ERROR},
    {0, INTERNAL_UART_INTERFACE_ERROR},
    {0, ERROR_WRITING_EEPROM},
    {0, SPI_MEASURING_PROCESSOR_ERROR},
    {0, RESET_COMMUNICATION_PROCESSOR_WATCHDOG},
    {0, RESET_MEASURING_PROCESSOR_WATCHDOG},
    {0, PRODUCTION_DATA_MISSING},
    {0, OVERSPEED_LIMIT_HW_ERROR},
    {0, OVERSPEED_LIMIT_SW_ERROR},
    {0, LIMIT_TEMPERATURE_ERROR},
    {0, OIL_SEPARATOR_ERROR},
    {0, FUEL_PUMP_ERROR},
    {0, STARTER_GENERATOR_ERROR},
    {0, MIN_SPEED_NOT_REACHED_IN_TIME_LIMIT},
    {0, UNDERSPEED_NOT_REACHED_IN_TIME_LIMIT},
    {0, OIL_PRESSURE_LOSS},
    {0, LOSS_OF_SPEED_SIGNAL_OR_SPEED_DECREASE},
    {0, OPERATING_ELEMENT_LIMIT_TEMPERATURE_ERROR},
    {0, BLOCKING_OF_PROTECTIONS_ACTIVATED},
    {0, BLOCKING_OF_PROTECTIONS_DEACTIVATED},
    {0, RESTART_OF_ENGINE_PERFORMED},
    {0, CAN_BUS_INFORMATION_NOT_AVAILABLE},
    {0, COMMAND_CANNOT_BE_EXECUTED}
		
};
ProductionData_TypeDef ProductionData={
	    .ModTyp='A',.ModSn=641013211,.UnitType='B',.UnitSn=2255441122,.RevHw=2513,.RevSw=5862
};
DateTime_TypeDef DateTime={
	   .Year=24, .Month=8, .Day=7, .Hour=10, .Min=39, .Sec=0,.TimeStamp=0
	
};
OperationParameters_TypeDef OperationParameters = {
    .TempIn = 0.0,
    .TempOut = 0,
    .TempInt = 0,
    .TempTr = 0,
    .UCtrl = 0.0,
    .USup = 0.0,
    .UGen = 0.0,
    .RpmGen = 0,
    .RpmfPump = 0,
    .RpmOsep = 0,
    .RpmMain = 0,
    .Yr = 0,
    .Sw = 0,
    .RpmMainPercent = 0.0
};

MonitoringRuntime_TypeDef RuntimeMonitoring = {
    .LogStartCnt = 0,
    .LogRuntimeTotal = 0,
    .LogRuntimeLast = 0,
    .LogServiceLife = 0
};

EngineControlCommands_TypeDef EngineControlCommands = {
    .CmdStart = 0,
    .CmdStop = 0,
    .CmdOilsep = 0,
    .CmdCool = 0,
    .CmdColdstart = 0
};

UnitErrors_TypeDef UnitErrors = {
    .ErrHw = 0,
    .ErrFc = 0,
    .ErrStop = 0
};

SpeedParameters_TypeDef SpeedParameters = {
    .NMain = 0.0
};

DiagnosticParameters_TypeDef DiagnosticParameters = {
    .TestDout = 0,
    .TestDin = 0
};

 
uint32_t registerValue[255][2] = {
    // Table 8: Production Data
    {(uint32_t)(&ProductionData.ModTyp), CONVERT_TO_REGISTER_SUFFIX(4, ACHAR4, READ_ONLY, NO_UNIT)},    // 0
    {(uint32_t)(&ProductionData.ModSn), CONVERT_TO_REGISTER_SUFFIX(4, LONG, READ_ONLY, NO_UNIT)},       // 1 
    {(uint32_t)(&ProductionData.UnitType), CONVERT_TO_REGISTER_SUFFIX(2, UCHAR2, READ_ONLY, NO_UNIT)},  // 2
    {(uint32_t)(&ProductionData.RevHw), CONVERT_TO_REGISTER_SUFFIX(2, UCHAR2, READ_ONLY, NO_UNIT)},     // 3
    {0, 0},                                                                                           	// 4
    {(uint32_t)(&ProductionData.RevSw), CONVERT_TO_REGISTER_SUFFIX(4, ACHAR4, READ_ONLY, NO_UNIT)},     // 5
    {(uint32_t)(&ProductionData.UnitSn), CONVERT_TO_REGISTER_SUFFIX(4, LONG, READ_ONLY, NO_UNIT)},      // 6

    // Table 9: Date and Time
    {0, 0},                                                                                           	// 7
    {0, 0},                                                                                            	// 8
    {0, 0},                                                                                            	// 9
    {(uint32_t)(&DateTime.Year), CONVERT_TO_REGISTER_SUFFIX(1, UCHAR, READ_WRITE, NO_UNIT)},            // 10
    {(uint32_t)(&DateTime.Month), CONVERT_TO_REGISTER_SUFFIX(1, UCHAR, READ_WRITE, NO_UNIT)},           // 11
    {(uint32_t)(&DateTime.Day), CONVERT_TO_REGISTER_SUFFIX(1, UCHAR, READ_WRITE, NO_UNIT)},             // 12
    {(uint32_t)(&DateTime.Hour), CONVERT_TO_REGISTER_SUFFIX(1, UCHAR, READ_WRITE, HOUR)},               // 13
    {(uint32_t)(&DateTime.Min), CONVERT_TO_REGISTER_SUFFIX(1, UCHAR, READ_WRITE, MINUTE)},              // 14
    {(uint32_t)(&DateTime.Sec), CONVERT_TO_REGISTER_SUFFIX(1, UCHAR, READ_WRITE, SECOND)},              // 15
    {(uint32_t)(&DateTime.TimeStamp), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, SECOND)},         // 16

    // Table 10: Information about Operation Parameters
    {0, 0},                                                                                           	 // 17
    {0, 0},                                                                                              // 18
    {0, 0},                                                                                            	 // 19
    {(uint32_t)(&OperationParameters.TempIn), CONVERT_TO_REGISTER_SUFFIX(4, FLOAT, READ_ONLY, DEGREE)},  // 20
    {(uint32_t)(&OperationParameters.TempOut), CONVERT_TO_REGISTER_SUFFIX(2, SHORT, READ_ONLY, DEGREE)}, // 21
    {(uint32_t)(&OperationParameters.TempInt), CONVERT_TO_REGISTER_SUFFIX(2, SHORT, READ_ONLY, DEGREE)}, // 22
    {(uint32_t)(&OperationParameters.TempTr), CONVERT_TO_REGISTER_SUFFIX(2, SHORT, READ_ONLY, DEGREE)},  // 23
    {0, 0},                                                                                           	 // 24
    {0, 0},                                                                                            	 // 25
    {0, 0},                                                                                            	 // 26
    {0, 0},                                                                                              // 27
    {0, 0},                                                                                              // 28
    {0, 0},                                                                                              // 29
    {(uint32_t)(&OperationParameters.UCtrl), CONVERT_TO_REGISTER_SUFFIX(4, FLOAT, READ_ONLY, VOLT)},     // 30
    {(uint32_t)(&OperationParameters.USup), CONVERT_TO_REGISTER_SUFFIX(4, FLOAT, READ_ONLY, VOLT)},      // 31
    {(uint32_t)(&OperationParameters.UGen), CONVERT_TO_REGISTER_SUFFIX(4, FLOAT, READ_ONLY, VOLT)},      // 32
    {0, 0},                                                                                              // 33
    {0, 0},                                                                                              // 34
    {0, 0},                                                                                              // 35
    {0, 0},                                                                                              // 36
    {0, 0},                                                                                              // 37
    {0, 0},                                                                                              // 38
    {0, 0},                                                                                              // 39
    {(uint32_t)(&OperationParameters.RpmGen), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, RPM)},     // 40
    {(uint32_t)(&OperationParameters.RpmfPump), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, RPM)},   // 41
    {(uint32_t)(&OperationParameters.RpmOsep), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, RPM)},    // 42
    {(uint32_t)(&OperationParameters.RpmMain), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, RPM)},    // 43
    {0, 0},                                                                                              // 44
    {(uint32_t)(&OperationParameters.Yr), CONVERT_TO_REGISTER_SUFFIX(2, USHORT, READ_ONLY, NO_UNIT)},    // 45
    {(uint32_t)(&OperationParameters.Sw), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, RPM)},         // 46
    {(uint32_t)(&OperationParameters.RpmMainPercent), CONVERT_TO_REGISTER_SUFFIX(4, FLOAT, READ_ONLY, PERCENTAGE)}, // 47

    // Table 11: Monitoring the Runtime and Number of Cycles
    {0, 0},                                                                                              // 48
    {0, 0},                                                                                              // 49
    {0, 0},                                                                                              // 50
    {0, 0},                                                                                              // 51
    {0, 0},                                                                                              // 52
    {(uint32_t)(&RuntimeMonitoring.LogStartCnt), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, NO_UNIT)}, 	 // 53
    {(uint32_t)(&RuntimeMonitoring.LogRuntimeTotal), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, SECOND)}, // 54
    {(uint32_t)(&RuntimeMonitoring.LogRuntimeLast), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, SECOND)},  // 55
    {(uint32_t)(&RuntimeMonitoring.LogServiceLife), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, SECOND)},  // 56

    // Table 12: Engine Control Commands
    {0, 0},                                                                                              					// 57
    {0, 0},                                                                                              					// 58
    {0, 0},                                                                                             				  // 59
    {(uint32_t)(&EngineControlCommands.CmdStart), CONVERT_TO_REGISTER_SUFFIX(1, BCHAR, WRITE_ONLY, NO_UNIT)},     // 60
    {(uint32_t)(&EngineControlCommands.CmdStop), CONVERT_TO_REGISTER_SUFFIX(1, BCHAR, WRITE_ONLY, NO_UNIT)},      // 61
    {(uint32_t)(&EngineControlCommands.CmdOilsep), CONVERT_TO_REGISTER_SUFFIX(1, BCHAR, WRITE_ONLY, NO_UNIT)},    // 62
    {(uint32_t)(&EngineControlCommands.CmdCool), CONVERT_TO_REGISTER_SUFFIX(1, BCHAR, WRITE_ONLY, NO_UNIT)},      // 63
    {(uint32_t)(&EngineControlCommands.CmdColdstart), CONVERT_TO_REGISTER_SUFFIX(1, BCHAR, WRITE_ONLY, NO_UNIT)}, // 64

    // Table 13: Information on Unit Errors
    {0, 0},                                                                                            // 65
    {0, 0},                                                                                            // 66
    {0, 0},                                                                                            // 67
    {0, 0},                                                                                            // 68
    {0, 0},                                                                                            // 69
    {(uint32_t)(&UnitErrors.ErrHw), CONVERT_TO_REGISTER_SUFFIX(2, BSHORT, READ_ONLY, NO_UNIT)},        // 70
    {(uint32_t)(&UnitErrors.ErrFc), CONVERT_TO_REGISTER_SUFFIX(2, BSHORT, READ_ONLY, NO_UNIT)},        // 71
    {0, 0},                                                                                            // 72
    {0, 0},                                                                                            // 73
    {0, 0},                                                                                            // 74
    {0, 0},                                                                                            // 75
    {(uint32_t)(&UnitErrors.ErrStop), CONVERT_TO_REGISTER_SUFFIX(1, UCHAR, READ_ONLY, NO_UNIT)},       // 76

    // Table 17: Speed Parameters
    {0, 0},                                                                                            // 77
    {0, 0},                                                                                            // 78
    {0, 0},                                                                                            // 79
    {0, 0},                                                                                            // 80
    {0, 0},                                                                                            // 81
    {0, 0},                                                                                            // 82
    {0, 0},                                                                                            // 83
    {0, 0},                                                                                            // 84
    {0, 0},                                                                                            // 85
    {0, 0},                                                                                            // 86
    {0, 0},                                                                                            // 87
    {0, 0},                                                                                            // 88
    {0, 0},                                                                                            // 89
    {0, 0},                                                                                            // 90
    {0, 0},                                                                                            // 91
    {0, 0},                                                                                            // 92
    {0, 0},                                                                                            // 93
    {0, 0},                                                                                            // 94
    {0, 0},                                                                                            // 95
    {0, 0},                                                                                            // 96
    {0, 0},                                                                                            // 97
    {0, 0},                                                                                            // 98
    {0, 0},                                                                                            // 99
    {(uint32_t)(&SpeedParameters.NMain), CONVERT_TO_REGISTER_SUFFIX(4, FLOAT, READ_WRITE, PERCENTAGE)},// 100

    // Table 18: Diagnostic Parameters
    {0, 0},                                                                                            // 101
    {0, 0},                                                                                            // 102
    {0, 0},                                                                                            // 103
    {0, 0},                                                                                            // 104
    {0, 0},                                                                                            // 105
    {0, 0},                                                                                            // 106
    {0, 0},                                                                                            // 107
    {0, 0},                                                                                            // 108
    {0, 0},                                                                                            // 109
    {0, 0},                                                                                            // 110
    {0, 0},                                                                                            // 111
    {0, 0},                                                                                            // 112
    {0, 0},                                                                                            // 113
    {0, 0},                                                                                            // 114
    {0, 0},                                                                                            // 115
    {0, 0},                                                                                            // 116
    {0, 0},                                                                                            // 117
    {0, 0},                                                                                            // 118
    {0, 0},                                                                                            // 119
    {0, 0},                                                                                            // 120
    {0, 0},                                                                                            // 121
    {0, 0},                                                                                            // 122
    {0, 0},                                                                                            // 123
    {0, 0},                                                                                            // 124
    {0, 0},                                                                                            // 125
    {0, 0},                                                                                            // 126
    {0, 0},                                                                                            // 127
    {0, 0},                                                                                            // 128
    {0, 0},                                                                                            // 129
    {0, 0},                                                                                            // 130
    {0, 0},                                                                                            // 131
    {0, 0},                                                                                            // 132
    {0, 0},                                                                                            // 133
    {0, 0},                                                                                            // 134
    {0, 0},                                                                                            // 135
    {0, 0},                                                                                            // 136
    {0, 0},                                                                                            // 137
    {0, 0},                                                                                            // 138
    {0, 0},                                                                                            // 139
    {0, 0},                                                                                            // 140
    {0, 0},                                                                                            // 141
    {0, 0},                                                                                            // 142
    {0, 0},                                                                                            // 143
    {0, 0},                                                                                            // 144
    {0, 0},                                                                                            // 145
    {0, 0},                                                                                            // 146
    {0, 0},                                                                                            // 147
    {0, 0},                                                                                            // 148
    {0, 0},                                                                                            // 149
    {0, 0},                                                                                            // 150
    {0, 0},                                                                                            // 151
    {0, 0},                                                                                            // 152
    {0, 0},                                                                                            // 153
    {0, 0},                                                                                            // 154
    {0, 0},                                                                                            // 155
    {0, 0},                                                                                            // 156
    {0, 0},                                                                                            // 157
    {0, 0},                                                                                            // 158
    {0, 0},                                                                                            // 159
    {0, 0},                                                                                            // 160
    {0, 0},                                                                                            // 161
    {0, 0},                                                                                            // 162
    {0, 0},                                                                                            // 163
    {0, 0},                                                                                            // 164
    {0, 0},                                                                                            // 165
    {0, 0},                                                                                            // 166
    {0, 0},                                                                                            // 167
    {0, 0},                                                                                            // 168
    {0, 0},                                                                                            // 169
    {0, 0},                                                                                            // 170
    {0, 0},                                                                                            // 171
    {0, 0},                                                                                            // 172
    {0, 0},                                                                                            // 173
    {0, 0},                                                                                            // 174
    {0, 0},                                                                                            // 175
    {0, 0},                                                                                            // 176
    {0, 0},                                                                                            // 177
    {0, 0},                                                                                            // 178
    {0, 0},                                                                                            // 179
    {0, 0},                                                                                            // 180
    {0, 0},                                                                                            // 181
    {0, 0},                                                                                            // 182
    {0, 0},                                                                                            // 183
    {0, 0},                                                                                            // 184
    {0, 0},                                                                                            // 185
    {0, 0},                                                                                            // 186
    {0, 0},                                                                                            // 187
    {0, 0},                                                                                            // 188
    {0, 0},                                                                                            // 189
    {0, 0},                                                                                            // 190
    {0, 0},                                                                                            // 191
    {0, 0},                                                                                            // 192
    {0, 0},                                                                                            // 193
    {0, 0},                                                                                            // 194
    {0, 0},                                                                                            // 195
    {0, 0},                                                                                            // 196
    {0, 0},                                                                                            // 197
    {0, 0},                                                                                            // 198
    {0, 0},                                                                                            // 199
    {0, 0},                                                                                            // 200
    {0, 0},                                                                                            // 201
    {0, 0},                                                                                            // 202
    {0, 0},                                                                                            // 203
    {0, 0},                                                                                            // 204
    {0, 0},                                                                                            // 205
    {0, 0},                                                                                            // 206
    {0, 0},                                                                                            // 207
    {0, 0},                                                                                            // 208
    {0, 0},                                                                                            // 209
    {0, 0},                                                                                            // 210
    {0, 0},                                                                                            // 211
    {0, 0},                                                                                            // 212
    {0, 0},                                                                                            // 213
    {0, 0},                                                                                            // 214
    {0, 0},                                                                                            // 215
    {0, 0},                                                                                            // 216
    {0, 0},                                                                                            // 217
    {0, 0},                                                                                            // 218
    {0, 0},                                                                                            // 219
    {0, 0},                                                                                            // 220
    {0, 0},                                                                                            // 221
    {0, 0},                                                                                            // 222
    {0, 0},                                                                                            // 223
    {0, 0},                                                                                            // 224
    {0, 0},                                                                                            // 225
    {0, 0},                                                                                            // 226
    {0, 0},                                                                                            // 227
    {0, 0},                                                                                            // 228
    {0, 0},                                                                                            // 229
    {0, 0},                                                                                            // 230
    {0, 0},                                                                                            // 231
    {0, 0},                                                                                            // 232
    {0, 0},                                                                                            // 233
    {0, 0},                                                                                            // 234
    {0, 0},                                                                                            // 235
    {0, 0},                                                                                            // 236
    {0, 0},                                                                                            // 237
    {0, 0},                                                                                            // 238
    {0, 0},                                                                                            // 239
    {0, 0},                                                                                            // 240
    {0, 0},                                                                                            // 241
    {0, 0},                                                                                            // 242
    {0, 0},                                                                                            // 243
    {0, 0},                                                                                            // 244
    {0, 0},                                                                                            // 245
    {0, 0},                                                                                            // 246
    {0, 0},                                                                                            // 247
    {0, 0},                                                                                            // 248
    {0, 0},                                                                                            // 249
    {0, 0},                                                                                            // 250
    {0, 0},                                                                                            // 251
    {0, 0},                                                                                            // 252
    {(uint32_t)(&DiagnosticParameters.TestDout), CONVERT_TO_REGISTER_SUFFIX(1, BCHAR, READ_ONLY, NO_UNIT)}, // 253
    {(uint32_t)(&DiagnosticParameters.TestDin), CONVERT_TO_REGISTER_SUFFIX(1, BCHAR, READ_ONLY, NO_UNIT)}, // 254
};

uint32_t udhMessage[17][2] = {
   
	{(uint32_t)(&OperationParameters.TempIn), CONVERT_TO_REGISTER_SUFFIX(2, FLOAT, READ_ONLY, DEGREE)},  		// 20	//float 2 byte
	{(uint32_t)(&OperationParameters.TempOut), CONVERT_TO_REGISTER_SUFFIX(2, SHORT, READ_ONLY, DEGREE)},		// 21
	{(uint32_t)(&OperationParameters.TempInt), CONVERT_TO_REGISTER_SUFFIX(2, SHORT, READ_ONLY, DEGREE)}, 		// 22
	{(uint32_t)(&OperationParameters.RpmMain), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, RPM)},    		// 43
	{(uint32_t)(&OperationParameters.RpmGen), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, RPM)},     		// 40	
	{(uint32_t)(&OperationParameters.RpmfPump), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, RPM)},   		// 41
	{(uint32_t)(&OperationParameters.RpmOsep), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, RPM)},   		// 42
	{(uint32_t)(&OperationParameters.UCtrl), CONVERT_TO_REGISTER_SUFFIX(2, FLOAT, READ_ONLY, VOLT)},    		// 30	//float 2 byte
	{(uint32_t)(&OperationParameters.USup), CONVERT_TO_REGISTER_SUFFIX(2, FLOAT, READ_ONLY, VOLT)},      		// 31	//float 2 byte
	{(uint32_t)(&DiagnosticParameters.TestDin), CONVERT_TO_REGISTER_SUFFIX(1, BCHAR, READ_ONLY, NO_UNIT)},	// 254	209
	{(uint32_t)(&DiagnosticParameters.TestDout), CONVERT_TO_REGISTER_SUFFIX(1, BCHAR, READ_ONLY, NO_UNIT)}, // 253
	{(uint32_t)(&UnitErrors.ErrFc), CONVERT_TO_REGISTER_SUFFIX(2, BSHORT, READ_ONLY, NO_UNIT)},       			// 71
	{(uint32_t)(&OperationParameters.TempTr), CONVERT_TO_REGISTER_SUFFIX(2, SHORT, READ_ONLY, DEGREE)},  		// 23
	{(uint32_t)(&OperationParameters.Yr), CONVERT_TO_REGISTER_SUFFIX(2, USHORT, READ_ONLY, NO_UNIT)},    		// 45
	{(uint32_t)(&OperationParameters.Sw), CONVERT_TO_REGISTER_SUFFIX(4, ULONG, READ_ONLY, RPM)},         		// 46
	{(uint32_t)(&OperationParameters.UGen), CONVERT_TO_REGISTER_SUFFIX(2, FLOAT, READ_ONLY, VOLT)},      		// 32	 //float 2 byte	
	{(uint32_t)(&OperationParameters.RpmMainPercent), CONVERT_TO_REGISTER_SUFFIX(2, FLOAT, READ_ONLY, PERCENTAGE)},// 47		//float 2 byte	
	
};

//**************************************************************************************


void setEngineError(ErrorMessageCodesEnum error){
	
	
}
void clearAllError(void){
	
}
void clearError(ErrorMessageCodesEnum error){
	
	
}
//**************************************************************************************


Register_Suffix_TypeDef parseRegisterSuffix(uint32_t registerSuffix) {
    Register_Suffix_TypeDef data;
    data.dataLen = ((registerSuffix & 0x3) + 1);
    data.DataType = ((registerSuffix >> 2) & 0x1F);
    data.attribute = ((registerSuffix >> 7) & 0x3);
		data.unit=((registerSuffix >> 9) & 0x7);
    return data;
}


uint32_t convertToRegisterSuffix(Register_Suffix_TypeDef data){
	uint32_t temp=((data.dataLen-1)&0x3)|((data.DataType&0x1f)<<2)|((data.attribute&0x3)<<7)|(data.unit&0x7)<<9;

	return temp;
}


CanAeroSpace_TypeDef parseCanAeroSpace(const uint8_t rawData[8], CanAeroSpace_TypeDef *canStruct) {

    canStruct->nodeId = rawData[0];
    canStruct->dataType = rawData[1];
    canStruct->serviceCode = rawData[2];
    canStruct->messageCode = rawData[3];
    for (int i = 0; i < 4; i++) {
        canStruct->messageData[i] = rawData[4 + i];
    }
		return *canStruct;
}

void CanAeroSpaceToRaw(const CanAeroSpace_TypeDef *canStruct, uint8_t rawData[8]) {
    rawData[0] = canStruct->nodeId;
    rawData[1] = canStruct->dataType;
    rawData[2] = canStruct->serviceCode;
    rawData[3] = canStruct->messageCode;
    for (int i = 0; i < 4; i++) {
        rawData[4 + i] = canStruct->messageData[i];
    }
}

//**************************************************************************************
CanAeroSpace_TypeDef analizeRequestData(CanAeroSpace_TypeDef *tempAero){
	
	tempAero->isDataValid=false;
	
	if(tempAero->nodeId!=DEVICE_NODE_ID){
		ddebug("\r\nNode Id Not Correct : 0X%x",tempAero->nodeId);
		return *tempAero;		
	}
	if(!((tempAero->CanID>=128)&&(tempAero->CanID<=198))&&!((tempAero->CanID>=2000)&&(tempAero->CanID<=2030))){ //High Priority DDS DUS RCRS SCRS  and Low Priority DDS DUS RCRS SCRS  accept only
		ddebug("\r\n Not Valid Can ID");
		return *tempAero;	
	}
		
	if((tempAero->messageCode>254)||(tempAero->messageCode<0)){
		ddebug("\r\nmessageCode Not Correct : %d",tempAero->messageCode);
		return *tempAero;		
	}
	Register_Suffix_TypeDef tempSuffixRegister=parseRegisterSuffix(registerValue[tempAero->messageCode][1]);
	if((tempAero->serviceCode==103)&&(tempAero->dataType!=tempSuffixRegister.DataType)){
		ddebug("\r\nDATA_TYPE Not Match : %d  must be %d",tempAero->dataType,tempSuffixRegister.DataType);
		return *tempAero;		
	}
	
	if((tempAero->serviceCode==103)&&(tempAero->dataLen!=tempSuffixRegister.dataLen)){
		ddebug("\r\nDATA Len Not Match : %d  must be %d",tempAero->dataLen,tempSuffixRegister.dataLen);
		return *tempAero;		
	}
	

	
	if((tempAero->serviceCode==103)&&((tempSuffixRegister.attribute==READ_WRITE)|(tempSuffixRegister.attribute==WRITE_ONLY))){//Write	
		//ddebug("\r\nWrite To Register :%d",tempAero->messageCode);
		uint8_t* ptr=(uint8_t*)registerValue[tempAero->messageCode][0];
		for(uint8_t i=0;i<tempSuffixRegister.dataLen;i++){
			ptr[(tempSuffixRegister.dataLen-1)-i]=tempAero->messageData[i]; 
		}
	
	}
	
	


	if(tempSuffixRegister.attribute!=NO_ACCESS){
		//ddebug("\r\nRead From Register :%d",tempAero->messageCode);
		//Send As Read Or Write Confirm
		if(tempAero->dataLen==0)tempAero->dataLen=tempSuffixRegister.dataLen;//To read len Check
		uint8_t* ptr=(uint8_t*)registerValue[tempAero->messageCode][0];
		tempAero->dataType=tempSuffixRegister.DataType;
		for(uint8_t i=0;i<4;i++)tempAero->messageData[i]=0;
		for(uint8_t i=0;i<tempSuffixRegister.dataLen;i++){
			tempAero->messageData[i]=ptr[(tempSuffixRegister.dataLen-1)-i]; 
		}
	}
	
	//	ddebug("\r\n nMainis : %f",SpeedParameters.NMain);
	//	ddebug("\r\n nModSn : %d",ProductionData.ModSn);
	
	tempAero->dataLen+=4;//4 byte for Aerospace header
	tempAero->CanID+=1;//Reply is Even+1
	tempAero->isDataValid=true;
 return *tempAero;
}

int8_t getAnyErrorOccure(void){
	
	for(uint8_t i=0;i<24;i++){
		
		if(currentError[i][0])return i;
	}
	
	return -1;
}
bool getEED_Message(CanAeroSpace_TypeDef *tempAero){
	
	int8_t tempErrorIndex=getAnyErrorOccure();
	if(tempErrorIndex<0)return false;//no Error
	
	ddebug("\r\n Error Detected");
	tempAero->CanID=1;
	tempAero->dataLen=4+2;
	tempAero->dataType=USHORT;
	tempAero->messageCode=messageCodeIndex++;
	tempAero->nodeId=DEVICE_NODE_ID;
	tempAero->serviceCode=0;

	tempAero->messageData[0]=0;
	tempAero->messageData[1]=0;//currentError[tempErrorIndex][1];
	tempAero->messageData[2]=0;
	tempAero->messageData[3]=0;
	
 
	
	tempAero->isDataValid=true;
 

	return true;
}


bool isAnyRequest(void){	
	for(int i=0;i<MaxCanLinkTempData;i++)if(receivedData[i].status)return true;
	return false;
}
CanAeroSpace_TypeDef getUDH_Message(CanAeroSpace_TypeDef *tempAero,uint8_t index){

	Register_Suffix_TypeDef tempSuffixRegister=parseRegisterSuffix(udhMessage[index][1]);
	
	tempAero->CanID=200+index;
	tempAero->dataLen=4+tempSuffixRegister.dataLen;// (suffix Len + len Message)
	tempAero->dataType=tempSuffixRegister.DataType;
	tempAero->messageCode=messageCodeIndex++;
	tempAero->nodeId=DEVICE_NODE_ID;
	tempAero->serviceCode=0;

 	uint8_t* ptr=(uint8_t*)udhMessage[index][0];
	for(uint8_t i=0;i<4;i++)tempAero->messageData[i]=0;
	if((tempSuffixRegister.DataType==FLOAT)&&(tempSuffixRegister.dataLen==2)){

   
		// Case 1: If the unit is VOLT, scale by 10 and convert to 16-bit
		if (tempSuffixRegister.unit == VOLT) {
			
			float* tempF = (float*)udhMessage[index][0];   // Get the float value from the array
			uint16_t temVal16 = (uint16_t)(*tempF * 10);   // Scale by 10 and convert to uint16_t
			tempAero->messageData[0] = (temVal16 >> 8) & 0xFF;  // MSB first
			tempAero->messageData[1] = temVal16 & 0xFF;         // LSB second
			
    // Case 2: If the unit is not VOLT, just convert the float to uint16_t			
		} else {
			
			float* tempF = (float*)udhMessage[index][0];   // Get the float value from the array
			uint16_t temVal16 = (uint16_t)(*tempF);        // Convert to uint16_t without scaling
			tempAero->messageData[0] = (temVal16 >> 8) & 0xFF;  // MSB first
			tempAero->messageData[1] = temVal16 & 0xFF;         // LSB second
		}
 //		ddebug("\r\nCan ID:%d data: %d  %d",tempAero->CanID,tempAero->messageData[0],tempAero->messageData[1]);
	}else{
		
		for(uint8_t i=0;i<tempSuffixRegister.dataLen;i++){
			tempAero->messageData[i]=ptr[(tempSuffixRegister.dataLen-1)-i]; 
		} 
		
	}

 
	tempAero->isDataValid=true;
	
	return *tempAero;
}

CanAeroSpace_TypeDef getNextUDH_Message(CanAeroSpace_TypeDef *tempAero){
	static uint8_t index=0;
	index++;
	index%=17;
	return getUDH_Message(tempAero,index);
}


//**************************************************************************************
void feedReceiveData(uint16_t canID,uint8_t dataLen,uint8_t* data){
	uint8_t i=0; 
//ddebug("\r\n Feed ");
	for(i=0;i<(MaxCanLinkTempData-1);i++){
		if(!receivedData[i].status){
			
			receivedData[i].data.CanID =canID;
			
			receivedData[i].data.nodeId=data[0];
			receivedData[i].data.dataType=data[1];
			receivedData[i].data.dataLen =dataLen-4;
			receivedData[i].data.serviceCode=data[2];
			receivedData[i].data.messageCode=data[3];
			receivedData[i].data.messageData[0]=data[4];
			receivedData[i].data.messageData[1]=data[5];
			receivedData[i].data.messageData[2]=data[6];
			receivedData[i].data.messageData[3]=data[7];
 
			
	/*	  	ddebug("\r\nGCS Req: Data Received: canID:%d dataLen:%d  nodeId:%d  dataType:%d  serviceCode:%d  messageCode:%d  Data:%d  %d  %d  %d  ",receivedData[i].data.CanID,receivedData[i].data.dataLen,
		receivedData[i].data.nodeId,
		receivedData[i].data.dataType,
		receivedData[i].data.serviceCode,
		receivedData[i].data.messageCode,
		receivedData[i].data.messageData[0],
		receivedData[i].data.messageData[1],
		receivedData[i].data.messageData[2],
		receivedData[i].data.messageData[3]
 
		);  
		*/
 	
			
			receivedData[i].status=true;
			break;
		}
	}

	if(i>=MaxCanLinkTempData){
		//Send Busy Status		
	 	ddebug("\r\n Feed received Busy");	
		//setHeaderStatus(data,LINK_BUSY);
		//feedRespond(data);	
	}
 
}
bool processNextRequest(CanAeroSpace_TypeDef* tempAero){
	uint8_t i=0;

	for(i=0;i<MaxCanLinkTempData;i++){
		
		if(receivedData[i].status){
 
		 // ddebug("\r\n Analize Data");
			*tempAero=analizeRequestData(&receivedData[i].data);
 
			/*
			
			 ddebug("\r\nJetcu Analize: canID:%d dataLen:%d  nodeId:%d  dataType:%d  serviceCode:%d  messageCode:%d  Data:%d  %d  %d  %d  ",
				tempAero->CanID,
				tempAero->dataLen,
				tempAero->nodeId,
				tempAero->dataType,
				tempAero->serviceCode,
				tempAero->messageCode,
				tempAero->messageData[0],
				tempAero->messageData[1],
				tempAero->messageData[2],
				tempAero->messageData[3]
		); */
			
			
			receivedData[i].status=false;
			return true;
		}
	}
 
return false;
}
void sendDataToCan(CanAeroSpace_TypeDef data){
 
	transmitCan(data.CanID,data.dataLen,data.rawData);
	
}
 
 void syncRoutin(void){
	static CanAeroSpace_TypeDef tempAero;
	
	if(getEED_Message(&tempAero)){
		sendDataToCan(tempAero);		
	}else if (processNextRequest(&tempAero)){
		sendDataToCan(tempAero);
	}else{		
		getNextUDH_Message(&tempAero);
		sendDataToCan(tempAero);
	}
	
	//getNextUDH_Message(&tempAero);
//	ddebug("\r\n H1");

	 
}


bool syncInit(void){
	
	ddebug("\r\n**EEprom Production Data :%d Size:%d",registerStruc((uint32_t)&ProductionData,sizeof(ProductionData),true,"PD"),sizeof(ProductionData));
	delay(50);

	ddebug("\r\n**EEprom Date Time :%d Size:%d",registerStruc((uint32_t)&DateTime,sizeof(DateTime),true,"DT"),sizeof(DateTime));
	delay(50);

	ddebug("\r\n**EEprom Operation Parameters :%d Size:%d",registerStruc((uint32_t)&OperationParameters,sizeof(OperationParameters),true,"OP"),sizeof(OperationParameters));
	delay(50);
	
	ddebug("\r\n**EEprom Runtime Monitoring :%d Size:%d",registerStruc((uint32_t)&RuntimeMonitoring,sizeof(RuntimeMonitoring),true,"RM"),sizeof(RuntimeMonitoring));
	delay(50);

	ddebug("\r\n**EEprom Unit Errors :%d Size:%d",registerStruc((uint32_t)&UnitErrors,sizeof(UnitErrors),true,"ER"),sizeof(UnitErrors));
	delay(50);

	ddebug("\r\n**EEprom Speed Parameters :%d Size:%d",registerStruc((uint32_t)&SpeedParameters,sizeof(SpeedParameters),true,"SP"),sizeof(SpeedParameters));
	delay(50);

	ddebug("\r\n**EEprom Engine Control Commands :%d Size:%d",registerStruc((uint32_t)&EngineControlCommands,sizeof(EngineControlCommands),true,"EC"),sizeof(EngineControlCommands));
	delay(50);
 
	ddebug("\r\n**EEprom Diagnostic Parameters :%d Size:%d",registerStruc((uint32_t)&DiagnosticParameters,sizeof(DiagnosticParameters),true,"DP"),sizeof(DiagnosticParameters));
	delay(50);
 
	return true;
}