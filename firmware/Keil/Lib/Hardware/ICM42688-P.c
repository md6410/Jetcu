#include "main.h"

#define GYRO_VAL_LIMIT	GYRO_Sensitivity*2000 	//2000radian/s
#define ACCEL_VAL_LIMIT ACCEL_Sensitivity*16 		//16 G
#define TEMP_VAL_LIMIT 	TEMP_Sensitivity*20 		//20 Deg

float accelBias[4][3]={{0,0,0},{0,0,0},{0,0,0},{0,0,0}},accelScale[4][3]={{0,0,0},{0,0,0},{0,0,0},{0,0,0}};
IMUSensorDataTypeDef ICMSensorData[4];
bool GyroCalibrateStatus=false,runGyroCalibrateStatus=false;
	
bool getImuCalibrateStatus(void){
return GyroCalibrateStatus;
}
void printImuSensor(uint8_t index ){
	
	//getAllImuSensor(index);
	/*
	ddebug("\r\n Ax:%2.3f Ay:%2.3f Az:%2.3f Gx:%2.3f Gy:%2.3f Gz:%2.3f ",
	
	
	ICMSensorData[index].Ax,
	ICMSensorData[index].Ay,
	ICMSensorData[index].Az,
	ICMSensorData[index].Gx,
	ICMSensorData[index].Gy,
	ICMSensorData[index].Gz 
	);
	*/
	
	ddebug("\r\n%2.3f,%2.3f,%2.3f,%2.3f,%2.3f,%2.3f",
	
	ICMSensorData[index].Ax,
	ICMSensorData[index].Ay,
	ICMSensorData[index].Az,
	ICMSensorData[index].Gx,
	ICMSensorData[index].Gy,
	ICMSensorData[index].Gz
	//ICMSensorData[index].eularData.pitch,
//	ICMSensorData[index].eularData.roll
	
	
	);
	
}


bool getCalibrationStatus(void){
	return GyroCalibrateStatus;
	
}
void ICM9250_SPIx_Write(uint8_t sensorIndex,uint8_t reg_addr, uint8_t data){
/*	ICMCs(sensorIndex,true);
	
	ICMSendSpi(reg_addr);
	ICMSendSpi(data);
	
	ICMCs(sensorIndex,false);*/
}
void ICM9250_SPIx_Writes( uint8_t sensorIndex,uint8_t reg_addr, uint8_t len, uint8_t* data){
	uint32_t i = 0;
/*	ICMCs(sensorIndex,true);
	ICMSendSpi(reg_addr);
	while(i < len){
		ICMSendSpi(data[i++]);
	}
	ICMCs(sensorIndex,false);*/
}

uint8_t ICM9250_SPIx_Read( uint8_t sensorIndex,uint8_t reg_addr){
	uint8_t data = 0;
	/*ICMCs(sensorIndex,false);
	ICMCs(sensorIndex,true);
	ICMSendSpi(0x80 | reg_addr);
	data = ICMSendSpi(0);
	ICMCs(sensorIndex,false);*/
	
	return data;
}

void ICM9250_SPIx_Reads(uint8_t sensorIndex,uint8_t reg_addr, uint8_t* data, uint16_t len){
	/*uint32_t i = 0;
	uint8_t dummy = 0x00;

	ICMCs(sensorIndex,true);
	ICMSendSpi(0x80 | reg_addr);
	while(i < len){
		data[i++] = ICMSendSpi(dummy);
	}
	ICMCs(sensorIndex,false);*/
}
bool isIcmAlive(uint8_t sensorIndex){
	//ICM42688-p =71
	return (bool)(ICM9250_SPIx_Read(IMU_CS,ICM_BANK0_WHO_AM_I)==71);
}

void resetIcm(uint8_t sensorIndex){
	ICM9250_SPIx_Write(sensorIndex,ICM_BANK0_DEVICE_CONFIG,0x01);//Soft Reset
}
IMUSensorDataTypeDef getGyroSensors(uint8_t sensorIndex){

	int16_t response[3];
	
	if(sensorIndex>3){
		ddebug("\r\n ICM Gyro Index Not Supported :%d",sensorIndex);
		return ICMSensorData[0];//Error
	}
	ICM9250_SPIx_Write(sensorIndex,ICM_BANK0_REG_BANK_SEL,0);
	ICM9250_SPIx_Reads(sensorIndex,ICM_BANK0_GYRO_DATA_X1,(uint8_t*)response,6);
	/*
	ICMSensorData[sensorIndex].Gx=(float)response[0]/GYRO_Sensitivity;;
	ICMSensorData[sensorIndex].Gx-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_X_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)]; 

	ICMSensorData[sensorIndex].Gy=(float)response[1]/GYRO_Sensitivity;;
	ICMSensorData[sensorIndex].Gy-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_Y_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)]; 

	ICMSensorData[sensorIndex].Gz=(float)response[2]/GYRO_Sensitivity;;
	ICMSensorData[sensorIndex].Gz-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_Z_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)]; 
*/
	return ICMSensorData[sensorIndex];

}

IMUSensorDataTypeDef getAccelSensors(uint8_t sensorIndex){
	int16_t response[3];
	
	if(sensorIndex>3){
		ddebug("\r\n ICM Accel Index Not Supported :%d",sensorIndex);
		return ICMSensorData[0];//Error
	}
 ICM9250_SPIx_Write(sensorIndex,ICM_BANK0_REG_BANK_SEL,0);
	ICM9250_SPIx_Reads(sensorIndex,ICM_BANK0_ACCEL_DATA_X1,(uint8_t*)response,6);
		
	ICMSensorData[sensorIndex].Ax=(float)response[0]/ACCEL_Sensitivity;;	
	ICMSensorData[sensorIndex].Ax-=accelBias[sensorIndex][0];
	ICMSensorData[sensorIndex].Ax*=accelScale[sensorIndex][0];		
	
	ICMSensorData[sensorIndex].Ay=(float)response[1]/ACCEL_Sensitivity;;	
	ICMSensorData[sensorIndex].Ay-=accelBias[sensorIndex][1];
	ICMSensorData[sensorIndex].Ay*=accelScale[sensorIndex][1];
		
	ICMSensorData[sensorIndex].Az=(float)response[2]/ACCEL_Sensitivity;;	
	ICMSensorData[sensorIndex].Az-=accelBias[sensorIndex][2];
	ICMSensorData[sensorIndex].Az*=accelScale[sensorIndex][2];
	
	return ICMSensorData[sensorIndex];

}


