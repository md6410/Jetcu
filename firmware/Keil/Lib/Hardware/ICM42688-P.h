#ifndef ICM42688_P_H 
#define ICM42688_P_H 
 
#include "main.h"
 
//BANK 0
#define ICM_BANK0_DEVICE_CONFIG 						17   //Soft Reset SPI Mode
#define ICM_BANK0_DRIVE_CONFIG  						19   //SPI_SLEW_RATE I2C_SLEW_RATE
#define ICM_BANK0_INT_CONFIG 								20   
#define ICM_BANK0_FIFO_CONFIG								22   
#define ICM_BANK0_TEMP_DATA1 								29   
#define ICM_BANK0_TEMP_DATA0 								30   
#define ICM_BANK0_ACCEL_DATA_X1 						31   
#define ICM_BANK0_ACCEL_DATA_X0 						32   
#define ICM_BANK0_ACCEL_DATA_Y1 						33  
#define ICM_BANK0_ACCEL_DATA_Y0 						34   
#define ICM_BANK0_ACCEL_DATA_Z1 						35
#define ICM_BANK0_ACCEL_DATA_Z0 						36 
#define ICM_BANK0_GYRO_DATA_X1 							37
#define ICM_BANK0_GYRO_DATA_X0 							38 
#define ICM_BANK0_GYRO_DATA_Y1 							39 
#define ICM_BANK0_GYRO_DATA_Y0 						40
#define ICM_BANK0_GYRO_DATA_Z1 						41 
#define ICM_BANK0_GYRO_DATA_Z0 						42
#define ICM_BANK0_TMST_FSYNCH 							43
#define ICM_BANK0_TMST_FSYNCL								44
#define ICM_BANK0_INT_STATUS 								45
#define ICM_BANK0_FIFO_COUNTH 							46
#define ICM_BANK0_FIFO_COUNTL 							47
#define ICM_BANK0_FIFO_DATA 								48
#define ICM_BANK0_APEX_DATA0 								49
#define ICM_BANK0_APEX_DATA1 								50 
#define ICM_BANK0_APEX_DATA2 								51 
#define ICM_BANK0_APEX_DATA3 								52
#define ICM_BANK0_APEX_DATA4 								53
#define ICM_BANK0_APEX_DATA5 								54
#define ICM_BANK0_INT_STATUS2 							55
#define ICM_BANK0_INT_STATUS3								56 
#define ICM_BANK0_SIGNAL_PATH_RESET 				75 
#define ICM_BANK0_INTF_CONFIG0 							76
#define ICM_BANK0_INTF_CONFIG1 							77 
#define ICM_BANK0_PWR_MGMT0 								78
#define ICM_BANK0_GYRO_CONFIG0 							79 
#define ICM_BANK0_ACCEL_CONFIG0 						80 
#define ICM_BANK0_GYRO_CONFIG1 							81 
#define ICM_BANK0_GYRO_ACCEL_CONFIG0 				82
#define ICM_BANK0_ACCEL_CONFIG1 						83 
#define ICM_BANK0_TMST_CONFIG 							84
#define ICM_BANK0_APEX_CONFIG0 							86
#define ICM_BANK0_SMD_CONFIG 								87
#define ICM_BANK0_FIFO_CONFIG1 							95 
#define ICM_BANK0_FIFO_CONFIG2 							96
#define ICM_BANK0_FIFO_CONFIG3 							97 
#define ICM_BANK0_FSYNC_CONFIG 							98
#define ICM_BANK0_INT_CONFIG0 							99
#define ICM_BANK0_INT_CONFIG1 							100
#define ICM_BANK0_INT_SOURCE0 							101
#define ICM_BANK0_INT_SOURCE1 							102 
#define ICM_BANK0_INT_SOURCE3 							104
#define ICM_BANK0_INT_SOURCE4 							105 
#define ICM_BANK0_FIFO_LOST_PKT0 						108
#define ICM_BANK0_FIFO_LOST_PKT1 						109
#define ICM_BANK0_SELF_TEST_CONFIG					112
#define ICM_BANK0_WHO_AM_I 									117 
#define ICM_BANK0_REG_BANK_SEL 							118

 
//BANK 1
#define ICM_BANK1_SENSOR_CONFIG0						3
#define ICM_BANK1_GYRO_CONFIG_STATIC2				11
#define ICM_BANK1_GYRO_CONFIG_STATIC3				12
#define ICM_BANK1_GYRO_CONFIG_STATIC4				13
#define ICM_BANK1_GYRO_CONFIG_STATIC5				14
#define ICM_BANK1_GYRO_CONFIG_STATIC6				15
#define ICM_BANK1_GYRO_CONFIG_STATIC7				16
#define ICM_BANK1_GYRO_CONFIG_STATIC8				17
#define ICM_BANK1_GYRO_CONFIG_STATIC9				18
#define ICM_BANK1_GYRO_CONFIG_STATIC10			19
#define ICM_BANK1_XG_ST_DATA								95
#define ICM_BANK1_YG_ST_DATA								96
#define ICM_BANK1_ZG_ST_DATA								97
#define ICM_BANK1_TMSTVAL0									98
#define ICM_BANK1_TMSTVAL1									99
#define ICM_BANK1_TMSTVAL2									100
#define ICM_BANK1_INTF_CONFIG4							122
#define ICM_BANK1_INTF_CONFIG5							123
#define ICM_BANK1_INTF_CONFIG6							124

