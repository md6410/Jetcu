#include "main.h"
 
 
 // The default I2C Address is 0x60 when DIO_0 and DIO_1 are 0V on start-up
// (There is a typo in the datasheet that suggests it is 0x61. It isn't...!)
// The address can be configured in EEPROM too using setI2Caddress
//const uint8_t ACS37800_DEFAULT_I2C_ADDRESS = 0x60;

//Customer Access Code - stored in volatile register 0x2F
const uint32_t ACS37800_CUSTOMER_ACCESS_CODE = 0x4F70656E;

//Default sense resistance for voltage measurement (Ohms)
const float ACS37800_DEFAULT_SENSE_RES = 8200;

//Default voltage-divider resistance for voltage measurement (Ohms)
const float ACS37800_DEFAULT_DIVIDER_RES = 1000000;

//Default current-sensing range
//ACS37800KMACTR-030B3-I2C is a 30.0 Amp part - as used on the SparkFun Qwiic Power Meter
//ACS37800KMACTR-090B3-I2C is a 90.0 Amp part
const float ACS37800_DEFAULT_CURRENT_RANGE = 30;


//EEPROM Registers
const uint8_t ACS37800_REGISTER_EEPROM_0B = 0x0B;
const uint8_t ACS37800_REGISTER_EEPROM_0C = 0x0C;
const uint8_t ACS37800_REGISTER_EEPROM_0D = 0x0D;
const uint8_t ACS37800_REGISTER_EEPROM_0E = 0x0E;
const uint8_t ACS37800_REGISTER_EEPROM_0F = 0x0F;

//Shadow Registers
//At power up, all shadow registers are loaded from EEPROM, including all configuration parameters.
//The shadow registers can be written to in order to change the device behavior without having to
//perform an EEPROM write. Any changes made in shadow memory are volatile and do not persist through a reset event.
const uint8_t ACS37800_REGISTER_SHADOW_1B = 0x1B;
const uint8_t ACS37800_REGISTER_SHADOW_1C = 0x1C;
const uint8_t ACS37800_REGISTER_SHADOW_1D = 0x1D;
const uint8_t ACS37800_REGISTER_SHADOW_1E = 0x1E;
const uint8_t ACS37800_REGISTER_SHADOW_1F = 0x1F;

//Volatile Registers
const uint8_t ACS37800_REGISTER_VOLATILE_20 = 0x20;
const uint8_t ACS37800_REGISTER_VOLATILE_21 = 0x21;
const uint8_t ACS37800_REGISTER_VOLATILE_22 = 0x22;
const uint8_t ACS37800_REGISTER_VOLATILE_25 = 0x25;
const uint8_t ACS37800_REGISTER_VOLATILE_26 = 0x26;
const uint8_t ACS37800_REGISTER_VOLATILE_27 = 0x27;
const uint8_t ACS37800_REGISTER_VOLATILE_28 = 0x28;
const uint8_t ACS37800_REGISTER_VOLATILE_29 = 0x29;
const uint8_t ACS37800_REGISTER_VOLATILE_2A = 0x2A;
const uint8_t ACS37800_REGISTER_VOLATILE_2C = 0x2C;
const uint8_t ACS37800_REGISTER_VOLATILE_2D = 0x2D;
const uint8_t ACS37800_REGISTER_VOLATILE_2F = 0x2F;
const uint8_t ACS37800_REGISTER_VOLATILE_30 = 0x30;

const float ACS37800_CRS_SNS_GAINS[8] = { 1.0, 2.0, 3.0, 3.5, 4.0, 4.5, 5.5, 8.0 };


//ACS37800KMACTR-030B3-I2C is a 30.0 Amp part  
//ACS37800KMACTR-090B3-I2C is a 90.0 Amp part
float _currentSensingRange= 30; //Amp 
//The value of the divider resistance for voltage measurement in Ohms
float _dividerResistance = ACS37800_DEFAULT_DIVIDER_RES;
//The value of the sense resistor for voltage measurement in Ohms
float _senseResistance = ACS37800_DEFAULT_SENSE_RES;