IMUSensorDataTypeDef getAllImuSensors(uint8_t sensorIndex){
	
	#define GYRO_LPF_VAL getApSetting()->nedSpdCoEficientLpf//0.05f
	#define ACCEL_LPF_VAL 0.05f
	/*
IcmTypeDef dataTemp[IMU_SENSOR_READ_TIME];
 uint8_t dataLenTemp[2];
 uint16_t dataLen=0;
//	ICM9250_SPIx_Write(sensorIndex,ICM_BANK0_REG_BANK_SEL,0);
//	ICM9250_SPIx_Reads(sensorIndex,ICM_BANK0_FIFO_DATA,(uint8_t*)&dataTemp,16);
//	ICM9250_SPIx_Write(sensorIndex,ICM_BANK0_SIGNAL_PATH_RESET,2);//flush fifo
 

	ICM9250_SPIx_Write(sensorIndex,ICM_BANK0_REG_BANK_SEL,0);
	ICM9250_SPIx_Reads(sensorIndex,ICM_BANK0_FIFO_COUNTH,dataLenTemp,2);
	
	dataLen=(uint16_t)(dataLenTemp[1]|((uint16_t)dataLenTemp[0]<<8));

	if(dataLen>=IMU_SENSOR_READ_TIME){
		ICM9250_SPIx_Reads(sensorIndex,ICM_BANK0_FIFO_DATA,(uint8_t*)&dataTemp,16*IMU_SENSOR_READ_TIME);
		ICM9250_SPIx_Write(sensorIndex,ICM_BANK0_SIGNAL_PATH_RESET,2);//flush fifo
	}else{
		ICM9250_SPIx_Write(sensorIndex,ICM_BANK0_SIGNAL_PATH_RESET,2);//flush fifo		
		return ICMSensorData[sensorIndex];
	}*/
 
#if IMU_SENSOR_READ_TIME==3
	if((dataTemp[0].header==104)&&(dataTemp[1].header==104)&&(dataTemp[2].header==104)){//The Header Check

			float predata=0,calcData=0;
			int32_t dataTemp16=0;
			updateRate(IMU_RATE);
			

			dataTemp16=(dataTemp[0].ax+dataTemp[1].ax+dataTemp[2].ax)/IMU_SENSOR_READ_TIME; 
			dataTemp16=quickMedianFilter3Int16_3(dataTemp[0].ax,dataTemp[1].ax,dataTemp[2].ax);
			
			calcData=(float)(dataTemp16)/ACCEL_Sensitivity;	
			calcData-=accelBias[sensorIndex][0];
			calcData*=accelScale[sensorIndex][0];	
			ICMSensorData[sensorIndex].Ax=lowPassFilterF(calcData,&predata,GYRO_LPF_VAL);	//0.05
			predata=ICMSensorData[sensorIndex].Ax;
	
			dataTemp16=(dataTemp[0].ay+dataTemp[1].ay+dataTemp[2].ay)/IMU_SENSOR_READ_TIME; 
			dataTemp16=quickMedianFilter3Int16_3(dataTemp[0].ay,dataTemp[1].ay,dataTemp[2].ay);
			
			calcData=(float)(dataTemp16)/ACCEL_Sensitivity;	
			calcData-=accelBias[sensorIndex][1];
			calcData*=accelScale[sensorIndex][1];
			ICMSensorData[sensorIndex].Ay=lowPassFilterF(calcData,&predata,GYRO_LPF_VAL);	
			predata=ICMSensorData[sensorIndex].Ay;
			
			dataTemp16=(dataTemp[0].az+dataTemp[1].az+dataTemp[2].az)/IMU_SENSOR_READ_TIME; 
			dataTemp16=quickMedianFilter3Int16_3(dataTemp[0].az,dataTemp[1].az,dataTemp[2].az);
			
			calcData=(float)(dataTemp16)/ACCEL_Sensitivity;	
			calcData-=accelBias[sensorIndex][2];
			calcData*=accelScale[sensorIndex][2];
			ICMSensorData[sensorIndex].Az=lowPassFilterF(calcData,&predata,GYRO_LPF_VAL);	
			predata=ICMSensorData[sensorIndex].Az;	
 
 
			predata=ICMSensorData[sensorIndex].Gx;	
			dataTemp16=quickMedianFilter3Int16_3(dataTemp[0].gx,dataTemp[1].gx,dataTemp[2].gx);
			ICMSensorData[sensorIndex].Gx=(float)(dataTemp16)/GYRO_Sensitivity;
			ICMSensorData[sensorIndex].Gx-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_X_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)];
			//ICMSensorData[sensorIndex].Gx=lowPassFilterF(ICMSensorData[sensorIndex].Gx,&predata,GYRO_LPF_VAL); 	
			//getSensorsVal()->finalGyro[0]=ICMSensorData[sensorIndex].Gx;
			
			predata=ICMSensorData[sensorIndex].Gy;		
			dataTemp16=quickMedianFilter3Int16_3(dataTemp[0].gy,dataTemp[1].gy,dataTemp[2].gy);
			ICMSensorData[sensorIndex].Gy=(float)(dataTemp16)/GYRO_Sensitivity;
			ICMSensorData[sensorIndex].Gy-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_Y_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)];
			//ICMSensorData[sensorIndex].Gy=lowPassFilterF(ICMSensorData[sensorIndex].Gy,&predata,GYRO_LPF_VAL); 		
		//	getSensorsVal()->finalGyro[1]=ICMSensorData[sensorIndex].Gy;
			
			predata=ICMSensorData[sensorIndex].Gz;
			dataTemp16=quickMedianFilter3Int16_3(dataTemp[0].gz,dataTemp[1].gz,dataTemp[2].gz);
			ICMSensorData[sensorIndex].Gz=(float)(dataTemp16)/GYRO_Sensitivity;
			ICMSensorData[sensorIndex].Gz-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_Z_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)];
		//ICMSensorData[sensorIndex].Gz=lowPassFilterF(ICMSensorData[sensorIndex].Gz,&predata,GYRO_LPF_VAL); 	
	//	getSensorsVal()->finalGyro[2]=ICMSensorData[sensorIndex].Gz;
						
			ICMSensorData[sensorIndex].MpTemp=(dataTemp[0].temp/2.07f)+25;
	}
#elif (IMU_SENSOR_READ_TIME==1)
	if((dataTemp[0].header==104)){//The Header Check

			float predata=0,calcData=0;
	 
			updateRate(IMU_RATE);
			
 
			
			calcData=(float)(dataTemp[0].ax)/ACCEL_Sensitivity;	
			calcData-=accelBias[sensorIndex][0];
			calcData*=accelScale[sensorIndex][0];	
			ICMSensorData[sensorIndex].Ax=lowPassFilterF(calcData,&predata,GYRO_LPF_VAL);	//0.05
			predata=ICMSensorData[sensorIndex].Ax;
 
	
			calcData=(float)(dataTemp[0].ay)/ACCEL_Sensitivity;	
			calcData-=accelBias[sensorIndex][1];
			calcData*=accelScale[sensorIndex][1];
			ICMSensorData[sensorIndex].Ay=lowPassFilterF(calcData,&predata,GYRO_LPF_VAL);	
			predata=ICMSensorData[sensorIndex].Ay;
 
			calcData=(float)(dataTemp[0].az)/ACCEL_Sensitivity;	
			calcData-=accelBias[sensorIndex][2];
			calcData*=accelScale[sensorIndex][2];
			ICMSensorData[sensorIndex].Az=lowPassFilterF(calcData,&predata,GYRO_LPF_VAL);	
			predata=ICMSensorData[sensorIndex].Az;
 
	 
			ICMSensorData[sensorIndex].Gx=(float)(dataTemp[0].gx)/GYRO_Sensitivity;
			ICMSensorData[sensorIndex].Gx-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_X_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)];
			//ICMSensorData[sensorIndex].Gx=lowPassFilterF(ICMSensorData[sensorIndex].Gx,&predata,GYRO_LPF_VAL); 	
			//getSensorsVal()->finalGyro[0]=ICMSensorData[sensorIndex].Gx;
			predata=ICMSensorData[sensorIndex].Gx;
					
			ICMSensorData[sensorIndex].Gy=(float)(dataTemp[0].gy)/GYRO_Sensitivity;
			ICMSensorData[sensorIndex].Gy-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_Y_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)];
			//ICMSensorData[sensorIndex].Gy=lowPassFilterF(ICMSensorData[sensorIndex].Gy,&predata,GYRO_LPF_VAL); 		
		//	getSensorsVal()->finalGyro[1]=ICMSensorData[sensorIndex].Gy;
			predata=ICMSensorData[sensorIndex].Gy;
			
		 
			ICMSensorData[sensorIndex].Gz=(float)(dataTemp[0].gz)/GYRO_Sensitivity;
			ICMSensorData[sensorIndex].Gz-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_Z_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)];
		//ICMSensorData[sensorIndex].Gz=lowPassFilterF(ICMSensorData[sensorIndex].Gz,&predata,GYRO_LPF_VAL); 	
	//	getSensorsVal()->finalGyro[2]=ICMSensorData[sensorIndex].Gz;
			predata=ICMSensorData[sensorIndex].Gz;
				
			ICMSensorData[sensorIndex].MpTemp=(dataTemp[0].temp/2.07f)+25;
		}
