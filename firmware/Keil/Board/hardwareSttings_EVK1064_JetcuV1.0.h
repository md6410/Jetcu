#ifndef BOARD_H
#define BOARD_H
//-------- <<< Use Configuration Wizard in Context Menu >>> --------------------

#include "TypeDefs.h"
 #include "lowLevelHardwareConfigsRT1064DVL6A.h"
 
void initializeHardware(void);

bool debugUartWrite(uint8_t* buffer,uint16_t len );
void debugUartCallback(uint32_t event);


bool write8bitEeprom (uint16_t addr, uint8_t data);
bool read8bitEeprom (uint16_t addr,uint8_t* buf);

bool writeImu(uint8_t* buffer,uint16_t len,uint8_t imuIndex );
bool readImu(uint8_t* buffer,uint16_t len,uint8_t imuIndex );
bool transferImu(uint8_t* bufferWrite,uint8_t* bufferRead,uint16_t len,uint8_t imuIndex );
bool transfer8bitImu(uint8_t dataWrite,uint8_t *bufferRead,uint8_t imuIndex);


void setStatusLed(bool Statue);
void revStatusLed(void);

bool adcInitHardware(uint8_t adcIndex,uint8_t channelIndex);
uint16_t adcGetValue(uint8_t adcIndex,uint8_t channelIndex);
bool adcInitHardwareByChannelIndex(uint8_t channelIndex);
uint16_t adcGetValueByChannelIndex(uint8_t channelIndex);

void LPUART1_InitPins(void);
void LPUART1_DeinitPins(void);
uint32_t LPUART1_GetFreq(void);


void LPI2C1_InitPins(void); 
void LPI2C1_DeinitPins(void);
uint32_t LPI2C1_GetFreq(void);

void LPI2C2_InitPins(void); 
void LPI2C2_DeinitPins(void);
uint32_t LPI2C2_GetFreq(void);

void LPI2C3_InitPins(void); 
void LPI2C3_DeinitPins(void);
uint32_t LPI2C3_GetFreq(void);

void LPI2C4_InitPins(void); 
void LPI2C4_DeinitPins(void);
uint32_t LPI2C4_GetFreq(void);


void SPI1_InitPins(void);
void SPI1_DeinitPins(void);
uint32_t LPSPI1_GetFreq(void);

void CAN1_InitPins(void);
void CAN1_DeinitPins(void);
uint32_t CAN1_GetFreq(void);



void setIgnitionSw(bool status);
void setFuelValve(bool status);
void setDcDc10VEnStatus(bool status);
bool getDcDc10VEnStatus(void);


bool getDcDc28vPG(void);
bool getDcDc5vPG(void);
bool getDcDc10vPG(void);
bool getPressSw(void);

void setBuckPwmFreq(uint32_t frequency);
void setRpmOutPwmFreq(uint32_t frequency);

 

bool curSensI2cRead4Byte(uint8_t addr,uint8_t* buf);
bool curSensI2cWrite4Byte(uint8_t addr, uint8_t* data) ;
 

bool transmitCan(uint16_t canID,uint8_t dataLen,uint8_t* data);


uint16_t getOutputVoltageRaw(void);
float getOutputVoltageWithInput(uint16_t rawValue);
float getOutputVoltage(void);
	
float getInputVoltage(void);

float getETG_Sensor(void);
float getCIT_Sensor(void);
float getINT_Sensor(void);


uint32_t getEngineRpmBemf(void);

void setDcToDcFreqDuty(uint32_t frequency, uint16_t duty,bool reset);




uint32_t getEngineRpmBemf(void);

 
//**********************************BLDC FUNCTIONS**********************************

//void pwmBldcInit(Bldc_TypeDef bldcBase);
//void acmpBldcInit(Bldc_TypeDef bldcBase);
//void setBldcDutyCycle(PWM_Type* pwmBaseAddress,uint16_t dutyCycle);
//void setBldcSignal(PWM_Type* pwmBaseAddress,BldcPwmSignalTypeEnum PhaseA,BldcPwmSignalTypeEnum PhaseB,BldcPwmSignalTypeEnum PhaseC);
//void setBldcCommutatorCW(PWM_Type* pwmBaseAddress,CMP_Type* acmpBase,uint8_t acmp_A_Channel,uint8_t acmp_B_Channel,uint8_t acmp_C_Channel,uint8_t acmp_N_Channel,uint8_t stepIndex);
 