//BANK 2
#define ICM_BANK2_ACCEL_CONFIG_STATIC2			03
#define ICM_BANK2_ACCEL_CONFIG_STATIC3			04
#define ICM_BANK2_ACCEL_CONFIG_STATIC4			05
#define ICM_BANK2_XA_ST_DATA								59
#define ICM_BANK2_YA_ST_DATA								60
#define ICM_BANK2_ZA_ST_DATA								61

//BANK 4
#define ICM_BANK4_APEX_CONFIG1 							64
#define ICM_BANK4_APEX_CONFIG2 							65
#define ICM_BANK4_APEX_CONFIG3 							66
#define ICM_BANK4_APEX_CONFIG4 							67
#define ICM_BANK4_APEX_CONFIG5 							68
#define ICM_BANK4_APEX_CONFIG6							69
#define ICM_BANK4_APEX_CONFIG7 							70
#define ICM_BANK4_APEX_CONFIG8 							71
#define ICM_BANK4_APEX_CONFIG9 							72
#define ICM_BANK4_ACCEL_WOM_X_THR 					74
#define ICM_BANK4_ACCEL_WOM_Y_THR 					75
#define ICM_BANK4_ACCEL_WOM_Z_THR						76
#define ICM_BANK4_INT_SOURCE6 							77
#define ICM_BANK4_INT_SOURCE7 							78
#define ICM_BANK4_INT_SOURCE8 							79
#define ICM_BANK4_INT_SOURCE9 							80
#define ICM_BANK4_INT_SOURCE10 							81
#define ICM_BANK4_OFFSET_USER0 							119
#define ICM_BANK4_OFFSET_USER1							120
#define ICM_BANK4_OFFSET_USER2 							121
#define ICM_BANK4_OFFSET_USER3							122
#define ICM_BANK4_OFFSET_USER4 							123
#define ICM_BANK4_OFFSET_USER5 							124
#define ICM_BANK4_OFFSET_USER6 							125
#define ICM_BANK4_OFFSET_USER7 							126
#define ICM_BANK4_OFFSET_USER8 							127


//Scale Factor
#define ICM42688_GYRO_SCALE_FACTOR_250 131.0f
#define ICM42688_GYRO_SCALE_FACTOR_500 65.5f
#define ICM42688_GYRO_SCALE_FACTOR_1000 32.8f
#define ICM42688_GYRO_SCALE_FACTOR_2000 16.4f

#define ICM42688_ACCEL_SCALE_FACTOR_2 16384.0f
#define ICM42688_ACCEL_SCALE_FACTOR_4 8192.0f
#define ICM42688_ACCEL_SCALE_FACTOR_8 4096.0f
#define ICM42688_ACCEL_SCALE_FACTOR_16 2048.0f
 
#define ACCEL_Sensitivity ICM42688_ACCEL_SCALE_FACTOR_16
#define GYRO_Sensitivity ICM42688_GYRO_SCALE_FACTOR_2000
#define TEMP_Sensitivity 132.48f
#define ICM_InitRegNum 24


#define IMU_CS 0



typedef struct __attribute__((packed)){	
uint8_t header;
int16_t ax,ay,az,gx,gy,gz;
int8_t temp;
int16_t 	timeStamp;
}IcmTypeDef;

bool getImuCalibrateStatus(void);
void printImuSensor(uint8_t index );
bool runGyroCalibrate(void);
void checkForRunCalibrate(void);
bool getCalibrationStatus(void);
bool imuSensorInit(void);
bool reinitialize(uint8_t sensorId);
void calculateAccelBias(uint8_t sensorIndex);
IMUSensorDataTypeDef getAllImuSensor(uint8_t sensorIndex);

 
#endif 