#endif

	return ICMSensorData[sensorIndex];
	
	
 /*
 	IcmTypeDef dataTemp;
 
	ICM9250_SPIx_Write(sensorIndex,ICM_BANK0_REG_BANK_SEL,0);
	ICM9250_SPIx_Reads(sensorIndex,ICM_BANK0_FIFO_DATA,(uint8_t*)&dataTemp,16);
	ICM9250_SPIx_Write(sensorIndex,ICM_BANK0_SIGNAL_PATH_RESET,2);//flush fifo
float predata=0,calcData=0;

	if(dataTemp.header==104){//The Header Check
			updateRate(IMU_RATE);
			predata=ICMSensorData[sensorIndex].Ax;
			calcData=(float)(dataTemp.ax)/ACCEL_Sensitivity;	
			calcData-=accelBias[sensorIndex][0];
			calcData*=accelScale[sensorIndex][0];	
			ICMSensorData[sensorIndex].Ax=lowPassFilterF(calcData,&predata,0.05f);	//0.05
			
			predata=ICMSensorData[sensorIndex].Ay;
			calcData=(float)(dataTemp.ay)/ACCEL_Sensitivity;	
			calcData-=accelBias[sensorIndex][1];
			calcData*=accelScale[sensorIndex][1];
			ICMSensorData[sensorIndex].Ay=lowPassFilterF(calcData,&predata,0.05f);	
			
			predata=ICMSensorData[sensorIndex].Az;	
			calcData=(float)(dataTemp.az)/ACCEL_Sensitivity;	
			calcData-=accelBias[sensorIndex][2];
			calcData*=accelScale[sensorIndex][2];
			ICMSensorData[sensorIndex].Az=lowPassFilterF(calcData,&predata,0.05f);	

			ICMSensorData[sensorIndex].Gx=(float)(dataTemp.gx)/GYRO_Sensitivity;
			ICMSensorData[sensorIndex].Gx-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_X_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)]; 	
			ICMSensorData[sensorIndex].Gy=(float)(dataTemp.gy)/GYRO_Sensitivity;
			ICMSensorData[sensorIndex].Gy-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_Y_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)]; 
			ICMSensorData[sensorIndex].Gz=(float)(dataTemp.gz)/GYRO_Sensitivity;
			ICMSensorData[sensorIndex].Gz-=getInsSettings()->calibrateVals[CALIBRATE_GYRO_1_Z_BIAS_VAL_INS_SETTING_OBJSID+(sensorIndex*3)];
			ICMSensorData[sensorIndex].MpTemp=(dataTemp.temp/2.07)+25;

	}

	return ICMSensorData[sensorIndex]; */
}
void calculateAccelBias(uint8_t sensorIndex){
float lenX,lenY,lenZ;
	/*
	if(sensorIndex==IMU_CS){
		
		lenX=	getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_X_MAX_VAL_INS_SETTING_OBJSID]+getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_X_MIN_VAL_INS_SETTING_OBJSID];
		lenY=	getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_Y_MAX_VAL_INS_SETTING_OBJSID]+getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_Y_MIN_VAL_INS_SETTING_OBJSID];
		lenZ=	getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_Z_MAX_VAL_INS_SETTING_OBJSID]+getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_Z_MIN_VAL_INS_SETTING_OBJSID];
		
		accelBias[0][0]=lenX/2;
		accelBias[0][1]=lenY/2;
		accelBias[0][2]=lenZ/2;
		
		accelScale[0][0]=2.0f/(getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_X_MAX_VAL_INS_SETTING_OBJSID]-getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_X_MIN_VAL_INS_SETTING_OBJSID]);
		accelScale[0][1]=2.0f/(getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_Y_MAX_VAL_INS_SETTING_OBJSID]-getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_Y_MIN_VAL_INS_SETTING_OBJSID]);
		accelScale[0][2]=2.0f/(getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_Z_MAX_VAL_INS_SETTING_OBJSID]-getInsSettings()->calibrateVals[CALIBRATE_ACCEL_1_Z_MIN_VAL_INS_SETTING_OBJSID]);
		
	}
	#if (INS_SENSOR==INS_INTERNAL_THREE_SENSOR) 
	else if(sensorIndex==IMU_2_CS){
		
		lenX=	getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_X_MAX_VAL_INS_SETTING_OBJSID]+getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_X_MIN_VAL_INS_SETTING_OBJSID];
		lenY=	getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_Y_MAX_VAL_INS_SETTING_OBJSID]+getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_Y_MIN_VAL_INS_SETTING_OBJSID];
		lenZ=	getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_Z_MAX_VAL_INS_SETTING_OBJSID]+getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_Z_MIN_VAL_INS_SETTING_OBJSID];
		
		accelBias[1][0]=lenX/2;
		accelBias[1][1]=lenY/2;
		accelBias[1][2]=lenZ/2;
		
		accelScale[1][0]=2.0f/(getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_X_MAX_VAL_INS_SETTING_OBJSID]-getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_X_MIN_VAL_INS_SETTING_OBJSID]);
		accelScale[1][1]=2.0f/(getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_Y_MAX_VAL_INS_SETTING_OBJSID]-getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_Y_MIN_VAL_INS_SETTING_OBJSID]);
		accelScale[1][2]=2.0f/(getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_Z_MAX_VAL_INS_SETTING_OBJSID]-getInsSettings()->calibrateVals[CALIBRATE_ACCEL_2_Z_MIN_VAL_INS_SETTING_OBJSID]);
		
	}else if(sensorIndex==IMU_3_CS){
		
		lenX=	getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_X_MAX_VAL_INS_SETTING_OBJSID]+getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_X_MIN_VAL_INS_SETTING_OBJSID];
		lenY=	getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_Y_MAX_VAL_INS_SETTING_OBJSID]+getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_Y_MIN_VAL_INS_SETTING_OBJSID];
		lenZ=	getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_Z_MAX_VAL_INS_SETTING_OBJSID]+getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_Z_MIN_VAL_INS_SETTING_OBJSID];
		
		accelBias[2][0]=lenX/2;
		accelBias[2][1]=lenY/2;
		accelBias[2][2]=lenZ/2;
		
		accelScale[2][0]=2.0f/(getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_X_MAX_VAL_INS_SETTING_OBJSID]-getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_X_MIN_VAL_INS_SETTING_OBJSID]);
		accelScale[2][1]=2.0f/(getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_Y_MAX_VAL_INS_SETTING_OBJSID]-getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_Y_MIN_VAL_INS_SETTING_OBJSID]);
		accelScale[2][2]=2.0f/(getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_Z_MAX_VAL_INS_SETTING_OBJSID]-getInsSettings()->calibrateVals[CALIBRATE_ACCEL_3_Z_MIN_VAL_INS_SETTING_OBJSID]);
			
	}
	#endif*/
}
void sendCalibPrecentage(uint8_t SensorIndex,uint8_t val,uint8_t nutch){
	/*uint8_t source[16];
	HeaderDataTypeDef headerTemp;

	headerTemp.destination=GCS_DATA;
	headerTemp.source=INS_DATA;
	headerTemp.action=DATA_WRITE;
	headerTemp.uavCallSign=getLastUavCallSign();
	headerTemp.type=DATA_RESPOND;
	headerTemp.objId=SETTING_INS_OBJID;
	headerTemp.objSid=INS_GYRO_START_INS_SETTING_OBJSID;
	emptyTemp(source);
	source[3]=SensorIndex;
	source[4]=val;
	source[5]=nutch;
	createHeader(source,headerTemp);	
	feedLinkRespond(source);*/
}
IMUSensorDataTypeDef getAllImuSensor(uint8_t sensorIndex){

	if(!GyroCalibrateStatus)return ICMSensorData[sensorIndex];
	/*
	#if IMU_SENSOR_1_EN	
	if(sensorIndex==IMU_CS){ 
 
		return getAllImuSensors(sensorIndex);
		
	}
	#endif 
	
	#if IMU_SENSOR_2_EN	
	if(sensorIndex==IMU_2_CS)return getAllImuSensors(sensorIndex);
	#endif 
	
	#if IMU_SENSOR_3_EN	
	if(sensorIndex==IMU_3_CS)return getAllImuSensors(sensorIndex);
	#endif 
	
	#if IMU_SENSOR_4_EN	
	if(sensorIndex==IMU_4_CS)return getAllImuSensors(sensorIndex);
	#endif 
	
*/
	
	ddebug("\r\n All ICM Sensor Index Error");
	return  ICMSensorData[sensorIndex];
}
	