//*****************************SEPERATOR BLDC FUNCTIONS*****************************
bool requestSeparatorRpm(uint16_t rpm);
uint32_t getSeparatorRpm(void);
void setSeparatorGateDriverStatus(bool status);
void alertSepBldc(void);
void sepSpeedControlLoop(void);
//*****************************FOP BLDC FUNCTIONS*****************************
bool requestFopRpm(uint16_t rpm);
uint32_t getFopRpm(void);
void setFopGateDriverStatus(bool status);
void alertFopBldc(void);
void fopSpeedControlLoop(void);
//*****************************STARTER BLDC FUNCTIONS*****************************
bool requestStarterRpm(uint16_t rpm);
uint32_t getStarterRpm(void);
void setStarterGateDriverStatus(bool status);
void alertStarterBldc(void);
void starterSpeedControlLoop(void);

void printBldcValues(void);
 //**********************************ADC FUNCTIONS**********************************

 float getSepCurrentShunt_Sensor(void);
	 
 
 void CAN_DebugCurrentState(void);
 void CAN_PollingTest(void) ;
// <h>Hardware Settings

//<e> CanLink
//<o1> CAN LINK NODE ID <100-1000:1>

//</e>
#define CAN_LINK_EN 1
#define DEVICE_NODE_ID 0x10

	
//<q> Status Led
#define STATUS_LED_EN 1
//<q>Ignition Swith
#define IGNITION_SW_EN 1
//<q>Fuel Valve
#define FUEL_VALVE_EN 1
 

//<e>Dc Dc Enable 28V 
//<o1>Dc Dc PWM FREQUENCY<10UL-192000UL:1>
//<o2>Dc Dc PWM DEAD TIME <10UL-2000UL:1>
//</e>
#define DC_DC_28_EN 1
#define DC_DC_28_PWM_FREQUENCE 60000
#define DC_DC_28_PWM_DEAD_TIME 1
#define DC_DC_28_PWM_SRC_CLK_FREQ CLOCK_GetFreq(kCLOCK_IpgClk)


//<q>Dc Dc Enable 10V 
#define DC_DC_EN_10V_EN 1

//<q>Oil Pressure Switch Input
#define OIL_PRESS_SW_EN 1

//<q>Power Good Dc_Dc  10V 
#define DC_DC_PG_10V_EN 1
//<q>Power Good Dc_Dc  5V 
#define DC_DC_PG_5V_EN 1
//<q>Power Good Dc_Dc 3.3V 
#define DC_DC_PG_3_3V_EN 1


//<q>Fuse Check FOP
#define FUSE_CHECK_FOP_EN 1
//<q>Fuse Check SEP
#define FUSE_CHECK_SEP_EN 1
//<q>Fuse Check Ignition
#define FUSE_CHECK_IGNITION_EN 1
//<q>Fuse Check Fuel Valve
#define FUSE_CHECK_FUEL_VALVE_EN 1

 
//<q>RPM Out
#define RPM_OUT_EN 0
 
//<e> Sep Bldc 
//<o1>BLDC START PWM FREQUENCY<10UL-192000UL:1>
//<o2>BLDC HIGH PWM FREQUENCY<10UL-192000UL:1>
//<o3>BLDC SWITCH RPM PWM FREQUENCY<10UL-20000UL:1>
//<o4>BLDC PWM DEAD TIME <10UL-2000UL:1>
//<o5>BLDC STEP PER CYCLE <10UL-100UL:1>
//<o6>CALCULATE RPM EVEY X CYCLE <10UL-200UL:1>
//<o7>BLDC Spin Dir  <0=>CW <1=>CCW

//</e>
#define SEP_BLDC_EN 0
#define SEPERATOR_BLDC_START_PWM_FREQUENCE 96000
#define SEPERATOR_BLDC_HIGH_PWM_FREQUENCE 96000
#define SEPERATOR_BLDC_SWITCH_PWM_FREQUENCE_RPM 6000
#define SEPERATOR_BLDC_PWM_DEAD_TIME 20
#define SEPERATOR_STEP_PER_CYCLE 42.0f
#define SEPERATOR_BLDC_CALC_RPM_EVEY_CYCLE 10
#define SEPERATOR_BLDC_PWM_SRC_CLK_FREQ 132000000U ///CLOCK_GetFreq(kCLOCK_IpgClk)
#define SEPERATOR_BLDC_SPIN_DIRECTION 0 // 0 = CW   1 = CCW