bool getCurrentCoarseGain(float *currentCoarseGain){
  ACS37800_REGISTER_0B_t store;
	store.data.all=5;
  if(!curSensI2cRead4Byte( ACS37800_REGISTER_SHADOW_1B,(uint8_t*)&store.data.all))return false; // Read register 1B
  float gain = ACS37800_CRS_SNS_GAINS[store.data.bits.crs_sns]; 
	ddebug("\r\n Gain: %f, %d",gain,store.data.bits.crs_sns);
  *currentCoarseGain = gain; //Return the gain
	
  return true;
}

 


//Set the number of samples for RMS calculations. Bypass_N_Enable must be set/true for this to have effect.
bool  setNumberOfSamples(uint32_t numberOfSamples, bool _eeprom){
	
  if(!curSensI2cWrite4Byte( ACS37800_REGISTER_VOLATILE_2F,(uint8_t*)&ACS37800_CUSTOMER_ACCESS_CODE))return false; // Set the customer access code
  ACS37800_REGISTER_0F_t store;
  if(! curSensI2cRead4Byte( ACS37800_REGISTER_SHADOW_1F,(uint8_t*)&store.data.all))return false; // Read register 1F
  store.data.bits.n = numberOfSamples & 0x3FF; //Adjust the number of samples (limit to 10 bits)
  if(!curSensI2cWrite4Byte( ACS37800_REGISTER_SHADOW_1F,(uint8_t*)&store.data.all))return false; // Write register 1F

  if (_eeprom){ // Check if user wants to set eeprom too 
    if(! curSensI2cRead4Byte( ACS37800_REGISTER_EEPROM_0F,(uint8_t*)&store.data.all))return false; // Read register 0F
    store.data.bits.n = numberOfSamples & 0x3FF; //Adjust the number of samples (limit to 10 bits)
    if(! curSensI2cWrite4Byte( ACS37800_REGISTER_EEPROM_0F,(uint8_t*)&store.data.all))return false; // Write register 0F
  }

  if(! curSensI2cWrite4Byte( ACS37800_REGISTER_VOLATILE_2F,0))return false; // Clear the customer access code
  delay(100); // Allow time for the shadow/eeprom memory to be updated - otherwise the next readRegister will return zero...

  return true;
}
bool  setBypassNenable(bool bypass, bool _eeprom){
	
	
 if(!curSensI2cWrite4Byte( ACS37800_REGISTER_VOLATILE_2F,(uint8_t*)&ACS37800_CUSTOMER_ACCESS_CODE))return false; // Set the customer access code


  ACS37800_REGISTER_0F_t store;
  if(! curSensI2cRead4Byte( ACS37800_REGISTER_SHADOW_1F,(uint8_t*)&store.data.all))return false; // Read register 1F
 

  if (bypass) //Adjust bypass_n_en
  {
    store.data.bits.bypass_n_en = 1;
  }
  else
  {
    store.data.bits.bypass_n_en = 0;
  }

  if(!curSensI2cWrite4Byte( ACS37800_REGISTER_SHADOW_1F,(uint8_t*)&store.data.all))return false; // Write register 1F


	if (_eeprom){ // Check if user wants to set eeprom too 
		if(! curSensI2cRead4Byte( ACS37800_REGISTER_EEPROM_0F,(uint8_t*)&store.data.all))return false; // Read register 0F
		store.data.bits.bypass_n_en = bypass;
		if(! curSensI2cWrite4Byte( ACS37800_REGISTER_EEPROM_0F,(uint8_t*)&store.data.all))return false; // Write register 0F
	}
 
  delay(100); // Allow time for the shadow/eeprom memory to be updated - otherwise the next readRegister will return zero...

	return true;
}
// Read volatile registers 0x2A and 0x2C. Return the vInst (Volts), iInst (Amps) and pInst (VAR).
bool readInstantaneous(float *vInst, float *iInst, float *pInst){
  ACS37800_REGISTER_2A_t store;
	
	if(! curSensI2cRead4Byte( ACS37800_REGISTER_VOLATILE_2A,(uint8_t*)&store.data.all))return false; // Read register 1F
 

  //Extract the vcodes. Convert to voltage in Volts.
  union
  {
    int16_t Signed;
    uint16_t unSigned;
  } signedUnsigned; // Avoid any ambiguity when casting to signed int

  //Extract vcodes as signed int
  //vcodes as actually int16_t but is stored in a uint32_t as a 16-bit bitfield
  signedUnsigned.unSigned = store.data.bits.vcodes;
  float volts = (float)signedUnsigned.Signed;
 
  // Datasheet says "Voltage Channel ADC Sensitivity: 110 LSB/mV"
  volts /= 27500.0; //Convert from codes to the fraction of ADC Full Scale
  volts *= 250; //Convert to mV (Differential Input Range is +/- 250mV)
  volts /= 1000; //Convert to Volts
  //Correct for the voltage divider: (RISO1 + RISO2 + RSENSE) / RSENSE
  //Or:  (RISO1 + RISO2 + RISO3 + RISO4 + RSENSE) / RSENSE
  float resistorMultiplier = (_dividerResistance + _senseResistance) / _senseResistance;
  volts *= resistorMultiplier;
 
  *vInst = volts;

  //Extract the icodes. Convert to current in Amps.
  signedUnsigned.unSigned = store.data.bits.icodes; //Extract icodes as signed int
  float amps = (float)signedUnsigned.Signed;
 
  amps /= 27500.0; //Convert from codes to the fraction of ADC Full Scale
  amps *= _currentSensingRange; //Convert to Amps
 
  *iInst = amps;

  ACS37800_REGISTER_2C_t pstore;
 
  if(! curSensI2cRead4Byte( ACS37800_REGISTER_VOLATILE_2C,(uint8_t*)&pstore.data.all))return false; // Read register 1F
 
  //Extract pinstant as signed int. Convert to W
  //pinstant as actually int16_t but is stored in a uint32_t as a 16-bit bitfield
  signedUnsigned.unSigned = pstore.data.bits.pinstant;
  float power = (float)signedUnsigned.Signed;
 
  //Datasheet says: 3.08 LSB/mW for the 30A version and 1.03 LSB/mW for the 90A version
  float LSBpermW = 3.08; // LSB per mW
  LSBpermW *= 30.0 / _currentSensingRange; // Correct for sensor version
  power /= LSBpermW; //Convert from codes to mW
  //Correct for the voltage divider: (RISO1 + RISO2 + RSENSE) / RSENSE
  //Or:  (RISO1 + RISO2 + RISO3 + RISO4 + RSENSE) / RSENSE
  power *= resistorMultiplier;
  power /= 1000; // Convert from mW to W
 
  *pInst = power;

  return true;
}
bool acsInit(void){
	float tempF=0;

	/*if(!getCurrentCoarseGain(&tempF)){
		ddebug("\r\n ACS Initiate Failed !" ); 	 
		return false;
	}*/
		while (!getCurrentCoarseGain(&tempF)){
		ddebug("\r\n ACS Initiate Failed !" ); 	 
		delay(500);
	
	}
	/*	while (!getCurrentCoarseGain(&tempF)){
		ddebug("\r\n ACS Initiate Failed !" ); 	 
		delay(500);
		return false;
	}
		*/
// From the ACS37800 datasheet:
  // CONFIGURING THE DEVICE FOR DC APPLICATIONS : FIXED SETTING OF N
  // Set bypass_n_en = 1. This setting disables the dynamic calculation of n based off voltage zero crossings
  // and sets n to a fixed value, which is set using EERPOM field n
  //
  // Sample rate is 32kHz. Maximum number of samples is 1023 (0x3FF) (10-bit)
  setNumberOfSamples(1023, true); // Set the number of samples in shadow memory and eeprom
  setBypassNenable(true, true); // Enable bypass_n in shadow memory and eeprom
 
  // By default, the current range is set for the 30A version of the ACS37800
  // Uncomment the next line if you are using the 90A version:
  //mySensor.setCurrentRange(90);


		
/*
	
	
	 		 float volts = 0.0;
  float amps = 0.0;
  float watts = 0.0;

	//	ddebug("\r\nTick");
		


   readInstantaneous(&volts, &amps, &watts); // Read the instantaneous voltage, current and power
  ddebug("\r\nACS Volts: %f Amps: %f Watts: %f",volts,amps,watts);
	*/
	
	return true;
}









