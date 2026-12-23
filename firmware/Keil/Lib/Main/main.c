#include "main.h"


#include "fsl_edma.h"
#include "fsl_dmamux.h"




	 float volts = 0.0;
	 
	 float getVolt(){
		 return volts;
		 
	 }
//***************************************************VARIABLES******************************************
osThreadId_t threadIDs[11];
const double expectedRate[MaxRateIndex][2]={
	{1,1},																//Main_THREAD
	{ENGINE_PID_RATE,1},									//ENGINE_PID_ROUTIN_THREAD
	{ENGINE_ROUTIN_RATE,1},								//ENGINE_ROUTIN_THREAD
	{SYNC_RATE,1},												//SYNC_THREAD
	{DATA_RATE,1},												//DATA_THREAD
 
};
	

  //******************************************************OS Threads********************************************
/*static const osThreadAttr_t enginePidRoutinThreadAttr= {
	.name="enginePidRoutinThreadAttr",
	.priority = osPriorityAboveNormal1,

};
__NO_RETURN static void enginePidRoutinThread (void *argument) {
  (void)argument;

  for (;;) {
	 	enginePidRoutin(); 
		//updateRate(ENGINE_PID_ROUTIN_THREAD);
		osThreadYield();// suspend thread
		osDelay(OS_TICK_FREQ/ENGINE_PID_RATE);
	}
}
 


static const osThreadAttr_t engineRoutinThreadAttr= {
	.name="engineRoutinThreadAttr",
	.priority = osPriorityAboveNormal,

};
__NO_RETURN static void engineRoutinThread (void *argument) {
  (void)argument;

  for (;;) { 
	 	engineRoutin();  
	//	updateRate(ENGINE_ROUTIN_THREAD);
		osThreadYield();// suspend thread
		osDelay(OS_TICK_FREQ/ENGINE_ROUTIN_RATE);
	}
}
 

  */


static const osThreadAttr_t syncDataSettingsThreadAttr= {
	.name="syncDataSettingsThreadAttr",
	.priority = osPriorityNormal7,

};
 
__NO_RETURN static void syncDataSettingsThread (void *argument) {
  (void)argument;

  for (;;) { 
		
		//syncRoutin(); 
 
		updateOutputVoltage();
		updateInputVoltage();
		
		updateRate(SYNC_THREAD);
		osThreadYield();
		osDelay(OS_TICK_FREQ/1500);
	}
}
 

  

/*

static const osThreadAttr_t dataThreadAttr= {
	.name="dataThreadAttr",
	.priority = osPriorityNormal7,

};
__NO_RETURN static void dataThread (void *argument) {
  (void)argument;

  for (;;) { 
	 	dataRoutin();  
		//updateRate(DATA_THREAD);
		osThreadYield();// suspend thread
		osDelay(OS_TICK_FREQ/DATA_RATE);
	}
}
*/
static const osThreadAttr_t dcToDcThreadAttr= {
	.name="dcToDcThreadAttr",
	.priority = osPriorityHigh,

};
__NO_RETURN static void dcToDcThread (void *argument) {
  (void)argument;

  for (;;) {
		//safetyControlRoutin();		
	 	dcTodcRoutin();   
		// updateRate(DCDC_THREAD);
		//osThreadYield();// suspend thread
		//osDelay(OS_TICK_FREQ);
		//osDelay(OS_TICK_FREQ/BLDC_RATE);
			osDelay(OS_TICK_FREQ/DC_DC_OUTPUT_VOLTAGE_LOOP_RATE);
	}
} 
 
  
static const osThreadAttr_t bldcThreadAttr= {
	.name="bldcThreadAttr",
	.priority = osPriorityHigh,

};
__NO_RETURN static void bldcThread (void *argument) {
  (void)argument;

  for (;;) {   
		bldcRoutin();
		 updateRate(BLDC_THREAD);
		osDelay(OS_TICK_FREQ/(200));
	}
} 
 
#include "fsl_gpio.h"
//#include "fsl_iomuxc.h"