#define SEPERATOR_BLDC_PID_KP 1.0f
#define SEPERATOR_BLDC_PID_KI 1.0f
#define SEPERATOR_BLDC_PID_DT 1.0f/200.0f
#define SEPERATOR_BLDC_MEASURED_VOLTAGE getOutputVoltage
#define SEPERATOR_BLDC_MEASURED_CURRENT getSepCurrentShunt_Sensor
#define SEPERATOR_BLDC_MOTOR_KV 2650.0f
#define SEPERATOR_BLDC_MOTOR_RESISTANCE 0.12f //ohm

#define SEPERATOR_BLDC_OPEN_LOOP_DUTYCYCLE (65535.0f/100.0f)*25
#define SEPERATOR_BLDC_OPEN_LOOP_SPEED_STEP 50
#define SEPERATOR_BLDC_OPEN_LOOP_INITIAL_DELAY 30000
#define SEPERATOR_BLDC_OPEN_LOOP_ALIGN_TIME 8000





//<e> FOP Bldc 
//<o1>BLDC START PWM FREQUENCY<10UL-192000UL:1>
//<o2>BLDC HIGH PWM FREQUENCY<10UL-192000UL:1>
//<o3>BLDC SWITCH RPM PWM FREQUENCY<10UL-20000UL:1>
//<o4>BLDC PWM DEAD TIME <10UL-2000UL:1>
//<o5>BLDC STEP PER CYCLE <10UL-100UL:1>
//<o6>CALCULATE RPM EVEY X CYCLE <10UL-200UL:1>
//<o7>BLDC Spin Dir  <0=>CW <1=>CCW

//</e>
#define FOP_BLDC_EN 0
#define FOP_BLDC_START_PWM_FREQUENCE 96000
#define FOP_BLDC_HIGH_PWM_FREQUENCE 96000
#define FOP_BLDC_SWITCH_PWM_FREQUENCE_RPM 6000
#define FOP_BLDC_PWM_DEAD_TIME 20
#define FOP_STEP_PER_CYCLE 42.0f
#define FOP_BLDC_CALC_RPM_EVEY_CYCLE 10
#define FOP_BLDC_PWM_SRC_CLK_FREQ 132000000U ///CLOCK_GetFreq(kCLOCK_IpgClk)
#define FOP_BLDC_SPIN_DIRECTION 0 // 0 = CW   1 = CCW


#define FOP_BLDC_PID_KP 1.0f
#define FOP_BLDC_PID_KI 1.0f
#define FOP_BLDC_PID_DT 1.0f/200.0f
#define FOP_BLDC_MEASURED_VOLTAGE getOutputVoltage
#define FOP_BLDC_MEASURED_CURRENT getSepCurrentShunt_Sensor
#define FOP_BLDC_MOTOR_KV 2650.0f
#define FOP_BLDC_MOTOR_RESISTANCE 0.12f //ohm

#define FOP_BLDC_OPEN_LOOP_DUTYCYCLE (65535.0f/100.0f)*25
#define FOP_BLDC_OPEN_LOOP_SPEED_STEP 50
#define FOP_BLDC_OPEN_LOOP_INITIAL_DELAY 30000
#define FOP_BLDC_OPEN_LOOP_ALIGN_TIME 8000



//<e> Starter Bldc 
//<o1>BLDC START PWM FREQUENCY<10UL-192000UL:1>
//<o2>BLDC HIGH PWM FREQUENCY<10UL-192000UL:1>
//<o3>BLDC SWITCH RPM PWM FREQUENCY<10UL-20000UL:1>
//<o4>BLDC PWM DEAD TIME <10UL-2000UL:1>
//<o5>BLDC STEP PER CYCLE <10UL-100UL:1>
//<o6>CALCULATE RPM EVEY X CYCLE <10UL-200UL:1>
//<o7>BLDC Spin Dir  <0=>CW <1=>CCW

//</e>
#define STARTER_BLDC_EN 0
#define STARTER_BLDC_START_PWM_FREQUENCE 96000
#define STARTER_BLDC_HIGH_PWM_FREQUENCE 96000
#define STARTER_BLDC_SWITCH_PWM_FREQUENCE_RPM 6000
#define STARTER_BLDC_PWM_DEAD_TIME 20
#define STARTER_STEP_PER_CYCLE 42.0f
#define STARTER_BLDC_CALC_RPM_EVEY_CYCLE 10
#define STARTER_BLDC_PWM_SRC_CLK_FREQ 132000000U ///CLOCK_GetFreq(kCLOCK_IpgClk)
#define STARTER_BLDC_SPIN_DIRECTION 0 // 0 = CW   1 = CCW