void calibGyro(uint8_t sensorIndex){
//	#define GYRO_SAMPLE_NUM 2000.0f
	//#define GYRO_CalibFailSens 0.8f
	/*double TempGyroX=0,TempGyroY=0,TempGyroZ=0,DataNum=0;
	IMUSensorDataTypeDef data;
	
	float GYRO_SAMPLE_NUM=0,GYRO_CalibFailSens;
	
	if(getInsSettings()->calibrateVals[INS_GYRO_CALIB_SAMPLE_NUM_INS_SETTING_OBJSID]==0){
		GYRO_SAMPLE_NUM=2000;
	}else GYRO_SAMPLE_NUM=getInsSettings()->calibrateVals[INS_GYRO_CALIB_SAMPLE_NUM_INS_SETTING_OBJSID];
	
	if(getInsSettings()->calibrateVals[INS_GYRO_CALIB_FAIL_SENSITIVITY_INS_SETTING_OBJSID]==0){
		GYRO_CalibFailSens=0.8f;
	}else GYRO_CalibFailSens=getInsSettings()->calibrateVals[INS_GYRO_CALIB_FAIL_SENSITIVITY_INS_SETTING_OBJSID];
 
	
	if(sensorIndex==IMU_CS){
		setInsCalibSettings(CALIBRATE_GYRO_1_X_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_1_Y_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_1_Z_BIAS_VAL_INS_SETTING_OBJSID,0);
	}else if(sensorIndex==IMU_2_CS){
		setInsCalibSettings(CALIBRATE_GYRO_2_X_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_2_Y_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_2_Z_BIAS_VAL_INS_SETTING_OBJSID,0);
	}else{
		setInsCalibSettings(CALIBRATE_GYRO_3_X_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_3_Y_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_3_Z_BIAS_VAL_INS_SETTING_OBJSID,0);
	}

	
	
	for(DataNum=0;DataNum<GYRO_SAMPLE_NUM;){
		data=getGyroSensors(sensorIndex);
		if(DataNum==0){
			TempGyroX=data.Gx;
			TempGyroY=data.Gy;
			TempGyroZ=data.Gz;	
			DataNum++;			
		}else if(
			(fabs((TempGyroX/DataNum)-data.Gx)<GYRO_CalibFailSens)&&
			(fabs((TempGyroY/DataNum)-data.Gy)<GYRO_CalibFailSens)&&
			(fabs((TempGyroZ/DataNum)-data.Gz)<GYRO_CalibFailSens)
			){
				TempGyroX+=data.Gx;
				TempGyroY+=data.Gy;
				TempGyroZ+=data.Gz;
				DataNum++;
				// ddebug("\r\n OK");
				if(((int)DataNum%10)==0){
				//	ddebug("\r\nSend To GCS %d",(int)((DataNum/GYRO_SAMPLE_NUM)*101));
				 	sendCalibPrecentage(sensorIndex,(int)((DataNum/GYRO_SAMPLE_NUM)*101),0);
				}
		}else{
			DataNum=0	;
			 sendCalibPrecentage(sensorIndex,0,1);
		//	ddebug("\r\n Nutch Detected!");
		//	ddebug("\r\ndataX: %3.2f  %3.2f  %3.2f  %f",DataNum,(TempGyroX/DataNum),data.Gx,fabs((TempGyroX/DataNum)-data.Gx));
		//ddebug(" dataY: %3.2f  %3.2f  %3.2f %f",DataNum,(TempGyroY/DataNum),data.Gy,fabs((TempGyroY/DataNum)-data.Gy));
		//ddebug(" dataZ: %3.2f  %3.2f  %3.2f %f",DataNum,(TempGyroZ/DataNum),data.Gz,fabs((TempGyroZ/DataNum)-data.Gz));

		}
	}
	sendCalibPrecentage(sensorIndex,100,0);
	
	TempGyroX/=DataNum;
	TempGyroY/=DataNum;
	TempGyroZ/=DataNum;
		
	//ddebug("\r\nGyro Bias X:%f  Y:%f  Z:%f",TempGyroX,TempGyroY,TempGyroZ);

	if(sensorIndex==IMU_CS){
		setInsCalibSettings(CALIBRATE_GYRO_1_X_BIAS_VAL_INS_SETTING_OBJSID,TempGyroX);
		setInsCalibSettings(CALIBRATE_GYRO_1_Y_BIAS_VAL_INS_SETTING_OBJSID,TempGyroY);
		setInsCalibSettings(CALIBRATE_GYRO_1_Z_BIAS_VAL_INS_SETTING_OBJSID,TempGyroZ);
	}else if(sensorIndex==IMU_2_CS){
		setInsCalibSettings(CALIBRATE_GYRO_2_X_BIAS_VAL_INS_SETTING_OBJSID,TempGyroX); 
		setInsCalibSettings(CALIBRATE_GYRO_2_Y_BIAS_VAL_INS_SETTING_OBJSID,TempGyroY);
		setInsCalibSettings(CALIBRATE_GYRO_2_Z_BIAS_VAL_INS_SETTING_OBJSID,TempGyroZ);
	}else{
		setInsCalibSettings(CALIBRATE_GYRO_3_X_BIAS_VAL_INS_SETTING_OBJSID,TempGyroX);
		setInsCalibSettings(CALIBRATE_GYRO_3_Y_BIAS_VAL_INS_SETTING_OBJSID,TempGyroY);
		setInsCalibSettings(CALIBRATE_GYRO_3_Z_BIAS_VAL_INS_SETTING_OBJSID,TempGyroZ);
	}

	

//	gyroCalRun=false;
}
static void calibGyro1(uint8_t sensorIndex){
//	#define GYRO_SAMPLE_NUM 2000.0f
	//#define GYRO_CalibFailSens 0.8f
	double TempGyroX=0,TempGyroY=0,TempGyroZ=0,DataNum=0;
	IMUSensorDataTypeDef data;
	
	double GYRO_SAMPLE_NUM=0,GYRO_CalibFailSens;
	
	
	if(getInsSettings()->calibrateVals[INS_GYRO_CALIB_SAMPLE_NUM_INS_SETTING_OBJSID]==0){
		GYRO_SAMPLE_NUM=2000;
	}else GYRO_SAMPLE_NUM=getInsSettings()->calibrateVals[INS_GYRO_CALIB_SAMPLE_NUM_INS_SETTING_OBJSID];
	
	if(getInsSettings()->calibrateVals[INS_GYRO_CALIB_FAIL_SENSITIVITY_INS_SETTING_OBJSID]==0){
		GYRO_CalibFailSens=0.8f;
	}else GYRO_CalibFailSens=getInsSettings()->calibrateVals[INS_GYRO_CALIB_FAIL_SENSITIVITY_INS_SETTING_OBJSID];
	
	
	
	if(sensorIndex==IMU_CS){
		setInsCalibSettings(CALIBRATE_GYRO_1_X_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_1_Y_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_1_Z_BIAS_VAL_INS_SETTING_OBJSID,0);
	}else if(sensorIndex==IMU_2_CS){
		setInsCalibSettings(CALIBRATE_GYRO_2_X_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_2_Y_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_2_Z_BIAS_VAL_INS_SETTING_OBJSID,0);
	}else{
		setInsCalibSettings(CALIBRATE_GYRO_3_X_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_3_Y_BIAS_VAL_INS_SETTING_OBJSID,0);
		setInsCalibSettings(CALIBRATE_GYRO_3_Z_BIAS_VAL_INS_SETTING_OBJSID,0);
	}

	uint32_t preTime=0;
	getMs(&preTime);
	for(DataNum=0;DataNum<GYRO_SAMPLE_NUM;){
	if(getDiffrencialTimeMs(preTime)<5) continue;
	getMs(&preTime);
		data=getGyroSensors(sensorIndex);
		//ddebug("\r\n Gx:%f  Gy:%f  Gz:%f",data.Gyro.axis.x,data.Gyro.axis.y,data.Gyro.axis.z);
		if(DataNum<=0){
			TempGyroX=data.Gx;
			TempGyroY=data.Gy;
			TempGyroZ=data.Gz;		
			DataNum++;			
		}else if(
			(fabs((TempGyroX/DataNum)-data.Gx)<GYRO_CalibFailSens)&&
			(fabs((TempGyroY/DataNum)-data.Gy)<GYRO_CalibFailSens)&&
			(fabs((TempGyroZ/DataNum)-data.Gz)<GYRO_CalibFailSens)
			){
				TempGyroX+=data.Gx;
				TempGyroY+=data.Gy;
				TempGyroZ+=data.Gz;
				DataNum++;
				// ddebug("\r\n OK");
				if(((int)DataNum%10)==0){
				//	ddebug("\r\nSend To GCS %d",(int)((DataNum/GYRO_SAMPLE_NUM)*101));
				 	sendCalibPrecentage(sensorIndex,(uint8_t)((DataNum/GYRO_SAMPLE_NUM)*101),0);
				}
		}else{
			DataNum=0	;
			 sendCalibPrecentage(sensorIndex,0,1);
		//	ddebug("\r\n Nutch Detected!");
		//	ddebug("\r\ndataX: %3.2f  %3.2f  %3.2f  %f",DataNum,(TempGyroX/DataNum),data.Gx,fabs((TempGyroX/DataNum)-data.Gx));
		ddebug(" dataY: %3.2f  %3.2f  %3.2f %f",DataNum,(TempGyroY/DataNum),data.Gy,fabs((TempGyroY/DataNum)-data.Gy));
		ddebug(" dataZ: %3.2f  %3.2f  %3.2f %f",DataNum,(TempGyroZ/DataNum),data.Gz,fabs((TempGyroZ/DataNum)-data.Gz));

		}
	}
	sendCalibPrecentage(sensorIndex,100,0);
	
	TempGyroX/=DataNum;
	TempGyroY/=DataNum;
	TempGyroZ/=DataNum;
		
	//ddebug("\r\nGyro Bias X:%f  Y:%f  Z:%f",TempGyroX,TempGyroY,TempGyroZ);


	if(sensorIndex==IMU_CS){
		setInsCalibSettings(CALIBRATE_GYRO_1_X_BIAS_VAL_INS_SETTING_OBJSID,TempGyroX);
		setInsCalibSettings(CALIBRATE_GYRO_1_Y_BIAS_VAL_INS_SETTING_OBJSID,TempGyroY);
		setInsCalibSettings(CALIBRATE_GYRO_1_Z_BIAS_VAL_INS_SETTING_OBJSID,TempGyroZ);
	}else if(sensorIndex==IMU_2_CS){
		setInsCalibSettings(CALIBRATE_GYRO_2_X_BIAS_VAL_INS_SETTING_OBJSID,TempGyroX); 
		setInsCalibSettings(CALIBRATE_GYRO_2_Y_BIAS_VAL_INS_SETTING_OBJSID,TempGyroY);
		setInsCalibSettings(CALIBRATE_GYRO_2_Z_BIAS_VAL_INS_SETTING_OBJSID,TempGyroZ);
	}else{
		setInsCalibSettings(CALIBRATE_GYRO_3_X_BIAS_VAL_INS_SETTING_OBJSID,TempGyroX);
		setInsCalibSettings(CALIBRATE_GYRO_3_Y_BIAS_VAL_INS_SETTING_OBJSID,TempGyroY);
		setInsCalibSettings(CALIBRATE_GYRO_3_Z_BIAS_VAL_INS_SETTING_OBJSID,TempGyroZ);
	}
	
*/
//	gyroCalRun=false;
}
 