uint8_t adcValTemp=0;
extern void printPwm(void);
//******************************************************MAIN********************************************
__NO_RETURN static void app_main (void *argument) {
  (void)argument;
   float amps = 0.0;
  float watts = 0.0;
	  for (;;) {
				 
 
		//	printBldcValues();
			uint16_t temp=adcGetValueByChannelIndex(CONTROL_BY_VOLTAGE_ADC_INDEX)*65;
 
 
			
			#if SEP_BLDC_EN
			requestSeparatorRpm(temp);
			#endif
			
			#if FOP_BLDC_EN
			requestFopRpm(temp);
			#endif
			
			
			#if STARTER_BLDC_EN
			requestStarterRpm(temp);
			#endif
			//
			//ddebug("\r\nADC:%d",temp);

			printDcToDc();
			
			
		 
		readInstantaneous(&getJetcuSensor()->outPutVoltACS, &getJetcuSensor()->outPutAmps, &getJetcuSensor()->outPutWatts); // Read the instantaneous voltage, current and power
		//ddebug("\r\nOutput Voltage: %f  Input Voltage: %f ",getOutputVoltage(),getInputVoltage());
	
	
	//	ddebug("\r\nACS Volts: %f Amps: %f Watts: %f",getJetcuSensor()->outPutVoltACS,amps,watts);
	//ddebug("\r\n Volt: %f",getJetcuSensor()->outPutVolt);
//printDcToDc();
	
	
			revStatusLed();
 
			calculateRates();
			calculateCpuLoad();
			calculateThreadRamLoad();
			osDelay(OS_TICK_FREQ/10);
		
 
 
	}
}

int main (void) {
	 
	SystemCoreClockUpdate();
 
	initializeHardware();   
	
	//adcInitHardware(1,6);
	/*adcInitHardware(1,6);

	adcInitHardware(1,0);//ZC_B
	adcInitHardware(1,1);//ZC_C
	adcInitHardware(1,2);//ZC_A
	*/
	
	ddebug(
		"\r\n****Welcome To Jetcu V1.0 Project ****\
		\r\n**** START DATE 19/06/2024 ****\
		\r\n****By Mohammad Dadkhah ****\
	\r\nMain Clock Is: CPU:%d  PCLK:%d! Usb1Pll:%d!\r\n",	
		SystemCoreClock,CLOCK_GetFreq(kCLOCK_IpgClk),CLOCK_GetFreq(kCLOCK_Usb1PllClk) 
	); 
 
	//	setDcDc10VEnStatus(false);

	//	syncInit();
	
 

	// *************************SYNC THREAD************************* 		
	threadIDs[SYNC_THREAD] = osThreadNew(syncDataSettingsThread, NULL, &syncDataSettingsThreadAttr);
	if (threadIDs[SYNC_THREAD] == NULL) {
		ddebug("\r\n SYNC Thread ERROR: Cannot Be Created!");
		return(-1);
	}	 
	 
	
	/*
	// *************************ENGINE PID Routin THREAD************************* 		
	threadIDs[ENGINE_PID_ROUTIN_THREAD] = osThreadNew(enginePidRoutinThread, NULL, &enginePidRoutinThreadAttr);
	if (threadIDs[ENGINE_PID_ROUTIN_THREAD] == NULL) {
		ddebug("\r\n Engine PID Routin  Thread ERROR: Cannot Be Created!");
		return(-1);
	}
	
	// *************************Engine Routin THREAD************************* 		
	threadIDs[ENGINE_ROUTIN_THREAD] = osThreadNew(engineRoutinThread, NULL, &engineRoutinThreadAttr);
  if (threadIDs[ENGINE_ROUTIN_THREAD] == NULL) {
		ddebug("\r\n Engine Routin Thread ERROR: Cannot Be Created!");
    return(-1);
  }
		

		// *************************DATA THREAD************************* 		
	 threadIDs[DATA_THREAD] = osThreadNew(dataThread, NULL, &dataThreadAttr);
  if (threadIDs[DATA_THREAD] == NULL) {
		ddebug("\r\n DATA Thread ERROR: Cannot Be Created!");
    return(-1);
  }	
	*/
	
	// *************************DC TO DC THREAD************************* 		
	threadIDs[DCDC_THREAD] = osThreadNew(dcToDcThread, NULL, &dcToDcThreadAttr);
  if (threadIDs[DCDC_THREAD] == NULL) {
		ddebug("\r\n DcToDc Thread ERROR: Cannot Be Created!");
    return(-1);
  }	

	// *************************BLDC THREAD************************* 		
	/*threadIDs[BLDC_THREAD] = osThreadNew(bldcThread, NULL, &bldcThreadAttr);
  if (threadIDs[BLDC_THREAD] == NULL) {
		ddebug("\r\n Bldc Thread ERROR: Cannot Be Created!");
    return(-1);
  }	
*/

 

	ddebug("\r\n Starting OS");
	ddebug("\r\n osKernelInitialize Status: %d",osKernelInitialize()); 
	ddebug("\r\n osThreadNew Status: %d",threadIDs[MAIN_THREAD]=osThreadNew(app_main, NULL, NULL));
	ddebug("\r\n osKernelStart Status: %d",osKernelStart()); 
  for (;;) {}
}