#define STARTER_BLDC_PID_KP 1.0f
#define STARTER_BLDC_PID_KI 1.0f
#define STARTER_BLDC_PID_DT 1.0f/200.0f
#define STARTER_BLDC_MEASURED_VOLTAGE getOutputVoltage
#define STARTER_BLDC_MEASURED_CURRENT getSepCurrentShunt_Sensor
#define STARTER_BLDC_MOTOR_KV 2650.0f
#define STARTER_BLDC_MOTOR_RESISTANCE 0.12f //ohm

#define STARTER_BLDC_OPEN_LOOP_DUTYCYCLE (65535.0f/100.0f)*25
#define STARTER_BLDC_OPEN_LOOP_SPEED_STEP 50
#define STARTER_BLDC_OPEN_LOOP_INITIAL_DELAY 30000
#define STARTER_BLDC_OPEN_LOOP_ALIGN_TIME 8000








//<q> Current Sens
#define CURRENT_SENSOR_ACS_EN 1
//<q> CIT Temp
#define CIT_TEMP_EN 1
//<q> Egt Sensor
#define EGT_TEMP_EN 1

//<q> Cntrol Voltage
#define CONTROL_BY_VOLTAGE_EN 1
//<q> Dc To Dc Voltage In
#define DC_TO_DC_VOLTAGE_IN_EN 1

//<q> Dc To Dc Voltage Out
#define DC_TO_DC_VOLTAGE_OUT_EN 1

//<q> Current Shunt FOP 
#define CURRENT_SHUNT_FOP_SENSOR_EN 1

//<q> Current Shunt SEP
#define CURRENT_SHUNT_SEP_SENSOR_EN 1


//<o> Sync Data&Settings Rate <1-1000:1>
#define SYNC_RATE 1

//<o> Data Rate <100-1000:200>
#define DATA_RATE 200


//<o> IMU Sensor En
#define IMU_SENSOR_EN 1

//<o> IMU Sensor Rate <100-1000:200>
#define IMU_SENSOR_RATE 200
 
//<e> Device Time Lock
//<o1> Year <2023-2050:2023>
//<o2> Mounth <1-12:1>
//<o3> Day <1-30:1>
#define AP_TIME_LOCK_EN 0
#define EXPIRE_AP_DATE_YEAR 2023
#define EXPIRE_AP_DATE_MOUNTH 5
#define EXPIRE_AP_DATE_DAY 1
//</e>
 


//<h> ADC
//<q>CIT Temp Sensor
#define CIT_TEMP_EN 1


//<q>EGT Sensor Temp
#define EGT_TEMP_EN 1

//<q>Control By VOltage
#define CONTROL_BY_VOLTAGE_EN 1

//<q>Dc To Dc Voltage Out
#define DC_TO_DC_VOLTAGE_OUT_EN 1

//<q>Dc To Dc Voltage Out
#define DC_TO_DC_VOLTAGE_IN_EN 1

//</h>



// <h> EEprom 
	//<q> Internal
//</h>

#define EXTERNAL_EEPROM_EN 1

 
//<e> Debuging 

//</e>
#define DEBUG_EN  1

 
 

//</h>Hardware Settings



//<h>PID Parameters

 
//<h>Dc To Dc Output Voltage


#define DC_DC_OUTPUT_VOLTAGE_FREQUENCY 120000
//<o> Loop Rate <0-1000:1>
#define DC_DC_OUTPUT_VOLTAGE_LOOP_RATE 500

//<o> P Rate *10 <0-200:1>
#define DC_DC_OUTPUT_VOLTAGE_PID_P_RATE 0
//<o> P Effect <0-100:1>
#define DC_DC_OUTPUT_VOLTAGE_PID_P_EFFECT 100

//<o> I Rate *10 <0-200:1>
#define DC_DC_OUTPUT_VOLTAGE_PID_I_RATE 5
//<o> I Effect <0-100:1>
#define DC_DC_OUTPUT_VOLTAGE_PID_I_EFFECT 100