void icmInitilize(uint8_t sensorIndex){
  uint8_t gyroRate=0,accelRate=0;
	#if((IMU_SENSOR_READ_RATE>13)&&(IMU_SENSOR_READ_RATE<=25)) 
		gyroRate=0x0A;//25Hz
		accelRate=0x0A;//25Hz 
	#elif((IMU_SENSOR_READ_RATE>25)&&(IMU_SENSOR_READ_RATE<=50))
		gyroRate=0x09;//50Hz
		accelRate=0x09;//50Hz
	#elif((IMU_SENSOR_READ_RATE>50)&&(IMU_SENSOR_READ_RATE<=100))
		gyroRate=0x08;//100Hz
		accelRate=0x08;//100Hz
	#elif((IMU_SENSOR_READ_RATE>100)&&(IMU_SENSOR_READ_RATE<=200))
		gyroRate=0x07;//200Hz
		accelRate=0x07;//200Hz
	#elif((IMU_SENSOR_READ_RATE>200)&&(IMU_SENSOR_READ_RATE<=1000))
		gyroRate=0x06;//1Khz
		accelRate=0x06;//1Khz
	//		gyroRate=0x05;//2Khz
	//	accelRate=0x05;//2Khz
	#elif((IMU_SENSOR_READ_RATE>1000)&&(IMU_SENSOR_READ_RATE<=2000)) 
		gyroRate=0x05;//2Khz
		accelRate=0x05;//2Khz
	#elif((IMU_SENSOR_READ_RATE>2000)&&(IMU_SENSOR_READ_RATE<=4000))
		gyroRate=0x04;//4Khz
		accelRate=0x04;//4Khz
	#elif((IMU_SENSOR_READ_RATE>4000)&&(IMU_SENSOR_READ_RATE<=8000))
		gyroRate=0x03;//8Khz
		accelRate=0x03;//8Khz
	#elif((IMU_SENSOR_READ_RATE>8000)&&(IMU_SENSOR_READ_RATE<=16000))
		gyroRate=0x02;//16Khz
		accelRate=0x02;//16Khz
	#elif((IMU_SENSOR_READ_RATE>16000)&&(IMU_SENSOR_READ_RATE<=32000))
		gyroRate=0x01;//32Khz
		accelRate=0x01;//32Khz
	#endif
	uint8_t i=0;
	uint8_t ICM_Init_Data[ICM_InitRegNum][2] = {
		
		//{0x00, ICM_BANK0_DEVICE_CONFIG	},		// SPI MODE = Mode3, DONT RESET 
		//{0x05, ICM_BANK0_DRIVE_CONFIG		},		// SPI_SLEW_RATE=2 ns ,I2C_SLEW_RATE=20-60ns
		//{0x00, ICM_BANK0_INT_CONFIG			},		// INT1_POLARITY,INT1_DRIVE_CIRCUIT, INT1_MODE,INT2_POLARITY, INT2_DRIVE_CIRCUIT, INT2_MODE
		{64, ICM_BANK0_FIFO_CONFIG		},			// FIFO_MODE=0x00: Bypass Mode  FIFO_MODE=0xC0: Stop On Full Mode   stream =64
		{0xE0, ICM_BANK0_INTF_CONFIG0}, 				// UI_SIFS_CFG  SENSOR_DATA_ENDIAN FIFO_COUNT_ENDIAN   FIFO_COUNT_REC=Count in record  FIFO_HOLD_LAST_DATA_EN=1 no invalid data //FIFO_HOLD_LAST_DATA_EN=0   invalid data=-32768
		{0x95, ICM_BANK0_INTF_CONFIG1}, 				//0x95 with osilator 0x91 no osilator// CLKSEL=01: Select PLL when available, else select RC oscillator ,RTC_MODE, ACCEL_LP_CLK_SEL 
		{0x0f, ICM_BANK0_PWR_MGMT0}, 						// TEMP ON ,IDLE=1,GYRO ON,ACCEL ON 
		{gyroRate, ICM_BANK0_GYRO_CONFIG0},					// GYRO_ODR=1khz, GYRO_FS_SEL=2000dps ODR(Output Data Rate) 0x06 for 1khz 0x03 for 8Khz  07 for 200Hz
		{accelRate, ICM_BANK0_ACCEL_CONFIG0},  	  	// ACCEL_ODR=1khz,ACCEL_FS_SEL=16g  0x06 for 1khz 0x03 for 8Khz  07 for 200Hz
		//{0x16, ICM_BANK0_GYRO_CONFIG1},   		// GYRO_DEC2_M2_ORD, GYRO_UI_FILT_ORD, TEMP_FILT_BW
		{0x00, ICM_BANK0_GYRO_ACCEL_CONFIG0}, // GYRO_UI_FILT_BW, ACCEL_UI_FILT_BW
		//{0x0D, ICM_BANK0_ACCEL_CONFIG1},     	// ACCEL_DEC2_M2_ORD,ACCEL_UI_FILT_ORD
		//{0x23, ICM_BANK0_TMST_CONFIG},     		// TMST_EN,TMST_FSYNC_EN,TMST_DELTA_EN,TMST_RES,TMST_TO_REGS_EN        
		//{ 0x82, ICM_BANK0_APEX_CONFIG0},  		// DMP_ODR,R2W_EN,TILT_ENABLE,PED_ENABLE,TAP_ENABLE,DMP_POWER_SAVE
		//{ 0x00, ICM_BANK0_SMD_CONFIG},  			// SMD_MODE,WOM_MODE,WOM_INT_MODE
		{0x07, ICM_BANK0_FIFO_CONFIG1},  			// FIFO_ACCEL_EN=1 FIFO_GYRO_EN=1  FIFO_TEMP_EN=1  FIFO_TMST_FSYNC_EN=0  FIFO_HIRES_EN=0  FIFO_WM_GT_TH=0   FIFO_RESUME_PARTIAL_RD=0
		//{ 0x00, ICM_BANK0_FIFO_CONFIG2},  		//
		//{ 0x00, ICM_BANK0_FIFO_CONFIG3},  		//
		{0x00, ICM_BANK0_FSYNC_CONFIG},  		//Disable FSYNC
		//{ 0x00, ICM_BANK0_INT_CONFIG0}, 			//FIFO_FULL_INT_CLEAR, FIFO_THS_INT_CLEAR,UI_DRDY_INT_CLEAR
		//{ 0x00, ICM_BANK0_INT_CONFIG1},  			//INT_ASYNC_RESET,INT_TDEASSERT_DISABLE,INT_TPULSE_DURATION
		//{ 0x00, ICM_BANK0_INT_SOURCE0},  			//
		//{ 0x00, ICM_BANK0_INT_SOURCE1}, 		  //
		//{ 0x00, ICM_BANK0_INT_SOURCE3},  			//
		//{ 0x00, ICM_BANK0_INT_SOURCE4},  			//
		//{ 0x00, ICM_BANK0_FIFO_LOST_PKT0},  	//
		//{ 0x00, ICM_BANK0_FIFO_LOST_PKT1},  	//
		//{ 0x00, ICM_BANK0_SELF_TEST_CONFIG},  //
		//{ 0x00, ICM_BANK0_WHO_AM_I}, 					//
		{0x01, ICM_BANK0_REG_BANK_SEL},  		//Go For Next BANK

		//Selects bandwidth for gyroscope notch filterSee section 5.1 for details
		//{ 0x80, ICM_BANK1_SENSOR_CONFIG0}, 		 //XA_DISABLE,...,ZG_DISABLE
		{0x03, ICM_BANK1_GYRO_CONFIG_STATIC2}, //GYRO_NF_DIS,GYRO_AAF_DIS
		//{ 63, ICM_BANK1_GYRO_CONFIG_STATIC3},//GYRO_AAF_DELT Controls bandwidth of the gyroscope anti-alias filter
		//{ 128, ICM_BANK1_GYRO_CONFIG_STATIC4},//GYRO_AAF_DELTSQR[7:0] Controls bandwidth of the gyroscope anti-alias filter
		//{ 63, ICM_BANK1_GYRO_CONFIG_STATIC5},// GYRO_AAF_DELTSQR[11:8],GYRO_AAF_BITSHIFT
		//{ 0x80, ICM_BANK1_GYRO_CONFIG_STATIC6},// GYRO_X_NF_COSWZ[7:0]  Used for gyroscope X-axis notch filter frequency selection
		//{ 0x80, ICM_BANK1_GYRO_CONFIG_STATIC7},// GYRO_Y_NF_COSWZ[7:0] Used for gyroscope Y-axis notch filter frequency selection
		//{ 0x80, ICM_BANK1_GYRO_CONFIG_STATIC8},// GYRO_Z_NF_COSWZ[7:0] Used for gyroscope Z-axis notch filter frequency selection
		//{ 0x80, ICM_BANK1_GYRO_CONFIG_STATIC9},// GYRO_X_NF_COSWZ[8],GYRO_Y_NF_COSWZ[8],GYRO_Z_NF_COSWZ[8],GYRO_X_NF_COSWZ_SEL[0],GYRO_Y_NF_COSWZ_SEL[0], GYRO_Z_NF_COSWZ_SEL[0]
		//{0, ICM_BANK1_GYRO_CONFIG_STATIC10},// GYRO_NF_BW_SEL

		{0x04, ICM_BANK1_INTF_CONFIG5},//  PIN9_FUNCTION=CLKIN  04 for osilator   06 no osilator

		{0x02, ICM_BANK0_REG_BANK_SEL},  //Go For Next BANK

		//accelerometer anti-alias filterSee section 5.2 for details
		//{ 0x01, ICM_BANK2_ACCEL_CONFIG_STATIC2},  //ACCEL_AAF_DIS,ACCEL_AAF_DELT
		//{ 0x40, ICM_BANK2_ACCEL_CONFIG_STATIC3},  //ACCEL_AAF_DELTSQR[7:0]
		//{ 0x62, ICM_BANK2_ACCEL_CONFIG_STATIC4},  //ACCEL_AAF_DELTSQR[11:8], ACCEL_AAF_BITSHIFT
		//	{ 0x02, ICM_BANK2_XA_ST_DATA},  //
		//{ 0x02, ICM_BANK2_YA_ST_DATA},  //
		//{ 0x02, ICM_BANK2_ZA_ST_DATA},  //

		{ 0x04, ICM_BANK0_REG_BANK_SEL},  //Go For Next BANK

		{ 0, ICM_BANK4_OFFSET_USER0},  // 
		{ 0, ICM_BANK4_OFFSET_USER1},  // 
		{ 0, ICM_BANK4_OFFSET_USER2},  //
		{ 0, ICM_BANK4_OFFSET_USER3},  //
		{ 0, ICM_BANK4_OFFSET_USER4},  // 
		{ 0, ICM_BANK4_OFFSET_USER5},  //
		{ 0, ICM_BANK4_OFFSET_USER6},  //
		{ 0, ICM_BANK4_OFFSET_USER7},  //  
		{ 0, ICM_BANK4_OFFSET_USER8},  // 
		 
		{ 0, ICM_BANK0_REG_BANK_SEL},  //Go For Next BANK 		 		
		
	};
		 

	for(i = 0; i < ICM_InitRegNum; i++) {
		ICM9250_SPIx_Write(sensorIndex,ICM_Init_Data[i][1], ICM_Init_Data[i][0]);
		delay(10);  // I2C must slow down the write speed, otherwise it won't work
	}
	
}
/*
void icmInitilize(uint8_t sensorIndex){
  uint8_t gyroRate=0,accelRate=0;
	if((IMU_SENSOR_READ_RATE>13)&&(IMU_SENSOR_READ_RATE<=25)){	
		gyroRate=0x0A;
		accelRate=0x0A;
	}else if((IMU_SENSOR_READ_RATE>25)&&(IMU_SENSOR_READ_RATE<=50)){
		gyroRate=0x09;
		accelRate=0x09;
	}else if((IMU_SENSOR_READ_RATE>50)&&(IMU_SENSOR_READ_RATE<=100)){
		gyroRate=0x08;
		accelRate=0x08;
	}else if((IMU_SENSOR_READ_RATE>100)&&(IMU_SENSOR_READ_RATE<=200)){
		gyroRate=0x07;
		accelRate=0x07;
	}else if((IMU_SENSOR_READ_RATE>200)&&(IMU_SENSOR_READ_RATE<=1000)){
		gyroRate=0x06;
		accelRate=0x06;
	}else if((IMU_SENSOR_READ_RATE>1000)&&(IMU_SENSOR_READ_RATE<=2000)){
		gyroRate=0x05;
		accelRate=0x05;
	}else if((IMU_SENSOR_READ_RATE>2000)&&(IMU_SENSOR_READ_RATE<=4000)){
		gyroRate=0x04;
		accelRate=0x04;
	}else if((IMU_SENSOR_READ_RATE>4000)&&(IMU_SENSOR_READ_RATE<=8000)){
		gyroRate=0x03;
		accelRate=0x03;
	} else if((IMU_SENSOR_READ_RATE>8000)&&(IMU_SENSOR_READ_RATE<=16000)){
		gyroRate=0x02;
		accelRate=0x02;
	} else if((IMU_SENSOR_READ_RATE>16000)&&(IMU_SENSOR_READ_RATE<=32000)){
		gyroRate=0x01;
		accelRate=0x01;
	} 
	uint8_t i=0;
	uint8_t ICM_Init_Data[ICM_InitRegNum][2] = {
		
		//{0x00, ICM_BANK0_DEVICE_CONFIG	},		// SPI MODE = Mode3, DONT RESET 
		//{0x05, ICM_BANK0_DRIVE_CONFIG		},		// SPI_SLEW_RATE=2 ns ,I2C_SLEW_RATE=20-60ns
		//{0x00, ICM_BANK0_INT_CONFIG			},		// INT1_POLARITY,INT1_DRIVE_CIRCUIT, INT1_MODE,INT2_POLARITY, INT2_DRIVE_CIRCUIT, INT2_MODE
		{64, ICM_BANK0_FIFO_CONFIG		},			// FIFO_MODE=0x00: Bypass Mode  FIFO_MODE=0xC0: Stop On Full Mode   stream =64
		{0xE0, ICM_BANK0_INTF_CONFIG0}, 				// UI_SIFS_CFG  SENSOR_DATA_ENDIAN FIFO_COUNT_ENDIAN   FIFO_COUNT_REC=Count in record  FIFO_HOLD_LAST_DATA_EN=1 no invalid data //FIFO_HOLD_LAST_DATA_EN=0   invalid data=-32768
		{0x95, ICM_BANK0_INTF_CONFIG1}, 				//0x95 with osilator 0x91 no osilator// CLKSEL=01: Select PLL when available, else select RC oscillator ,RTC_MODE, ACCEL_LP_CLK_SEL 
		{0x0f, ICM_BANK0_PWR_MGMT0}, 						// TEMP ON ,IDLE=1,GYRO ON,ACCEL ON 
		{6, ICM_BANK0_GYRO_CONFIG0},					// GYRO_ODR=1khz, GYRO_FS_SEL=2000dps ODR(Output Data Rate) 0x06 for 1khz 0x03 for 8Khz  07 for 200Hz
		{6, ICM_BANK0_ACCEL_CONFIG0},  	  	// ACCEL_ODR=1khz,ACCEL_FS_SEL=16g  0x06 for 1khz 0x03 for 8Khz  07 for 200Hz
		//{0x16, ICM_BANK0_GYRO_CONFIG1},   		// GYRO_DEC2_M2_ORD, GYRO_UI_FILT_ORD, TEMP_FILT_BW
		{0x00, ICM_BANK0_GYRO_ACCEL_CONFIG0}, // GYRO_UI_FILT_BW, ACCEL_UI_FILT_BW
		//{0x0D, ICM_BANK0_ACCEL_CONFIG1},     	// ACCEL_DEC2_M2_ORD,ACCEL_UI_FILT_ORD
		//{0x23, ICM_BANK0_TMST_CONFIG},     		// TMST_EN,TMST_FSYNC_EN,TMST_DELTA_EN,TMST_RES,TMST_TO_REGS_EN        
		//{ 0x82, ICM_BANK0_APEX_CONFIG0},  		// DMP_ODR,R2W_EN,TILT_ENABLE,PED_ENABLE,TAP_ENABLE,DMP_POWER_SAVE
		//{ 0x00, ICM_BANK0_SMD_CONFIG},  			// SMD_MODE,WOM_MODE,WOM_INT_MODE
		{0x07, ICM_BANK0_FIFO_CONFIG1},  			// FIFO_ACCEL_EN=1 FIFO_GYRO_EN=1  FIFO_TEMP_EN=1  FIFO_TMST_FSYNC_EN=0  FIFO_HIRES_EN=0  FIFO_WM_GT_TH=0   FIFO_RESUME_PARTIAL_RD=0
		//{ 0x00, ICM_BANK0_FIFO_CONFIG2},  		//
		//{ 0x00, ICM_BANK0_FIFO_CONFIG3},  		//
		{0x00, ICM_BANK0_FSYNC_CONFIG},  		//Disable FSYNC
		//{ 0x00, ICM_BANK0_INT_CONFIG0}, 			//FIFO_FULL_INT_CLEAR, FIFO_THS_INT_CLEAR,UI_DRDY_INT_CLEAR
		//{ 0x00, ICM_BANK0_INT_CONFIG1},  			//INT_ASYNC_RESET,INT_TDEASSERT_DISABLE,INT_TPULSE_DURATION
		//{ 0x00, ICM_BANK0_INT_SOURCE0},  			//
		//{ 0x00, ICM_BANK0_INT_SOURCE1}, 		  //
		//{ 0x00, ICM_BANK0_INT_SOURCE3},  			//
		//{ 0x00, ICM_BANK0_INT_SOURCE4},  			//
		//{ 0x00, ICM_BANK0_FIFO_LOST_PKT0},  	//
		//{ 0x00, ICM_BANK0_FIFO_LOST_PKT1},  	//
		//{ 0x00, ICM_BANK0_SELF_TEST_CONFIG},  //
		//{ 0x00, ICM_BANK0_WHO_AM_I}, 					//
		{0x01, ICM_BANK0_REG_BANK_SEL},  		//Go For Next BANK

		//Selects bandwidth for gyroscope notch filterSee section 5.1 for details
		//{ 0x80, ICM_BANK1_SENSOR_CONFIG0}, 		 //XA_DISABLE,...,ZG_DISABLE
		{0x03, ICM_BANK1_GYRO_CONFIG_STATIC2}, //GYRO_NF_DIS,GYRO_AAF_DIS
		//{ 63, ICM_BANK1_GYRO_CONFIG_STATIC3},//GYRO_AAF_DELT Controls bandwidth of the gyroscope anti-alias filter
		//{ 128, ICM_BANK1_GYRO_CONFIG_STATIC4},//GYRO_AAF_DELTSQR[7:0] Controls bandwidth of the gyroscope anti-alias filter
		//{ 63, ICM_BANK1_GYRO_CONFIG_STATIC5},// GYRO_AAF_DELTSQR[11:8],GYRO_AAF_BITSHIFT
		//{ 0x80, ICM_BANK1_GYRO_CONFIG_STATIC6},// GYRO_X_NF_COSWZ[7:0]  Used for gyroscope X-axis notch filter frequency selection
		//{ 0x80, ICM_BANK1_GYRO_CONFIG_STATIC7},// GYRO_Y_NF_COSWZ[7:0] Used for gyroscope Y-axis notch filter frequency selection
		//{ 0x80, ICM_BANK1_GYRO_CONFIG_STATIC8},// GYRO_Z_NF_COSWZ[7:0] Used for gyroscope Z-axis notch filter frequency selection
		//{ 0x80, ICM_BANK1_GYRO_CONFIG_STATIC9},// GYRO_X_NF_COSWZ[8],GYRO_Y_NF_COSWZ[8],GYRO_Z_NF_COSWZ[8],GYRO_X_NF_COSWZ_SEL[0],GYRO_Y_NF_COSWZ_SEL[0], GYRO_Z_NF_COSWZ_SEL[0]
		//{0, ICM_BANK1_GYRO_CONFIG_STATIC10},// GYRO_NF_BW_SEL

		{0x04, ICM_BANK1_INTF_CONFIG5},//  PIN9_FUNCTION=CLKIN  04 for osilator   06 no osilator

		{0x02, ICM_BANK0_REG_BANK_SEL},  //Go For Next BANK

		//accelerometer anti-alias filterSee section 5.2 for details
		//{ 0x01, ICM_BANK2_ACCEL_CONFIG_STATIC2},  //ACCEL_AAF_DIS,ACCEL_AAF_DELT
		//{ 0x40, ICM_BANK2_ACCEL_CONFIG_STATIC3},  //ACCEL_AAF_DELTSQR[7:0]
		//{ 0x62, ICM_BANK2_ACCEL_CONFIG_STATIC4},  //ACCEL_AAF_DELTSQR[11:8], ACCEL_AAF_BITSHIFT
		//	{ 0x02, ICM_BANK2_XA_ST_DATA},  //
		//{ 0x02, ICM_BANK2_YA_ST_DATA},  //
		//{ 0x02, ICM_BANK2_ZA_ST_DATA},  //

		{ 0x04, ICM_BANK0_REG_BANK_SEL},  //Go For Next BANK

		{ 0, ICM_BANK4_OFFSET_USER0},  // 
		{ 0, ICM_BANK4_OFFSET_USER1},  // 
		{ 0, ICM_BANK4_OFFSET_USER2},  //
		{ 0, ICM_BANK4_OFFSET_USER3},  //
		{ 0, ICM_BANK4_OFFSET_USER4},  // 
		{ 0, ICM_BANK4_OFFSET_USER5},  //
		{ 0, ICM_BANK4_OFFSET_USER6},  //
		{ 0, ICM_BANK4_OFFSET_USER7},  //  
		{ 0, ICM_BANK4_OFFSET_USER8},  // 
		 
		{ 0, ICM_BANK0_REG_BANK_SEL},  //Go For Next BANK 		 		
		
	};
		 

	for(i = 0; i < ICM_InitRegNum; i++) {
		ICM9250_SPIx_Write(sensorIndex,ICM_Init_Data[i][1], ICM_Init_Data[i][0]);
		delay(10);  // I2C must slow down the write speed, otherwise it won't work
	}
	
}*/
void reinitilizeICM(uint8_t sensorIndex){
	
	//	if(!isIcmAlive(sensorIndex)){	
		//	resetIcm(sensorIndex);
			//delay(500);
			icmInitilize(sensorIndex);
	//	}

}
bool runGyroCalibrate(void){
	if(!GyroCalibrateStatus)return false;
	runGyroCalibrateStatus=true;
	return true;
}
void checkForRunCalibrate(void){
	if(!runGyroCalibrateStatus)return;
	if(!GyroCalibrateStatus)return;
	GyroCalibrateStatus=false;

	ddebug("\r\n Calibrate Gyro 1");
	calibGyro(IMU_CS);

	ddebug("\r\n Calibrate Gyro Compelete");
	GyroCalibrateStatus=true;
	runGyroCalibrateStatus=false;
}
bool reinitialize(uint8_t sensorId){
	
	if(!isIcmAlive(sensorId)){	
		ddebug("\r\n ICM 1 is Dead!");
		return false;
	}
	resetIcm(sensorId);
	delay(20);
	icmInitilize(sensorId);
	return true;
}
bool imuSensorInit(void){

 
	if(!isIcmAlive(IMU_CS)){	
		ddebug("\r\n ICM  is Dead!");
		return false;
	}
	ddebug("\r\n ICM  is Alive!");
	resetIcm(IMU_CS);
	delay(20);
	icmInitilize(IMU_CS);
	//ddebug("\r\nGo For Calibrating Gyro1");
	calculateAccelBias(IMU_CS);
	//calibGyro(IMU_CS);
	

 
	ddebug("\r\n IMU INIT FINISH");
	GyroCalibrateStatus=true;
	return true;
}