//<o> D Rate *10 <0-200:1>
#define DC_DC_OUTPUT_VOLTAGE_PID_D_RATE 0
//<o> D Effect <0-100:1>
#define DC_DC_OUTPUT_VOLTAGE_PID_D_EFFECT 0
 
//</h>OutPutVoltage


//<h>Output Current

//<o> Loop Rate <0-1000:1>
#define OUTPUT_CURRENT_TRIM_LOOP_RATE 30

//<o> P Rate *10 <0-200:1>
#define OUTPUT_CURRENT_TRIM_PID_P_RATE 15
//<o> P Effect <0-100:1>
#define OUTPUT_CURRENT_TRIM_PID_P_EFFECT 100

//<o> I Rate *10 <0-200:1>
#define OUTPUT_CURRENT_TRIM_PID_I_RATE 11
//<o> I Effect <0-100:1>
#define OUTPUT_CURRENT_TRIM_PID_I_EFFECT 50

//<o> D Rate *10 <0-200:1>
#define OUTPUT_CURRENT_TRIM_PID_D_RATE 0
//<o> D Effect <0-100:1>
#define OUTPUT_CURRENT_TRIM_PID_D_EFFECT 0
//<o> output Current Trim Max Voltage effect (volt) <0-100:1>
#define OUTPUT_CURRENT_TRIM_MAX_EFFECT_ON_VOLTAGE 10

//</h>OutPutVoltage




//<h>Input Voltage

//<o> Loop Rate <0-1000:1>
#define INPUT_VOLTAGE_TRIM_LOOP_RATE 30

//<o> P Rate *10 <0-200:1>
#define INPUT_VOLTAGE_TRIM_PID_P_RATE 15
//<o> P Effect <0-100:1>
#define INPUT_VOLTAGE_TRIM_PID_P_EFFECT 100

//<o> I Rate *10 <0-200:1>
#define INPUT_VOLTAGE_TRIM_PID_I_RATE 14
//<o> I Effect <0-100:1>
#define INPUT_VOLTAGE_TRIM_PID_I_EFFECT 50

//<o> D Rate *10 <0-200:1>
#define INPUT_VOLTAGE_TRIM_PID_D_RATE 0
//<o> D Effect <0-100:1>
#define INPUT_VOLTAGE_TRIM_PID_D_EFFECT 0
 
//</h>Input Voltage




//<h>EGT Max Temp Control

//<o> Loop Rate <0-1000:1>
#define EGT_MAX_TEMP_CONTROL_LOOP_RATE 30

//<o> P Rate *10 <0-200:1>
#define EGT_MAX_TEMP_CONTROL_PID_P_RATE 15
//<o> P Effect <0-100:1>
#define EGT_MAX_TEMP_CONTROL_PID_P_EFFECT 100

//<o> I Rate *10 <0-200:1>
#define EGT_MAX_TEMP_CONTROL_PID_I_RATE 14
//<o> I Effect <0-100:1>
#define EGT_MAX_TEMP_CONTROL_PID_I_EFFECT 50

//<o> D Rate *10 <0-200:1>
#define EGT_MAX_TEMP_CONTROL_PID_D_RATE 0
//<o> D Effect <0-100:1>
#define EGT_MAX_TEMP_CONTROL_PID_D_EFFECT 0
 
//</h>Input Voltage


//</h>PID Parameters


//<h>Engine Parameter Configs


//<o> Engine PID Rate <100-1000:200>
#define ENGINE_PID_RATE 200

//<o> Engine Rate <100-1000:200>
#define ENGINE_ROUTIN_RATE 200

//<o> Accelarate and Desalarate Rate (Rpm/Sec) <1-10000:1>
#define ACCEL_DECCEL_RATE 200

//<h>BLDC Confings
//<o> Engine Max Safe RPM (RPM)<100-100000:1>
#define ENGINE_MAX_SAFE_RPM 60000

//<o> Separator RPM (RPM)<1-50000:1>
#define SEPARATOR_RPM 20000

//<o> Fuel Max RPM (RPM)<1-50000:1>
#define FUEL_MAX_RPM 20000

//</h>BLDC Confings



//<h>Power Parameter Configs

//<o>Max Safe Generator Voltage <10-120:1>
#define GENERATOR_MAX_SAFE_VOLTAGE 95

 //<o>Idle Max Safe Generator Voltage <10-120:1>
#define GENERATOR_IDLE_MAX_SAFE_VOLTAGE 70

//<o>Min  Generator Voltage <10-120:1>
#define GENERATOR_MIN_VOLTAGE 40
 
//<o> Engine Max Safe Current Out (A)<1-40:1>
#define ENGINE_MAX_SAFE_CURRENT_OUT 28
 
//<o> Engine Nominal Voltage Out (V)<1-40:1>
#define ENGINE_NOMINAL_VOLTAGE_OUT 26

//<o> Engine Min Voltage Out (V)<1-40:1>
#define ENGINE_MIN_VOLTAGE_OUT 23

//<o> Engine Max Voltage Out (V)<1-40:1>
#define ENGINE_MAX_VOLTAGE_OUT 29


//</h>Power Parameter Configs
 


//<h>Start Parameter Configs


//<o> Engine Idle RPM (RPM)<1-60000:1>
#define ENGINE_IDLE_RPM 30000


//<o> Separator Wait Time (Sec)<1-40:1>
#define SEPARATOR_WAIT_TIME 5 //SEC

//<o> Starter min RPM (RPM)<1-50000:1>
#define STARTER_MIN_RPM 4000

//<o> Starter min RPM Wait Time (Sec)<1-40:1>
#define STARTER_MIN_RPM_WAIT_TIME 10 //SEC

//<o> min Ignition Egt (Deg)<1-300:1>
#define MIN_IGNITION_EGT_VAL 150 //Deg

//<o> Ignition Max Wait Time (Sec)<1-40:1>
#define IGNITION_MAX_WAIT_TIME 15 //SEC

//<o> Engine Rpm Up To Max RPM RATE (RPM/SEC)<1-40:1>
#define ENGINE_RPM_UP_TO_MAX_STARTER_RPM_RATE 2000 // RPM/SEC

//<o> Engine Max Start RPM Out (RPM)<1-30000:1>
#define ENGINE_MAX_START_RPM 14000

//<o> Starter Max Rpm Wait Time (Sec)<1-40:1>
#define STARTER_MAX_RPM_WAIT_TIME 10 //SEC

//<o> Engine Check Stable RPM After Starter Off Wait Time(Sec)<1-40:1>
#define ENGINE_CHECK_STABLE_RPM_AFTER_STARTER_OFF_WAIT_TIME 2 //SEC

//<o> Engine Check Stable RPM After Starter Off RPM Telorance (RPM)<1-2000:1>
#define ENGINE_CHECK_STABLE_RPM_AFTER_STARTER_OFF_RPM_TELORANCE 200 //RPM

//<o> Engine RPM Up To Idle RPM Rate (RPM/SEC)<1-40:1>
#define ENGINE_RPM_UP_TO_IDLE_RPM_RATE 2000 // RPM/SEC

//<o> Engine Reach Idle RPM Timeout (Sec)<1-40:1>
#define ENGINE_REACH_IDLE_RPM_TIME_OUT 10 //SEC

//</h>Start Parameter Configs


//<h>Cooling Parameter Configs


//<o> Engine Cooling Done EGT Temp (Deg)<1-200:1>
#define ENGINE_COOLING_DONE_EGT_TEMP 100
//<o> Engine Cooling Done Max Wait Time (Sec)<1-200:1>
#define ENGINE_COOLING_DONE_MAX_TIME 40
//<o> Engine Cooling Min RPM (RPM)<1-5000:1>
#define ENGINE_COOLING_MIN_RPM 2000
//<o> Engine Cooling Min RPM Telorance (RPM)<1-5000:1>
#define ENGINE_COOLING_MIN_RPM_TELORANCE 200
        
 
//</h>Cooling Parameter Configs
 
 
 
 
 
 //<h>Cold Crank Parameter Configs


//<o> ColdCrank Starter Max RPM (RPM)<1-20000:1>
#define COLD_CRANK_MAX_RPM 8000

//<o> ColdCrank Starter Engaged Time (Sec)<1-200:1>
#define COLD_CRANK_STARTER_ENGAGED_TIME 15
 //<o> ColdCrank Separator Engaged Time (Sec)<1-200:1>
#define COLD_CRANK_SEPARATOR_ENGAGED_TIME 30
  
  
 
//</h>Cold Crank Parameter Configs



// </h>Engine Parameter Configs


#define MaxRateIndex 20
extern const double expectedRate[MaxRateIndex][2];
 





















//*** <<< end of configuration section >>>    ***





#endif