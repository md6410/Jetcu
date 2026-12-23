
#include "main.h"
#define RSENSE 5 //mili ohm
 
ALGORITHM_VARIABLES_REGISTER_MCT_Typedef algoVariable={
	
	
};

// ISD_CONFIG
ISD_CONFIG_REGISTER_MCT mctFoc_ISD_Config = {
    .RESERVED = 0,               // Reserved bit
    .MTR_STARTUP = 1,            // Motor start-up method
                                  // 0h = Align
                                  // 1h = Double Align
                                  // 2h = IPD
                                  // 3h = Slow first cycle
	
    .RESYNC_MIN_THRESHOLD = 0,   // Minimum phase BEMF below which the motor is coasted instead of resync
                                  // 0h = MIN_DUTY * DC_BUS_VOLTAGE
                                  // 1h = 300 mV
                                  // 2h = 400 mV
                                  // 3h = 500 mV
                                  // 4h = 600 mV
                                  // 5h = 800 mV
                                  // 6h = 1000 mV
                                  // 7h = 1250 mV
	
    .STARTUP_BRK_TIME = 4,       // Brake time when motor is stationary
                                  // 0h = 1 ms
                                  // 1h = 10 ms
                                  // 2h = 25 ms
                                  // 3h = 50 ms
                                  // 4h = 100 ms
                                  // 5h = 250 ms
                                  // 6h = 500 ms
                                  // 7h = 1000 ms
																	
    .HIZ_TIME = 6,               // Hi-Z time during MSS
                                  // 0h = 10 ms
                                  // 1h = 50 ms
                                  // 2h = 100 ms
                                  // 3h = 200 ms
                                  // 4h = 300 ms
                                  // 5h = 400 ms
                                  // 6h = 500 ms
                                  // 7h = 750 ms
                                  // 8h = 1 s
                                  // 9h = 2 s
                                  // Ah = 3 s
                                  // Bh = 4 s
                                  // Ch = 5 s
                                  // Dh = 7.5 s
                                  // Eh = 10 s
                                  // Fh = 15 s
																	
    .BRK_TIME = 2,               // Brake time during MSS
                                  // 0h = 10 ms
                                  // 1h = 50 ms
                                  // 2h = 100 ms
                                  // 3h = 200 ms
                                  // 4h = 300 ms
                                  // 5h = 400 ms
                                  // 6h = 500 ms
                                  // 7h = 750 ms
                                  // 8h = 1 s
                                  // 9h = 2 s
                                  // Ah = 3 s
                                  // Bh = 4 s
                                  // Ch = 5 s
                                  // Dh = 7.5 s
                                  // Eh = 10 s
                                  // Fh = 15 s
																	
    .RESERVED1 = 0,              // Reserved bit
		
    .BRK_MODE = 0,               // Brake mode
                                  // 0h = All three low-side FETs turned ON
                                  // 1h = All three high-side FETs turned ON
																	
    .STAT_DETECT_THR = 0x5,        // Stationary BEMF detect threshold, phase voltage scaled based on DYN_VOLT_SCALING_EN
                                  // 0h = 5 mV
                                  // 1h = 10 mV
                                  // 2h = 15 mV
                                  // 3h = 20 mV
                                  // 4h = 25 mV
                                  // 5h = 30 mV
                                  // 6h = 50 mV
                                  // 7h = 100 mV
																	
    .STAT_BRK_EN = 1,            // Enable or disable brake during stationary
                                  // 0h = Disable
                                  // 1h = Enable
																	
    .RESYNC_EN = 1,              // Resynchronization Enable
                                  // 0h = Disable
                                  // 1h = Enable
																	
    .RVS_DR_EN = 1,              // Reverse Drive Enable
                                  // 0h = Disable
                                  // 1h = Enable
																	
    .HIZ_EN = 1,                 // Hi-Z enable during MSS
                                  // 0h = Disable
                                  // 1h = Enable
																	
    .BRAKE_EN = 1,               // Brake enable during MSS
                                  // 0h = Disable
                                  // 1h = Enable
																	
    .ISD_EN = 1,                 // ISD Enable
                                  // 0h = Disable
                                  // 1h = Enable
																	
    .PARITY = 0                  // Parity bit
};
  
// Initialize the MOTOR_STARTUP1_REGISTER_MCT structure
MOTOR_STARTUP1_REGISTER_MCT mctMotorStartup1 = {
	
    .SLOW_FIRST_CYC_FREQ = 0x0,     // Frequency of first cycle
																		//0h = 0.05 Hz
																		//1h = 0.1 Hz
																		//2h = 0.25 Hz
																		//3h = 0.5 Hz
																		//4h = 1 Hz
																		//5h = 2 Hz
																		//6h = 3 Hz
																		//7h = 5 Hz
																		//8h = 10 Hz
																		//9h = 15 Hz
																		//Bh = 25 Hz
																		//Ch = 50 Hz
																		//Dh = 100 Hz
																		//Eh = 150 Hz
																		//Fh = 200 Hz
 
    .IPD_REPEAT = 0x3,               // Number of times IPD is executed:
                                    // 0h = 1 time
                                    // 1h = Average of 2 times
                                    // 2h = Average of 3 times
                                    // 3h = Average of 4 times
																		
    .IPD_ADV_ANGLE = 0x2,            // IPD advance angle:
                                    // 0h = 0°
                                    // 1h = 30°
                                    // 2h = 60°
                                    // 3h = 90°
																		
    .IPD_CURR_THR = 0x5,             // IPD current threshold (A) = (IPD_CURR_THR - Offset) / (CSA_GAIN * RSENSE).
                                    // Offset = 0.075V for VREF_SEL = UNI DIRECTIONAL CSA (Values roll over after 1Bh).
                                    // Offset = 0V for VREF_SEL = BI-DIRECTIONAL CSA (Values roll over after 0Fh).
                                    // 0h = 0.0 V
                                    // 1h = 0.1 V
                                    // 2h = 0.2 V
                                    // 3h = 0.3 V
                                    // 4h = 0.4 V
                                    // 5h = 0.5 V
                                    // 6h = 0.6 V
                                    // 7h = 0.7 V
                                    // 8h = 0.8 V
                                    // 9h = 0.9 V
                                    // Ah = 1.0 V
                                    // Bh = 1.1 V
                                    // Ch = 1.2 V
                                    // Dh = 1.3 V
                                    // Eh = 1.4 V
                                    // Fh = 1.5 V
                                    // 10h = 1.6 V
                                    // 11h = 1.7 V
                                    // 12h = 1.8 V
                                    // 13h = 1.9 V
                                    // 14h = 2.0 V
                                    // 15h = 2.1 V
                                    // 16h = 2.2 V
                                    // 17h = 2.3 V
                                    // 18h = 2.4 V
                                    // 19h = 2.5 V
                                    // 1Ah = N/A
                                    // 1Bh = N/A
																		
    .IPD_CLK_FREQ = 0x3,             // IPD clock frequency:
                                    // 0h = 50 Hz
                                    // 1h = 100 Hz
                                    // 2h = 250 Hz
                                    // 3h = 500 Hz
                                    // 4h = 1000 Hz
                                    // 5h = 2000 Hz
                                    // 6h = 5000 Hz
                                    // 7h = 10000 Hz
																		
    .ALIGN_DUTY = 0x0,               // Duty cycle limit during align:
                                    // 0h = 10 %
                                    // 1h = 25 %
                                    // 2h = 50 %
                                    // 3h = 100 %
																		
    .ALIGN_CURR_THR = 0xA,           // Align or slow first cycle current limit (% of BASE_CURRENT):
                                    // 0h = 5%
                                    // 1h = 10%
                                    // 2h = 15%
                                    // 3h = 20%
                                    // 4h = 25%
                                    // 5h = 30%
                                    // 6h = 40%
                                    // 7h = 50%
                                    // 8h = 60%
                                    // 9h = 65%
                                    // Ah = 70%
                                    // Bh = 75%
                                    // Ch = 80%
                                    // Dh = 85%
                                    // Eh = 90%
                                    // Fh = 95%
																		
    .ALIGN_TIME = 0x9,               // Align time:
                                    // 0h = 10 ms
                                    // 1h = 50 ms
                                    // 2h = 100 ms
                                    // 3h = 200 ms
                                    // 4h = 300 ms
                                    // 5h = 400 ms
                                    // 6h = 500 ms
                                    // 7h = 750 ms
                                    // 8h = 1 s
                                    // 9h = 1.5 s
                                    // Ah = 2 s
                                    // Bh = 3 s
                                    // Ch = 4 s
                                    // Dh = 5 s
                                    // Eh = 7.5 s
                                    // Fh = 10 s
																		
    .ALIGN_RAMP_RATE = 0x1,          // Align voltage ramp rate:
                                    // 0h = 0.1 V/s
                                    // 1h = 0.2 V/s
                                    // 2h = 0.5 V/s
                                    // 3h = 1 V/s
                                    // 4h = 2.5 V/s
                                    // 5h = 5 V/s
                                    // 6h = 7.5 V/s
                                    // 7h = 10 V/s
                                    // 8h = 25 V/s
                                    // 9h = 50 V/s
                                    // Ah = 75 V/s
                                    // Bh = 100 V/s
                                    // Ch = 250 V/s
                                    // Dh = 500 V/s
                                    // Eh = 750 V/s
                                    // Fh = 1000 V/s
																		
    .PARITY = 0                    // Parity bit:
                                    // 0h = No parity
                                    // 1h = Parity enabled
};




// Initialize the MOTOR_STARTUP2_REGISTER_MCT structure
MOTOR_STARTUP2_REGISTER_MCT mctMotorStartup2 = {
   
	.OL_HANDOFF_CYCLES = 0x1,        // Open loop handoff cycles:
                                    // 0h = 3 cycles
                                    // 1h = 6 cycles
                                    // 2h = 12 cycles
                                    // 3h = 24 cycles
	
    .MIN_DUTY = 0x1,                 // Min operational duty cycle:
                                    // 0h = 0%
                                    // 1h = 1.5%
                                    // 2h = 2.5%
                                    // 3h = 3%
                                    // 4h = 4%
                                    // 5h = 5%
                                    // 6h = 6%
                                    // 7h = 7%
                                    // 8h = 8%
                                    // 9h = 9%
                                    // Ah = 10%
                                    // Bh = 12%
                                    // Ch = 15%
                                    // Dh = 17.5%
                                    // Eh = 20%
                                    // Fh = 25%
																		
    .FIRST_CYCLE_FREQ_SEL = 0,     // First cycle frequency during the Open Loop:
                                    // 0h = Defined by SLOW_FIRST_CYC_FREQ
                                    // 1h = 0 Hz
																		
    .AUTO_HANDOFF = 0x1,             // Auto handoff enable:
                                    // 0h = Disable Auto Handoff (use OPN_CL_HANDOFF_THR)
                                    // 1h = Enable Auto Handoff
																		
    .OPN_CL_HANDOFF_THR = 0x12,       // Open to closed loop handoff threshold:
                                    // 0h = 1 Hz
                                    // 1h = 4 Hz
                                    // 2h = 8 Hz
                                    // 3h = 12 Hz
                                    // 4h = 16 Hz
                                    // 5h = 20 Hz
                                    // 6h = 24 Hz
                                    // 7h = 28 Hz
                                    // 8h = 32 Hz
                                    // 9h = 36 Hz
                                    // Ah = 40 Hz
                                    // Bh = 45 Hz
                                    // Ch = 50 Hz
                                    // Dh = 55 Hz
                                    // Eh = 60 Hz
                                    // Fh = 65 Hz
                                    // 10h = 70 Hz
                                    // 11h = 75 Hz
                                    // 12h = 80 Hz
                                    // 13h = 85 Hz
                                    // 14h = 90 Hz
                                    // 15h = 100 Hz
                                    // 16h = 150 Hz
                                    // 17h = 200 Hz
                                    // 18h = 250 Hz
                                    // 19h = 300 Hz
                                    // 1Ah = 350 Hz
                                    // 1Bh = 400 Hz
                                    // 1Ch = 450 Hz
                                    // 1Dh = 500 Hz
                                    // 1Eh = 550 Hz
                                    // 1Fh = 600 Hz
																		
    .OL_ACC_A2 =0x7,               // Open loop acceleration A2:
                                    // 0h = 0.005 Hz/s²
                                    // 1h = 0.01 Hz/s²
                                    // 2h = 0.025 Hz/s²
                                    // 3h = 0.05 Hz/s²
                                    // 4h = 0.1 Hz/s²
                                    // 5h = 0.25 Hz/s²
                                    // 6h = 0.5 Hz/s²
                                    // 7h = 1 Hz/s²
                                    // 8h = 2.5 Hz/s²
                                    // 9h = 5 Hz/s²
                                    // Ah = 7.5 Hz/s²
                                    // Bh = 10 Hz/s²
                                    // Ch = 12.5 Hz/s²
                                    // Dh = 15 Hz/s²
                                    // Eh = 20 Hz/s²
                                    // Fh = 30 Hz/s²
                                    // 10h = 40 Hz/s²
                                    // 11h = 50 Hz/s²
                                    // 12h = 60 Hz/s²
                                    // 13h = 75 Hz/s²
                                    // 14h = 100 Hz/s²
                                    // 15h = 125 Hz/s²
                                    // 16h = 150 Hz/s²
                                    // 17h = 175 Hz/s²
                                    // 18h = 200 Hz/s²
                                    // 19h = 250 Hz/s²
                                    // 1Ah = 300 Hz/s²
                                    // 1Bh = 400 Hz/s²
                                    // 1Ch = 500 Hz/s²
                                    // 1Dh = 750 Hz/s²
                                    // 1Eh = 1000 Hz/s²
                                    // 1Fh = No Limit (32767 Hz/s²)
																		
    .OL_ACC_A1 = 0x7,               // Open loop acceleration A1:
                                    // 0h = 0.005 Hz/s
                                    // 1h = 0.01 Hz/s
                                    // 2h = 0.025 Hz/s
                                    // 3h = 0.05 Hz/s
                                    // 4h = 0.1 Hz/s
                                    // 5h = 0.25 Hz/s
                                    // 6h = 0.5 Hz/s
                                    // 7h = 1 Hz/s
                                    // 8h = 2.5 Hz/s
                                    // 9h = 5 Hz/s
                                    // Ah = 7.5 Hz/s
                                    // Bh = 10 Hz/s
                                    // Ch = 12.5 Hz/s
                                    // Dh = 15 Hz/s
                                    // Eh = 20 Hz/s
                                    // Fh = 30 Hz/s
                                    // 10h = 40 Hz/s
                                    // 11h = 50 Hz/s
                                    // 12h = 60 Hz/s
                                    // 13h = 75 Hz/s
                                    // 14h = 100 Hz/s
                                    // 15h = 125 Hz/s
                                    // 16h = 150 Hz/s
                                    // 17h = 175 Hz/s
                                    // 18h = 200 Hz/s
                                    // 19h = 250 Hz/s
                                    // 1Ah = 300 Hz/s
                                    // 1Bh = 400 Hz/s
                                    // 1Ch = 500 Hz/s
                                    // 1Dh = 750 Hz/s
                                    // 1Eh = 1000 Hz/s
                                    // 1Fh = No Limit (32767 Hz/s)
																		
																		
    .OL_ILIMIT = 0x14,               // Open Loop current threshold:
                                    // OL current threshold (A) = (OL_CURR_THR - Offset) / (CSA_GAIN * RSENSE).
                                    // Offset = 0.075V for VREF_SEL = UNI DIRECTIONAL CSA (Values roll over after 1Bh).
                                    // Offset = 0V for VREF_SEL = BI-DIRECTIONAL CSA (Values roll over after 0Fh).
                                    // 0h = 0.0 V
                                    // 1h = 0.1 V
                                    // 2h = 0.2 V
                                    // 3h = 0.3 V
                                    // 4h = 0.4 V
                                    // 5h = 0.5 V
                                    // 6h = 0.6 V
                                    // 7h = 0.7 V
                                    // 8h = 0.8 V
                                    // 9h = 0.9 V
                                    // Ah = 1.0 V
                                    // Bh = 1.1 V
                                    // Ch = 1.2 V
                                    // Dh = 1.3 V
                                    // Eh = 1.4 V
                                    // Fh = 1.5 V
                                    // 10h = 1.6 V
                                    // 11h = 1.7 V
                                    // 12h = 1.8 V
                                    // 13h = 1.9 V
                                    // 14h = 2.0 V
                                    // 15h = 2.1 V
                                    // 16h = 2.2 V
                                    // 17h = 2.3 V
                                    // 18h = 2.4 V
                                    // 19h = 2.5 V
                                    // 1Ah = 2.6 V
                                    // 1Bh = N/A
                                    // 1Ch = N/A
                                    // 1Dh = N/A
                                    // 1Eh = N/A
                                    // 1Fh = N/A
																		
    .OL_DUTY = 0x1,                 // Duty cycle limit during open loop:
                                    // 0h = 10%
                                    // 1h = 15%
                                    // 2h = 20%
                                    // 3h = 25%
                                    // 4h = 30%
                                    // 5h = 40%
                                    // 6h = 50%
                                    // 7h = 100%
																		
    .PARITY = 0                    // Parity bit:
                                    // 0h = No parity
                                    // 1h = Parity enabled
};

// CLOSED_LOOP1 Register Definition
CLOSED_LOOP1_REGISTER_MCT mctClosedLoop1 = {
	
    .RESERVED1 = 0,                      // RESERVED1: Reserved bit, should always be set to 0
	
    .LD_ANGLE = 0,                       // LD_ANGLE: Lead Angle. Lead Angle (degrees) = LD_ANGLE * 0.12
	
    .LD_ANGLE_POLARITY = 1,              // LD_ANGLE_POLARITY: Polarity of applied lead angle:
                                         // 0h = Lag (negative angle)
                                         // 1h = Lead (positive angle)
	
    .PWM_MODE = 0x1,                       // PWM_MODE: PWM mode selection:
                                         // 0h = Single Ended Mode (non-inverting)
                                         // 1h = Complementary Mode (inverting)
	
    .PWM_MODUL = 0x0,                      // PWM_MODUL: PWM modulation type:
                                         // 0h = High-Side Modulation (only high-side MOSFET is switched)
                                         // 1h = Low-Side Modulation (only low-side MOSFET is switched)
                                         // 2h = Mixed Modulation (both high- and low-side MOSFETs are switched)
                                         // 3h = Not Applicable
	
    .PWM_FREQ_OUT = 0x11,                   // PWM_FREQ_OUT: Output PWM switching frequency selection:
                                         // 0h = 5 kHz
                                         // 1h = 6 kHz
                                         // 2h = 7 kHz
                                         // 3h = 8 kHz
                                         // 4h = 9 kHz
                                         // 5h = 10 kHz
                                         // 6h = 11 kHz
                                         // 7h = 12 kHz
                                         // 8h = 13 kHz
                                         // 9h = 14 kHz
                                         // Ah = 15 kHz
                                         // Bh = 16 kHz
                                         // Ch = 17 kHz
                                         // Dh = 18 kHz
                                         // Eh = 19 kHz
                                         // Fh = 20 kHz
                                         // 10h = 25 kHz
                                         // 11h = 30 kHz
                                         // 12h = 35 kHz
                                         // 13h = 40 kHz
                                         // 14h = 45 kHz
                                         // 15h = 50 kHz
                                         // 16h = 55 kHz
                                         // 17h = 60 kHz
                                         // 18h = 65 kHz
                                         // 19h = 70 kHz
                                         // 1Ah = 75 kHz
                                         // 1Bh = 80 kHz
                                         // 1Ch = 85 kHz
                                         // 1Dh = 90 kHz
                                         // 1Eh = 95 kHz
                                         // 1Fh = 100 kHz
																				 
    .CL_DEC = 0x3,                       // CL_DEC: Closed loop deceleration rate selection:
                                         // 0h = 0.005 V/s
                                         // 1h = 0.01 V/s
                                         // 2h = 0.025 V/s
                                         // 3h = 0.05 V/s
                                         // 4h = 0.1 V/s
                                         // 5h = 0.25 V/s
                                         // 6h = 0.5 V/s
                                         // 7h = 1 V/s
                                         // 8h = 2.5 V/s
                                         // 9h = 5 V/s
                                         // Ah = 7.5 V/s
                                         // Bh = 10 V/s
                                         // Ch = 12.5 V/s
                                         // Dh = 15 V/s
                                         // Eh = 20 V/s
                                         // Fh = 30 V/s
                                         // 10h = 40 V/s
                                         // 11h = 50 V/s
                                         // 12h = 60 V/s
                                         // 13h = 75 V/s
                                         // 14h = 100 V/s
                                         // 15h = 125 V/s
                                         // 16h = 150 V/s
                                         // 17h = 175 V/s
                                         // 18h = 200 V/s
                                         // 19h = 250 V/s
                                         // 1Ah = 300 V/s
                                         // 1Bh = 400 V/s
                                         // 1Ch = 500 V/s
                                         // 1Dh = 750 V/s
                                         // 1Eh = 1000 V/s
                                         // 1Fh = 32767 V/s
																				 
    .CL_DEC_CONFIG = 0x0,                // CL_DEC_CONFIG: Closed loop deceleration configuration:
                                         // 0h = Closed loop deceleration rate defined by CL_DEC
                                         // 1h = Closed loop deceleration rate defined by CL_ACC
																				 
    .CL_ACC = 0x3,                      // CL_ACC: Closed loop acceleration rate selection:
                                         // 0h = 0.005 V/s
                                         // 1h = 0.01 V/s
                                         // 2h = 0.025 V/s
                                         // 3h = 0.05 V/s
                                         // 4h = 0.1 V/s
                                         // 5h = 0.25 V/s
                                         // 6h = 0.5 V/s
                                         // 7h = 1 V/s
                                         // 8h = 2.5 V/s
                                         // 9h = 5 V/s
                                         // Ah = 7.5 V/s
                                         // Bh = 10 V/s
                                         // Ch = 12.5 V/s
                                         // Dh = 15 V/s
                                         // Eh = 20 V/s
                                         // Fh = 30 V/s
                                         // 10h = 40 V/s
                                         // 11h = 50 V/s
                                         // 12h = 60 V/s
                                         // 13h = 75 V/s
                                         // 14h = 100 V/s
                                         // 15h = 125 V/s
                                         // 16h = 150 V/s
                                         // 17h = 175 V/s
                                         // 18h = 200 V/s
                                         // 19h = 250 V/s
                                         // 1Ah = 300 V/s
                                         // 1Bh = 400 V/s
                                         // 1Ch = 500 V/s
                                         // 1Dh = 750 V/s
                                         // 1Eh = 1000 V/s
                                         // 1Fh = 32767 V/s
																				 
    .COMM_CONTROL = 0x0,                 // COMM_CONTROL: Trapezoidal commutation mode:
                                         // 0h = 120° Commutation
                                         // 1h = Variable commutation between 120° and 150°
                                         // 2h = Not Applicable
                                         // 3h = Not Applicable
																				 
    .PARITY = 0                          // PARITY: Parity bit for error detection:
                                         // 0h = No parity
                                         // 1h = Parity enabled
};

// CLOSED_LOOP2 Register Definition
CLOSED_LOOP2_REGISTER_MCT mctClosedLoop2 = {
	
    .INTEG_ZC_METHOD = 0,                // INTEG_ZC_METHOD: Commutation method select:
                                         // 0h = ZC based (Zero Crossing based)
                                         // 1h = Integration based
	
    .OL_ILIMIT_CONFIG = 0,               // OL_ILIMIT_CONFIG: Open loop current limit configuration:
                                         // 0h = Open loop current limit defined by OL_ILIMIT
                                         // 1h = Open loop current limit defined by CBC_ILIMIT
	
    .CBC_ILIMIT = 0xA,                   // CBC_ILIMIT: Motor Run CBC current limit threshold:
                                         // Motor Run current limit threshold (A) = (CBC_ILIMIT - Offset) / (CSA_GAIN * RSENSE)
                                         // Offset depends on VREF_SEL:
                                         // - 0.075V for UNI DIRECTIONAL CSA
                                         // - 0V for BI-DIRECTIONAL CSA
                                         // 0h = 0.0 V
                                         // 1h = 0.1 V
                                         // 2h = 0.2 V
                                         // 3h = 0.3 V
                                         // 4h = 0.4 V
                                         // 5h = 0.5 V
                                         // 6h = 0.6 V
                                         // 7h = 0.7 V
                                         // 8h = 0.8 V
                                         // 9h = 0.9 V
                                         // Ah = 1.0 V
                                         // Bh = 1.1 V
                                         // Ch = 1.2 V
                                         // Dh = 1.3 V
                                         // Eh = 1.4 V
                                         // Fh = 1.5 V
                                         // 11h = 1.7 V
                                         // 12h = 1.8 V
                                         // 13h = 1.9 V
                                         // 14h = 2.0 V
                                         // 15h = 2.1 V
                                         // 16h = 2.2 V
                                         // 17h = 2.3 V
                                         // 18h = 2.4 V
                                         // 19h = 2.5 V
                                         // 1Ah = 2.6 V
                                         // 1Bh = N/A
                                         // 1Ch = N/A
                                         // 1Dh = N/A
                                         // 1Eh = N/A
                                         // 1Fh = N/A
																				 
    .AVS_EN = 0,                         // AVS_EN: AVS (Adaptive Voltage Scaling) enable:
                                         // 0h = Disable
                                         // 1h = Enable
																				 
    .BRAKE_DUTY_THRESHOLD = 0x4,           // BRAKE_DUTY_THRESHOLD: Duty cycle threshold for BRAKE pin based low-side braking:
                                         // 0h = Immediate
                                         // 1h = 50%
                                         // 2h = 25%
                                         // 3h = 15%
                                         // 4h = 10%
                                         // 5h = 7.5%
                                         // 6h = 5%
                                         // 7h = 2.5%
																				 
    .ACT_SPIN_BRK_THR = 0x4,               // ACT_SPIN_BRK_THR: Duty cycle threshold for motor stop using active spin down, low- and high-side braking:
                                         // 0h = Immediate
                                         // 1h = 50%
                                         // 2h = 25%
                                         // 3h = 15%
                                         // 4h = 10%
                                         // 5h = 7.5%
                                         // 6h = 5%
                                         // 7h = 2.5%
																				 
    .MTR_STOP_BRK_TIME = 0x6,              // MTR_STOP_BRK_TIME: Brake time during motor stop when configured as Brake Mode:
                                         // 0h = 1 ms
                                         // 1h = 2 ms
                                         // 2h = 5 ms
                                         // 3h = 10 ms
                                         // 4h = 15 ms
                                         // 5h = 25 ms
                                         // 6h = 50 ms
                                         // 7h = 75 ms
                                         // 8h = 100 ms
                                         // 9h = 250 ms
                                         // Ah = 500 ms
                                         // Bh = 1000 ms
                                         // Ch = 2500 ms
                                         // Dh = 5000 ms
                                         // Eh = 10000 ms
                                         // Fh = 15000 ms
																				 
    .MTR_STOP = 0,                       // MTR_STOP: Motor stop method:
                                         // 0h = Hi-z
                                         // 1h = Recirculation
                                         // 2h = Low-side braking
                                         // 3h = High-side braking
                                         // 4h = Active spin down
                                         // 5h = Not Applicable
                                         // 6h = Not Applicable
                                         // 7h = Not Applicable
																				 
    .FG_BEMF_THR = 0x3,                    // FG_BEMF_THR: FG output BEMF threshold, phase voltage scaled down based on DYN_VOLT_SCALING_EN:
                                         // 0h = +/- 1 mV
                                         // 1h = +/- 2 mV
                                         // 2h = +/- 5 mV
                                         // 3h = +/- 10 mV
                                         // 4h = +/- 20 mV
                                         // 5h = +/- 30 mV
                                         // 6h = Not Applicable
                                         // 7h = Not Applicable
																				 
    .DEAD_TIME_COMP = 0,                 // DEAD_TIME_COMP: Closed Loop Power Control modes:
                                         // 0h = Disable
                                         // 1h = Enable
																				 
    .FG_DIV_FACTOR = 1,                  // FG_DIV_FACTOR: FG division factor for calculating motor mechanical speed:
                                         // 0h = Divide by 3 (2-pole motor mechanical speed * 3)
                                         // 1h = Divide by 1 (2-pole motor mechanical speed)
                                         // 2h = Divide by 2 (4-pole motor mechanical speed)
                                         // 3h = Divide by 3 (6-pole motor mechanical speed)
                                         // 4h = Divide by 4 (8-pole motor mechanical speed)
                                         // 5h = Divide by 5 (10-pole motor mechanical speed)
                                         // 6h = Divide by 6 (12-pole motor mechanical speed)
                                         // 7h = Divide by 7 (14-pole motor mechanical speed)
                                         // 8h = Divide by 8 (16-pole motor mechanical speed)
                                         // 9h = Divide by 9 (18-pole motor mechanical speed)
                                         // Ah = Divide by 10 (20-pole motor mechanical speed)
                                         // Bh = Divide by 11 (22-pole motor mechanical speed)
                                         // Ch = Divide by 12 (24-pole motor mechanical speed)
                                         // Dh = Divide by 13 (26-pole motor mechanical speed)
                                         // Eh = Divide by 14 (28-pole motor mechanical speed)
                                         // Fh = Divide by 15 (30-pole motor mechanical speed)
																				 
    .FG_SEL = 0,                         // FG_SEL: FG mode selection:
                                         // 0h = Output FG in open loop and closed loop
                                         // 1h = Output FG in only closed loop
                                         // 2h = Output FG in open loop for the first try
                                         // 3h = Not Applicable
																				 
    .PARITY = 0                          // PARITY: Parity bit for error detection:
                                         // 0h = No parity
                                         // 1h = Parity enabled
};

// CLOSED_LOOP3 Register Definition
CLOSED_LOOP3_REGISTER_MCT mctClosedLoop3 = {
	
    .DYN_DEGAUSS_EN = 0,                 // DYN_DEGAUSS_EN: Dynamic degauss detection:
                                         // 0h = Disable
                                         // 1h = Enable
	
    .DEGAUSS_MAX_WIN = 0,                // DEGAUSS_MAX_WIN: Maximum degauss window:
                                         // 0h = 22.5°
                                         // 1h = 10°
                                         // 2h = 15°
                                         // 3h = 18°
                                         // 4h = 30°
                                         // 5h = 37.5°
                                         // 6h = 45°
                                         // 7h = 60°
	
    .DYN_DGS_LOWER_LIM = 0,              // DYN_DGS_LOWER_LIM: Dynamic degauss voltage lower bound:
                                         // 0h = 0.03 V
                                         // 1h = 0.06 V
                                         // 2h = 0.09 V
                                         // 3h = 0.12 V
	
    .DYN_DGS_UPPER_LIM = 0,              // DYN_DGS_UPPER_LIM: Dynamic degauss voltage upper bound:
                                         // 0h = (VM - 0.09) V
                                         // 1h = (VM - 0.12) V
                                         // 2h = (VM - 0.15) V
                                         // 3h = (VM - 0.18) V
																				 
    .DYN_DGS_FILT_COUNT = 0,             // DYN_DGS_FILT_COUNT: Number of samples needed for dynamic degauss check:
                                         // 0h = 3 samples
                                         // 1h = 6 samples
                                         // 2h = 9 samples
                                         // 3h = 12 samples
                                         // 4h = 15 samples
                                         // 5h = 20 samples
                                         // 6h = 30 samples
                                         // 7h = 40 samples
																				 
    .BEMF_THRESHOLD1 =0xA,              // BEMF_THRESHOLD1: BEMF threshold for integration-based commutation during rising floating phase voltage:
                                         // 0h = 0
                                         // 1h = 25
                                         // 2h = 50
                                         // 3h = 75
                                         // 4h = 100
                                         // 5h = 125
                                         // 6h = 150
                                         // 7h = 175
                                         // 8h = 200
                                         // 9h = 225
                                         // Ah = 250
                                         // Bh = 275
                                         // Ch = 300
                                         // Dh = 325
                                         // Eh = 350
                                         // Fh = 375
                                         // 10h = 400
                                         // 11h = 425
                                         // 12h = 450
                                         // 13h = 475
                                         // 14h = 500
                                         // 15h = 525
                                         // 16h = 550
                                         // 17h = 575
                                         // 18h = 600
                                         // 19h = 625
                                         // 1Ah = 650
                                         // 1Bh = 675
                                         // 1Ch = 700
                                         // 1Dh = 725
                                         // 1Eh = 750
                                         // 1Fh = 775
                                         // 20h = 800
                                         // 21h = 850
                                         // 22h = 900
                                         // 23h = 950
                                         // 24h = 1000
                                         // 25h = 1050
                                         // 26h = 1100
                                         // 27h = 1150
                                         // 28h = 1200
                                         // 29h = 1250
                                         // 2Ah = 1300
                                         // 2Bh = 1350
                                         // 2Ch = 1400
                                         // 2Dh = 1450
                                         // 2Eh = 1500
                                         // 2Fh = 1550
                                         // 30h = 1600
                                         // 31h = 1700
                                         // 32h = 1800
                                         // 33h = 1900
                                         // 34h = 2000
                                         // 35h = 2100
                                         // 36h = 2200
                                         // 37h = 2300
                                         // 38h = 2400
                                         // 39h = 2600
                                         // 3Ah = 2800
                                         // 3Bh = 3000
                                         // 3Ch = 3200
                                         // 3Dh = 3400
                                         // 3Eh = 3600
                                         // 3Fh = 3800
																				 
    .BEMF_THRESHOLD2 = 0xA,                // BEMF_THRESHOLD2: BEMF threshold for integration-based commutation during falling floating phase voltage:
                                         // 0h = 0
                                         // 1h = 25
                                         // 2h = 50
                                         // 3h = 75
                                         // 4h = 100
                                         // 5h = 125
                                         // 6h = 150
                                         // 7h = 175
                                         // 8h = 200
                                         // 9h = 225
                                         // Ah = 250
                                         // Bh = 275
                                         // Ch = 300
                                         // Dh = 325
                                         // Eh = 350
                                         // Fh = 375
                                         // 10h = 400
                                         // 11h = 425
                                         // 12h = 450
                                         // 13h = 475
                                         // 14h = 500
                                         // 15h = 525
                                         // 16h = 550
                                         // 17h = 575
                                         // 18h = 600
                                         // 19h = 625
                                         // 1Ah = 650
                                         // 1Bh = 675
                                         // 1Ch = 700
                                         // 1Dh = 725
                                         // 1Eh = 750
                                         // 1Fh = 775
                                         // 20h = 800
                                         // 21h = 850
                                         // 22h = 900
                                         // 23h = 950
                                         // 24h = 1000
                                         // 25h = 1050
                                         // 26h = 1100
                                         // 27h = 1150
                                         // 28h = 1200
                                         // 29h = 1250
                                         // 2Ah = 1300
                                         // 2Bh = 1350
                                         // 2Ch = 1400
                                         // 2Dh = 1450
                                         // 2Eh = 1500
                                         // 2Fh = 1550
                                         // 30h = 1600
                                         // 31h = 1700
                                         // 32h = 1800
                                         // 33h = 1900
                                         // 34h = 2000
                                         // 35h = 2100
                                         // 36h = 2200
                                         // 37h = 2300
                                         // 38h = 2400
                                         // 39h = 2600
                                         // 3Ah = 2800
                                         // 3Bh = 3000
                                         // 3Ch = 3200
                                         // 3Dh = 3400
                                         // 3Eh = 3600
                                         // 3Fh = 3800
																				 
    .INTEG_DUTY_THR_HIGH = 1,            // INTEG_DUTY_THR_HIGH: Duty cycle above which commutation method switches from ZC to integration:
                                         // 0h = 12%
                                         // 1h = 15%
                                         // 2h = 18%
                                         // 3h = 20%
																				 
    .INTEG_DUTY_THR_LOW = 2,             // INTEG_DUTY_THR_LOW: Duty cycle below which commutation method switches from integration to ZC:
                                         // 0h = 12%
                                         // 1h = 15%
                                         // 2h = 18%
                                         // 3h = 20%
																				 
    .INTEG_CYCL_THR_HIGH = 2,            // INTEG_CYCL_THR_HIGH: Number of BEMF samples per 30° above which commutation method switches from ZC to integration:
                                         // 0h = 4 samples
                                         // 1h = 6 samples
                                         // 2h = 8 samples
                                         // 3h = 10 samples
																				 
    .INTEG_CYCL_THR_LOW =1,             // INTEG_CYCL_THR_LOW: Number of BEMF samples per 30° below which commutation method switches from integration to ZC:
                                         // 0h = 3 samples
                                         // 1h = 4 samples
                                         // 2h = 6 samples
                                         // 3h = 8 samples
																				 
    .PARITY = 0                          // PARITY: Parity bit for error detection:
                                         // 0h = No parity
                                         // 1h = Parity enabled
};





// CLOSED_LOOP4_REGISTER_MCT initialization
CLOSED_LOOP4_REGISTER_MCT mctClosedLoop4 = {
	
    .FAST_BRK_DELTA = 0x3,             // Fast deceleration exit speed delta:
                                     // 0h = 0.5%
                                     // 1h = 1%
                                     // 2h = 1.5%
                                     // 3h = 2%
                                     // 4h = 2.5%
                                     // 5h = 3%
                                     // 6h = 4%
                                     // 7h = 5%

    .FAST_DECEL_CURR_LIM = 0xA,        // Deceleration current threshold:
                                     // Fast Deceleration current limit upper threshold (A) = FAST_DECEL_CURR_LIM / (CSA_GAIN * RSENSE).
                                     // 0h = N/A
                                     // 1h = 0.1 V
                                     // 2h = 0.2 V
                                     // ...
                                     // Fh = 1.5 V

    .FAST_DECEL_EN = 0,              // Fast deceleration enable:
                                     // 0h = Disable
                                     // 1h = Enable

    .DYNAMIC_BRK_CURR = 1,           // Enable dynamic decrease in current limit during fast deceleration:
                                     // 0h = Disable
                                     // 1h = Enable

    .DYN_BRK_CURR_LOW_LIM = 0x4,       // Fast deceleration dynamic current limit lower threshold:
                                     // Deceleration current lower threshold (A) = DYN_BRK_CURR_LOW_LIM / (CSA_GAIN * RSENSE).
                                     // 0h = N/A
                                     // 1h = 0.1 V
                                     // 2h = 0.2 V
                                     // ...
                                     // Fh = 1.5 V

    .FAST_DEC_DUTY_THR = 0x6,          // Fast deceleration duty threshold:
                                     // 0h = 100%
                                     // 1h = 95%
                                     // 2h = 90%
                                     // 3h = 85%
                                     // ...
                                     // 7h = 65%

    .FAST_DEC_DUTY_WIN = 2,          // Fast deceleration duty window:
                                     // 0h = 0%
                                     // 1h = 2.5%
                                     // 2h = 5%
                                     // 3h = 7.5%
                                     // ...
                                     // 7h = 25%

    .WCOMP_BLANK_EN = 1,             // Enable WCOMP blanking during fast deceleration:
                                     // 0h = Disable
                                     // 1h = Enable

    .FAST_DEC_DEG_TIME = 1,          // Fast deceleration deglitch time:
                                     // 0h = 2 µs
                                     // 1h = 4 µs
                                     // 2h = 8 µs
                                     // 3h = 14 µs

    .RESERVED = 0,                   // Reserved bit

    .RESERVED1 = 0,                  // Reserved bit

    .AVS_NEG_CURR_LIMIT = 0,         // AVS negative current limit:
                                     // (AVS negative current limit (A) = (AVS_NEG_CURRENT_LIMIT * 3 / 4095) / (CSA_GAIN * RSENSE)).
                                     // 0h = 0
                                     // 1h = -60
                                     // 2h = -40
                                     // ...
                                     // 7h = 30

    .AVS_LIMIT_HYST = 0,             // AVS current hysteresis:
                                     // (AVS positive current limit (A) = ((AVS_LIMIT_HYST + AVS_NEG_CURR_LIMIT) * 3 / 4095) / (CSA_GAIN * RSENSE)).
                                     // 0h = 20
                                     // 1h = 10

    .HIGH_RES_SAMP = 0,              // Bandwidth of control loop:
                                     // 0h = High bandwidth for control loop
                                     // 1h = Low bandwidth for control loop

    .DYN_VOLT_SCALING_EN = 0,        // Dynamic voltage scaling enable:
                                     // 0h = Disable
                                     // 1h = Enable

    .PARITY = 0                      // Parity bit:
                                     // 0h = No parity
                                     // 1h = Parity enabled
};

// CONST_SPEED_REGISTER_MCT initialization
CONST_SPEED_REGISTER_MCT mctConstSpeed = {
	
    .CLOSED_LOOP_MODE =1,           // Closed Loop Mode:
                                     // 0h = Disabled
                                     // 1h = Speed Loop
                                     // 2h = Power Loop
                                     // 3h = Reserved

    .SPD_POWER_V_MIN =0x0,            // Lower Saturation Limit for Speed/Power Loop:
                                     // 0h = 0 %
                                     // 1h = 2.5 %
                                     // 2h = 5 %
                                     // 3h = 7.5 %
                                     // 4h = 10 %
                                     // 5h = 15 %
                                     // 6h = 20 %
                                     // 7h = 25 %

    .SPD_POWER_V_MAX = 0x0,            // Upper Saturation Limit for Speed/Power Loop:
                                     // 0h = 100 %
                                     // 1h = 95 %
                                     // 2h = 90 %
                                     // ...
                                     // 7h = 65 %

    .SPD_POWER_KI = 30,           // Speed/Power Loop Integral Gain (Ki):
                                     // Ki = SPD_POWER_KI / 1000000

    .SPD_POWER_KP = 1000,           // Speed/Power Loop Proportional Gain (Kp):
                                     // Kp = SPD_POWER_KP / 10000

    .RESERVED = 0,                   // RESERVED bit

    .PARITY = 0                      // Parity Bit:
                                     // 0h = No parity
                                     // 1h = Parity enabled
};

// CONST_PWR_REGISTER_MCT initialization
CONST_PWR_REGISTER_MCT mctConstPwr = {  
    .CONST_POWER_MODE = 0,           // Input power regulation mode:
                                     // 0h = Voltage Control mode
                                     // 1h = Closed Loop Power Control
                                     // 2h = Power Limit Control
                                     // 3h = Reserved

    .CONST_POWER_LIMIT_HYST = 0,     // Hysteresis for input power regulation:
                                     // 0h = 5 %
                                     // 1h = 7.5 %
                                     // 2h = 10 %
                                     // 3h = 12.5 %

    .MAX_POWER =2000,                  // Maximum power (W):
                                     // MAX_POWER < 1024: MAX_POWER * 10 mOhm / RSENSE
                                     // MAX_POWER >= 1024: (2 * MAX_POWER - 1024) * 10 mOhm / RSENSE

    .MAX_SPEED = 15000,             // Maximum Speed (Hz):
                                     // MAX_SPEED / 16

    .PARITY = 0                      // Parity bit:
                                     // 0h = No parity
                                     // 1h = Parity enabled
};
 
// FAULT_CONFIG1_REGISTER_MCT initialization
FAULT_CONFIG1_REGISTER_MCT mctFaultConfig1 = {
	
    .LCK_RETRY = 0x4,                  // Lock retry time:
                                     // 0h = 100 ms
                                     // 1h = 500 ms
                                     // 2h = 1000 ms
                                     // 3h = 2000 ms
                                     // 4h = 3000 ms
                                     // 5h = 5000 ms
                                     // 6h = 7500 ms
                                     // 7h = 10000 ms

    .MTR_LCK_MODE = 0,               // Motor lock mode:
                                     // 0h = Motor lock detection causes latched fault; nFAULT active; Gate driver is tristated
                                     // 1h = Motor lock detection causes latched fault; nFAULT active; Gate driver is in recirculation mode
                                     // 2h = Motor lock detection causes latched fault; nFAULT active; Gate driver is in high-side brake mode
                                     // 3h = Motor lock detection causes latched fault; nFAULT active; Gate driver is in low-side brake mode
                                     // 4h = Automatic recovery after tLCK_RETRY; Gate driver is tristated
                                     // 5h = Automatic recovery after tLCK_RETRY; Gate driver is in recirculation mode
                                     // 6h = Automatic recovery after tLCK_RETRY; Gate driver is in high-side brake mode
                                     // 7h = Automatic recovery after tLCK_RETRY; Gate driver is in low-side brake mode
                                     // 8h = Motor lock detection is in report only but no action is taken
                                     // 9h to Fh = Motor lock detection is disabled

    .RESERVED = 0,                   // Reserved bit

    .CBC_RETRY_PWM_CYC = 0x6,          // Number of PWM cycles for CBC current limit to retry:
                                     // 0h = 0
                                     // 1h = 1
                                     // 2h = 2
                                     // 3h = 3
                                     // 4h = 4
                                     // 5h = 5
                                     // 6h = 6
                                     // 7h = 7

    .LOCK_ILIMIT_DEG = 0x6,            // Lock detection current limit deglitch time:
                                     // 0h = 1 ms
                                     // 1h = 2 ms
                                     // 2h = 5 ms
                                     // 3h = 10 ms
                                     // 4h = 25 ms
                                     // 5h = 50 ms
                                     // 6h = 75 ms
                                     // 7h = 100 ms
                                     // 8h = 250 ms
                                     // 9h = 500 ms
                                     // Ah = 1 s
                                     // Bh = 2.5 s
                                     // Ch = 5 s
                                     // Dh = 10 s
                                     // Eh = 25 s
                                     // Fh = 50 s

    .LOCK_ILIMIT_MODE = 0x0,           // Lock detection current limit mode:
                                     // 0h = Ilimit lock detection causes latched fault; nFAULT active; Gate driver is tristated
                                     // 1h = Ilimit lock detection causes latched fault; nFAULT active; Gate driver is in recirculation mode
                                     // 2h = Ilimit lock detection causes latched fault; nFAULT active; Gate driver is in high-side brake mode
                                     // 3h = Ilimit lock detection causes latched fault; nFAULT active; Gate driver is in low-side brake mode
                                     // 4h = Automatic recovery after tLCK_RETRY; Gate driver is tristated
                                     // 5h = Automatic recovery after tLCK_RETRY; Gate driver is in recirculation mode
                                     // 6h = Automatic recovery after tLCK_RETRY; Gate driver is in high-side brake mode
                                     // 7h = Automatic recovery after tLCK_RETRY; Gate driver is in low-side brake mode
                                     // 8h = Ilimit lock detection is in report only but no action is taken
                                     // 9h to Fh = Ilimit lock detection is disabled

    .LOCK_ILIMIT = 0xF,                // Lock current threshold:
                                     // (Lock current threshold (A) = LOCK_ILIMIT / CSA_GAIN * RSENSE)
                                     // 0h = 0.0 V
                                     // 1h = 0.1 V
                                     // ...
                                     // Fh = 1.5 V
                                     // 11h = 1.7 V
                                     // ...
                                     // 1Fh = N/A

    .CBC_ILIMIT_MODE = 0x1,            // Cycle by cycle current limit mode:
                                     // 0h = Automatic recovery next PWM cycle; nFAULT active; driver is in recirculation mode
                                     // 1h = Automatic recovery next PWM cycle; nFAULT inactive; driver is in recirculation mode
                                     // 2h = Automatic recovery if current < ILIMIT; nFAULT active; driver is in recirculation mode (only with high-side modulation)
                                     // 3h = Automatic recovery if current < ILIMIT; nFAULT inactive; driver is in recirculation mode (only with high-side modulation)
                                     // 4h = Automatic recovery after CBC_RETRY_PWM_CYC; nFAULT active; driver is in recirculation mode
                                     // ...
                                     // 7h to Fh = Cycle by Cycle limit is disabled

    .NO_MTR_DEG_TIME = 0x7,            // No motor detect deglitch time:
                                     // 0h = 1 ms
                                     // 1h = 10 ms
                                     // 2h = 25 ms
                                     // ...
                                     // 7h = 1000 ms

    .PARITY = 0                      // Parity bit:
                                     // 0h = No parity
                                     // 1h = Parity enabled
};

// FAULT_CONFIG2_REGISTER_MCT initialization
FAULT_CONFIG2_REGISTER_MCT mctFaultConfig2 = {
    .ZERO_DUTY_THR = 0x2,              // Duty cycle below which target speed is zero:
                                     // 0h = 0%
                                     // 1h = 1%
                                     // 2h = 2.0%
                                     // 3h = 2.5%

    .ABN_LOCK_SPD_RATIO = 0x2,         // Ratio of electrical speed between two consecutive cycles above which abnormal speed lock fault is triggered:
                                     // 0h = 2
                                     // 1h = 4
                                     // 2h = 6
                                     // 3h = 8

    .LOCK_MIN_SPEED = 0,             // Speed below which lock fault is triggered:
                                     // 0h = 0.5 Hz
                                     // 1h = 1 Hz
                                     // 2h = 2 Hz
                                     // ...
                                     // 7h = 25 Hz

    .AUTO_RETRY_TIMES = 0,           // Number of automatic retry attempts for LOCK faults:
                                     // 0h = No Limit
                                     // 1h = 2
                                     // 2h = 3
                                     // ...
                                     // 7h = 20

    .MIN_VM_MOTOR = 0,               // Minimum voltage for running motor:
                                     // 0h = No Limit
                                     // 1h = 5.0 V
                                     // 2h = 6.0 V
                                     // ...
                                     // 7h = 15.0 V

    .MIN_VM_MODE = 0x0,                // Minimum voltage mode:
                                     // 0h = Latch on Undervoltage
                                     // 1h = Automatic clear if voltage in bounds

    .MAX_VM_MOTOR = 0x4,               // Maximum voltage for running motor:
																			// 0h = No Limit
																			// 1h = 10.0 V
																			// 2h = 15.0 V
																			//	3h = 22.0 V
																			//	4h = 32.0 V
																			//	5h = 40.0 V
																			//	6h = 50.0 V
																			// 7h = 60.0 V

    .MAX_VM_MODE = 0,                // Maximum voltage mode:
                                     // 0h = Latch on Overvoltage
                                     // 1h = Automatic clear if voltage in bounds

    .NO_MTR_THR = 0x1,                 // No motor current threshold:
                                     // 0h = 0.005 V
                                     // 1h = 0.0075 V
                                     // ...
                                     // 7h = 0.040 V

    .LOSS_SYNC_TIMES = 0x4,            // Number of times sync is lost for loss of sync lock fault:
                                     // 0h = Trigger after losing sync 2 times
                                     // 1h = Trigger after losing sync 3 times
                                     // ...
                                     // 7h = Trigger after losing sync 9 times

    .LOCK_ABN_SPEED =0xC,             // Abnormal speed lock threshold:
                                     // 0h = 250 Hz
                                     // 1h = 500 Hz
                                     // ...
                                     // Fh = 4000 Hz

    .NO_MOTOR_EN = 1,                // No Motor Enable:
                                     // 0h = Disable
                                     // 1h = Enable

    .LOSS_OF_SYNC_EN = 1,            // Loss of Sync Enable:
                                     // 0h = Disable
                                     // 1h = Enable

    .ABN_SPD_EN = 1,                 // Abnormal Speed Enable:
                                     // 0h = Disable
                                     // 1h = Enable

    .PARITY = 0                      // Parity bit:
                                     // 0h = No parity
                                     // 1h = Parity enabled
};



// Initialize the 150° Two-Phase Profile Register
DEG_150_TWO_PH_PROFILE_REGISTER_MCT mctDeg150TwoPhProfile = {
	
    .RESERVED1 = 0, // Reserved bits, typically unused, set to 0 for safety and default
                    // 7 bits reserved; no specific configuration needed.

    .TWOPH_STEP7 = 4, // 150° modulation, Two-phase - step duty - 7
                      // Step 7 duty cycle percentage for 150° two-phase modulation:
                      // 0h = 0% (no modulation)
                      // 1h = 50% duty cycle
                      // 2h = 75% duty cycle
                      // 3h = 83.75% duty cycle
                      // 4h = 87.5% duty cycle
                      // 5h = 93.75% duty cycle
                      // 6h = 97.5% duty cycle
                      // 7h = 99% duty cycle

    .TWOPH_STEP6 = 4, // 150° modulation, Two-phase - step duty - 6
                      // Step 6 duty cycle percentage for 150° two-phase modulation:
                      // 0h = 0% (no modulation)
                      // 1h = 50% duty cycle
                      // 2h = 75% duty cycle
                      // 3h = 83.75% duty cycle
                      // 4h = 87.5% duty cycle
                      // 5h = 93.75% duty cycle
                      // 6h = 97.5% duty cycle
                      // 7h = 99% duty cycle

    .TWOPH_STEP5 = 3, // 150° modulation, Two-phase - step duty - 5
                      // Step 5 duty cycle percentage for 150° two-phase modulation:
                      // 0h = 0% (no modulation)
                      // 1h = 50% duty cycle
                      // 2h = 75% duty cycle
                      // 3h = 83.75% duty cycle
                      // 4h = 87.5% duty cycle
                      // 5h = 93.75% duty cycle
                      // 6h = 97.5% duty cycle
                      // 7h = 99% duty cycle

    .TWOPH_STEP4 = 3, // 150° modulation, Two-phase - step duty - 4
                      // Step 4 duty cycle percentage for 150° two-phase modulation:
                      // 0h = 0% (no modulation)
                      // 1h = 50% duty cycle
                      // 2h = 75% duty cycle
                      // 3h = 83.75% duty cycle
                      // 4h = 87.5% duty cycle
                      // 5h = 93.75% duty cycle
                      // 6h = 97.5% duty cycle
                      // 7h = 99% duty cycle

    .TWOPH_STEP3 = 3, // 150° modulation, Two-phase - step duty - 3
                      // Step 3 duty cycle percentage for 150° two-phase modulation:
                      // 0h = 0% (no modulation)
                      // 1h = 50% duty cycle
                      // 2h = 75% duty cycle
                      // 3h = 83.75% duty cycle
                      // 4h = 87.5% duty cycle
                      // 5h = 93.75% duty cycle
                      // 6h = 97.5% duty cycle
                      // 7h = 99% duty cycle

    .TWOPH_STEP2 = 3, // 150° modulation, Two-phase - step duty - 2
                      // Step 2 duty cycle percentage for 150° two-phase modulation:
                      // 0h = 0% (no modulation)
                      // 1h = 50% duty cycle
                      // 2h = 75% duty cycle
                      // 3h = 83.75% duty cycle
                      // 4h = 87.5% duty cycle
                      // 5h = 93.75% duty cycle
                      // 6h = 97.5% duty cycle
                      // 7h = 99% duty cycle

    .TWOPH_STEP1 = 2, // 150° modulation, Two-phase - step duty - 1
                      // Step 1 duty cycle percentage for 150° two-phase modulation:
                      // 0h = 0% (no modulation)
                      // 1h = 50% duty cycle
                      // 2h = 75% duty cycle
                      // 3h = 83.75% duty cycle
                      // 4h = 87.5% duty cycle
                      // 5h = 93.75% duty cycle
                      // 6h = 97.5% duty cycle
                      // 7h = 99% duty cycle

    .TWOPH_STEP0 = 2, // 150° modulation, Two-phase - step duty - 0
                      // Step 0 duty cycle percentage for 150° two-phase modulation:
                      // 0h = 0% (no modulation)
                      // 1h = 50% duty cycle
                      // 2h = 75% duty cycle
                      // 3h = 83.75% duty cycle
                      // 4h = 87.5% duty cycle
                      // 5h = 93.75% duty cycle
                      // 6h = 97.5% duty cycle
                      // 7h = 99% duty cycle

    .PARITY = 0       // Parity bit
                      // 0h = No parity (default)
                      // 1h = Parity enabled
                      // Used for error checking in data transmission, set to 0 for no parity.
};






// Initialize the 150° Three-Phase Profile Register
DEG_150_THREE_PH_PROFILE_REGISTER_MCT mctDeg150ThreePhProfile = {
    .RESERVED = 6, // Reserved bits, typically unused, set to 0 for safety and default
                   // 5 bits reserved; no specific configuration needed.

    .LEAD_ANGLE_150DEG_ADV = 2, // Angle advance for 150° modulation
                                // Controls the phase lead angle in degrees for 150° modulation:
                                // 0h = 0° (no advance)
                                // 1h = 5° phase advance
                                // 2h = 10° phase advance
                                // 3h = 15° phase advance

    .THREEPH_STEP7 = 2, // 150° modulation, Three-phase - step duty - 7
                        // Step 7 duty cycle percentage for 150° three-phase modulation:
                        // 0h = 0% (no modulation)
                        // 1h = 50% duty cycle
                        // 2h = 75% duty cycle
                        // 3h = 83.75% duty cycle
                        // 4h = 87.5% duty cycle
                        // 5h = 93.75% duty cycle
                        // 6h = 97.5% duty cycle
                        // 7h = 99% duty cycle

    .THREEPH_STEP6 = 2, // 150° modulation, Three-phase - step duty - 6
                        // Step 6 duty cycle percentage for 150° three-phase modulation:
                        // 0h = 0% (no modulation)
                        // 1h = 50% duty cycle
                        // 2h = 75% duty cycle
                        // 3h = 83.75% duty cycle
                        // 4h = 87.5% duty cycle
                        // 5h = 93.75% duty cycle
                        // 6h = 97.5% duty cycle
                        // 7h = 99% duty cycle

    .THREEPH_STEP5 = 3, // 150° modulation, Three-phase - step duty - 5
                        // Step 5 duty cycle percentage for 150° three-phase modulation:
                        // 0h = 0% (no modulation)
                        // 1h = 50% duty cycle
                        // 2h = 75% duty cycle
                        // 3h = 83.75% duty cycle
                        // 4h = 87.5% duty cycle
                        // 5h = 93.75% duty cycle
                        // 6h = 97.5% duty cycle
                        // 7h = 99% duty cycle

    .THREEPH_STEP4 = 3, // 150° modulation, Three-phase - step duty - 4
                        // Step 4 duty cycle percentage for 150° three-phase modulation:
                        // 0h = 0% (no modulation)
                        // 1h = 50% duty cycle
                        // 2h = 75% duty cycle
                        // 3h = 83.75% duty cycle
                        // 4h = 87.5% duty cycle
                        // 5h = 93.75% duty cycle
                        // 6h = 97.5% duty cycle
                        // 7h = 99% duty cycle

    .THREEPH_STEP3 = 3, // 150° modulation, Three-phase - step duty - 3
                        // Step 3 duty cycle percentage for 150° three-phase modulation:
                        // 0h = 0% (no modulation)
                        // 1h = 50% duty cycle
                        // 2h = 75% duty cycle
                        // 3h = 83.75% duty cycle
                        // 4h = 87.5% duty cycle
                        // 5h = 93.75% duty cycle
                        // 6h = 97.5% duty cycle
                        // 7h = 99% duty cycle

    .THREEPH_STEP2 = 3, // 150° modulation, Three-phase - step duty - 2
                        // Step 2 duty cycle percentage for 150° three-phase modulation:
                        // 0h = 0% (no modulation)
                        // 1h = 50% duty cycle
                        // 2h = 75% duty cycle
                        // 3h = 83.75% duty cycle
                        // 4h = 87.5% duty cycle
                        // 5h = 93.75% duty cycle
                        // 6h = 97.5% duty cycle
                        // 7h = 99% duty cycle

    .THREEPH_STEP1 = 4, // 150° modulation, Three-phase - step duty - 1
                        // Step 1 duty cycle percentage for 150° three-phase modulation:
                        // 0h = 0% (no modulation)
                        // 1h = 50% duty cycle
                        // 2h = 75% duty cycle
                        // 3h = 83.75% duty cycle
                        // 4h = 87.5% duty cycle
                        // 5h = 93.75% duty cycle
                        // 6h = 97.5% duty cycle
                        // 7h = 99% duty cycle

    .THREEPH_STEP0 = 4, // 150° modulation, Three-phase - step duty - 0
                        // Step 0 duty cycle percentage for 150° three-phase modulation:
                        // 0h = 0% (no modulation)
                        // 1h = 50% duty cycle
                        // 2h = 75% duty cycle
                        // 3h = 83.75% duty cycle
                        // 4h = 87.5% duty cycle
                        // 5h = 93.75% duty cycle
                        // 6h = 97.5% duty cycle
                        // 7h = 99% duty cycle

    .PARITY = 0         // Parity bit
                        // 0h = No parity (default)
                        // 1h = Parity enabled
                        // Used for error checking in data transmission, set to 0 for no parity.
};

// Initialize the REF_PROFILES1 Register
REF_PROFILES1_REGISTER_MCT mctRefProfiles1 = {
    .DUTY_A = 0x6, // 5 MSB bits for Duty Cycle A
                 // Duty Cycle A (%) = {(DUTY_A / 255) * 100}
                 // Represents the duty cycle percentage for profile A, ranging from 0% to 100%.
                 // Set to 0 initially for no duty cycle.

    .DUTY_CLAMP1 = 0x25, // DUTY_CLAMP1 Configuration
                      // Duty Cycle for clamping speed (%) = {(DUTY_CLAMP1 / 255) * 100}
                      // Controls the duty cycle for clamping speed, ranging from 0% to 100%.
                      // Set to 0 for no clamping by default.

    .DUTY_OFF1 = 0xC, // DUTY_OFF1 Configuration
                    // Turn Off Duty Cycle (%) = {(DUTY_OFF1 / 255) * 100}
                    // Represents the percentage of duty cycle for turning off, ranging from 0% to 100%.
                    // Initialized to 0 for fully off by default.

    .DUTY_ON1 = 0x19,  // DUTY_ON1 Configuration
                    // Turn On Duty Cycle (%) = {(DUTY_ON1 / 255) * 100}
                    // Represents the percentage of duty cycle for turning on, ranging from 0% to 100%.
                    // Initialized to 0 for fully on by default.

    .REF_PROFILE_CONFIG = 0, // Reference Profile Configuration
                             // Defines the mode of the reference profile:
                             // 0h = Duty Control Mode
                             // 1h = Linear Mode
                             // 2h = Staircase Mode
                             // 3h = Forward Reverse Mode
                             // Set to 0h for Duty Control Mode by default.

    .PARITY = 0              // Parity bit
                             // 0h = No parity (default)
                             // 1h = Parity enabled
                             // Used for error checking in data transmission, set to 0 for no parity.
};


// Initialize the REF_PROFILES2 Register
REF_PROFILES2_REGISTER_MCT mctRefProfiles2 = {
    .DUTY_E = 0xC, // 4 MSB bits for Duty Cycle E.
                 // Duty Cycle E (%) = {(DUTY_E / 255) * 100}
                 // Range: 0h (0%) to Fh (maximum value based on 4 bits).

    .DUTY_D = 0xAF, // DUTY_D Configuration.
                 // Duty Cycle D (%) = {(DUTY_D / 255) * 100}
                 // Range: 0h (0%) to FFh (100% based on 8 bits).

    .DUTY_C = 0x80, // DUTY_C Configuration.
                 // Duty Cycle C (%) = {(DUTY_C / 255) * 100}
                 // Range: 0h (0%) to FFh (100% based on 8 bits).

    .DUTY_B = 0x4C, // DUTY_B Configuration.
                 // Duty Cycle B (%) = {(DUTY_B / 255) * 100}
                 // Range: 0h (0%) to FFh (100% based on 8 bits).

    .DUTY_A = 0x3, // 3 LSB bits for Duty Cycle A.
                 // Duty Cycle A (%) = {(DUTY_A / 255) * 100}
                 // Range: 0h (0%) to 7h (maximum value based on 3 bits).

    .PARITY = 0  // Parity bit
                 // 0h = No parity (default)
                 // 1h = Parity enabled
                 // Used for error checking in data transmission, set to 0 for no parity.
};
// Initialize the REF_PROFILES3 Register
REF_PROFILES3_REGISTER_MCT mctRefProfiles3 = {
    .RESERVED = 0, // Reserved bit, typically unused, set to 0 for safety and default
                   // 1 bit reserved; no specific configuration needed.

    .STEP_HYST_BAND = 0x2, // Hysteresis band used for step changes
                         // 0h = 0% hysteresis (no change)
                         // 1h = 2% hysteresis
                         // 2h = 4% hysteresis
                         // 3h = 6% hysteresis
                         // Determines the range of tolerance for step changes.

    .DUTY_CLAMP2 = 0xE1, // DUTY_CLAMP2 Configuration.
                      // Duty Cycle for clamping speed (%) = {(DUTY_CLAMP2 / 255) * 100}
                      // Range: 0h (0%) to FFh (100% based on 8 bits).

    .DUTY_OFF2 = 0xFA, // DUTY_OFF2 Configuration.
                    // Turn Off Duty Cycle (%) = {(DUTY_OFF2 / 255) * 100}
                    // Range: 0h (0%) to FFh (100% based on 8 bits).

    .DUTY_ON2 = 0xF0,  // DUTY_ON2 Configuration.
                    // Turn On Duty Cycle (%) = {(DUTY_ON2 / 255) * 100}
                    // Range: 0h (0%) to FFh (100% based on 8 bits).

    .DUTY_E = 0x8,    // 4 LSB bits for Duty Cycle E.
                    // Duty Cycle E (%) = {(DUTY_E / 255) * 100}
                    // Range: 0h (0%) to Fh (maximum value based on 4 bits).

    .PARITY = 0     // Parity bit
                    // 0h = No parity (default)
                    // 1h = Parity enabled
                    // Used for error checking in data transmission, set to 0 for no parity.
};
// Initialize the REF_PROFILES4 Register
REF_PROFILES4_REGISTER_MCT mctRefProfiles4 = {
    .REF_B = 0x32, // 7 MSB bits for REF_B configuration.
                // REF_B (%) = {(REF_B / 255) * 100}
                // Range: 0h (0%) to 7Fh (maximum value based on 7 bits).

    .REF_A = 0x32, // REF_A configuration.
                // REF_A (%) = {(REF_A / 255) * 100}
                // Range: 0h (0%) to FFh (100% based on 8 bits).

    .REF_CLAMP1 = 0x19, // REF_CLAMP1 configuration.
                     // Clamp REF (%) = {(REF_CLAMP1 / 255) * 100}
                     // Range: 0h (0%) to FFh (100% based on 8 bits).

    .REF_OFF1 = 0, // Turn off REF configuration.
                   // Turn off REF (%) = {(REF_OFF1 / 255) * 100}
                   // Range: 0h (0%) to FFh (100% based on 8 bits).

    .PARITY = 0    // Parity bit
                   // 0h = No parity (default)
                   // 1h = Parity enabled
                   // Used for error checking in data transmission, set to 0 for no parity.
};
// Initialize the REF_PROFILES5 Register
REF_PROFILES5_REGISTER_MCT mctRefProfiles5 = {
    .RESERVED = 0, // RESERVED
                   // 6 bits reserved; typically unused, set to 0 for safety and default.

    .REF_E = 0xC8,    // REF E Configuration.
                   // REF E (%) = {(REF_E / 255) * 100}
                   // Range: 0h (0%) to FFh (100% based on 8 bits).

    .REF_D = 0xAF,    // REF D configuration.
                   // REF D (%) = {(REF_D / 255) * 100}
                   // Range: 0h (0%) to FFh (100% based on 8 bits).

    .REF_C = 0x7D,    // REF C configuration.
                   // REF C (%) = {(REF_C / 255) * 100}
                   // Range: 0h (0%) to FFh (100% based on 8 bits).

    .REF_B = 0x0,    // 1 LSB of REF_B configuration.
                   // REF B (%) = {(REF_B / 255) * 100}
                   // Range: 0h (0%) to 1h (maximum value based on 1 bit).

    .PARITY = 0    // Parity bit
                   // 0h = No parity (default)
                   // 1h = Parity enabled
                   // Used for error checking in data transmission, set to 0 for no parity.
};






// Initialize the REF_PROFILES6 Register
REF_PROFILES6_REGISTER_MCT mctRefProfiles6 ={
	
	.RESERVED=0,// RESERVED
	
	.REF_CLAMP2= 0xE1,  // Clamp REF Configuration. Clamp REF % ={(REF_CLAMP2/255)*100}.
					
					
	.REF_OFF2= 0,  // Turn off REF Configuration. Turn off REF % ={(REF_OFF2/255)*100}
								
					
  .PARITY= 0,  // Parity bit
                                               // 0h = No parity
                                               // 1h = Parity enabled
	
	 
};
 


// PIN_CONFIG1 Register Definition
PIN_CONFIG_1_REGISTER_MCT mctPinConfig1 = {
    .RESERVED = 0,                       // RESERVED: Reserved bit, typically for alignment or future use

    .SPD_CTRL_MODE = 2,                  // SPD_CTRL_MODE: Speed input configuration:
                                         // 0h = Analog mode speed Input
                                         // 1h = PWM Mode Speed Input
                                         // 2h = I2C Speed Input mode
                                         // 3h = Frequency based speed Input mode

    .DIR_INPUT = 1,                      // DIR_INPUT: Direction input configuration:
                                         // 0h = Hardware Pin DIR
                                         // 1h = Overwrite Hardware pin with clockwise rotation OUTA-OUTB-OUTC
                                         // 2h = Overwrite Hardware pin with counter clockwise rotation OUTA-OUTC-OUTB
                                         // 3h = Not Applicable

    .BRAKE_INPUT = 2,                    // BRAKE_INPUT: Brake input configuration:
                                         // 0h = Hardware pin based BRAKE
                                         // 1h = BRAKE always ON
                                         // 2h = BRAKE always OFF
                                         // 3h = Not Applicable

    .RESERVED1 = 0,                      // RESERVED1: Reserved bits, typically for alignment or future use

    .DACOUT_VAR_ADDR = 0x40C,            // DACOUT_VAR_ADDR: 12-bit address of the variable to be monitored by the DAC output

    .PARITY = 0                          // PARITY: Parity bit for error detection:
                                         // 0h = No parity
                                         // 1h = Parity enabled
};

// PIN_CONFIG2 Register Definition
PIN_CONFIG_2_REGISTER_MCT mctPinConfig2 = {
    .ZERO_DUTY_HYST = 0x2,                 // ZERO_DUTY_HYST: Duty cycle hysteresis to exit standby mode:
                                         // 0h = 0%
                                         // 1h = 2%
                                         // 2h = 4%
                                         // 3h = 6%

    .TPWDTH = 0x2,                         // TPWDTH: BEMF Comparator deglitch time:
                                         // 0h = 0 µs
                                         // 1h = 1 µs
                                         // 2h = 2 µs
                                         // 3h = 3 µs
                                         // 4h = 4 µs
                                         // 5h = 5 µs
                                         // 6h = 6 µs
                                         // 7h = 7 µs

    .TBLANK = 0x5,                         // TBLANK: BEMF Comparator Blanking time after PWM edge for ZC detection:
                                         // 0h = 0 µs
                                         // 1h = 1 µs
                                         // 2h = 2 µs
                                         // 3h = 3 µs
                                         // 4h = 4 µs
                                         // 5h = 5 µs
                                         // 6h = 6 µs
                                         // 7h = 7 µs
                                         // 8h = 8 µs
                                         // 9h = 9 µs
                                         // Ah = 10 µs
                                         // Bh = 11 µs
                                         // Ch = 12 µs
                                         // Dh = 13 µs
                                         // Eh = 14 µs
                                         // Fh = 15 µs

    .FG_PIN_STOP_CONFIG = 0,             // FG_PIN_STOP_CONFIG: FG pin status when motor is stopped:
                                         // 0h = FG Pin continues to toggle till motor stops
                                         // 1h = FG Pin in Hi-Z state, pulled up externally
                                         // 2h = FG Pin pulled Low
                                         // 3h = Not Applicable

    .FG_PIN_FAULT_CONFIG = 0,            // FG_PIN_FAULT_CONFIG: FG pin status on actionable and reported faults:
                                         // 0h = FG Pin continues to toggle till motor stops
                                         // 1h = FG Pin in Hi-Z state, pulled up externally
                                         // 2h = FG Pin pulled Low
                                         // 3h = Not Applicable

    .FG_CONFIG = 1,                      // FG_CONFIG: Fault on FG Pin Configuration:
                                         // 0h = FG Pin active till speed drops below BEMF threshold defined by FG_BEMF_THR
                                         // 1h = FG Pin toggles as long as motor is actively driven

    .RESERVED = 0,                       // RESERVED: Reserved bit for future use or alignment

    .I2C_TARGET_ADDR = 0x60,                // I2C_TARGET_ADDR: I2C target address for communication

    .SLEEP_TIME = 0x3,                     // SLEEP_TIME: Sleep time configuration:
                                         // 0h = Check low for 50 µs
                                         // 1h = Check low for 200 µs
                                         // 2h = Check low for 20 ms
                                         // 3h = Check low for 200 ms

    .DAC_SOX_ANA_CONFIG = 1,             // DAC_SOX_ANA_CONFIG: DAC_SOX_ANA_SPEED configuration:
                                         // 0h = DACOUT
                                         // 1h = CSA_OUT
                                         // 2h = ANA_ON_PIN
                                         // 3h = Not Applicable

    .PARITY = 0                          // PARITY: Parity bit for error detection:
                                         // 0h = No parity
                                         // 1h = Parity enabled
};

// DEVICE_CONFIG Register Definition
DEVICE_CONFIG_REGISTER_MCT mctDeviceConfig = {
    .DIG_DEAD_TIME = 0x8,                  // DIG_DEAD_TIME: Digital Dead Time configuration:
                                         // 0h = 0 ns
                                         // 1h = 50 ns
                                         // 2h = 100 ns
                                         // 3h = 150 ns
                                         // 4h = 200 ns
                                         // 5h = 250 ns
                                         // 6h = 300 ns
                                         // 7h = 350 ns
                                         // 8h = 400 ns
                                         // 9h = 450 ns
                                         // Ah = 500 ns
                                         // Bh = 600 ns
                                         // Ch = 700 ns
                                         // Dh = 800 ns
                                         // Eh = 900 ns
                                         // Fh = 1000 ns

    .EXT_CLK_CONFIG = 0,                 // EXT_CLK_CONFIG: External clock frequency configuration:
                                         // 0h = 8 kHz
                                         // 1h = 16 kHz
                                         // 2h = 32 kHz
                                         // 3h = 64 kHz
                                         // 4h = 128 kHz
                                         // 5h = 256 kHz
                                         // 6h = 512 kHz
                                         // 7h = 1024 kHz

    .EXT_CLK_EN = 0,                     // EXT_CLK_EN: External clock enable:
                                         // 0h = Disable
                                         // 1h = Enable

    .CLK_SEL = 0,                        // CLK_SEL: Clock source selection:
                                         // 0h = Internal Oscillator
                                         // 1h = Not Applicable
                                         // 2h = Not Applicable
                                         // 3h = External Clock input

    .SPD_PWM_RANGE_SELECT = 0,           // SPD_PWM_RANGE_SELECT: Speed Input PWM frequency range selection:
                                         // 0h = 325 Hz to 95 kHz speed PWM input
                                         // 1h = 10 Hz to 325 Hz speed PWM input

    .DEV_MODE = 0,                       // DEV_MODE: Device mode selection:
                                         // 0h = Standby mode
                                         // 1h = Sleep mode

    .RESERVED = 0,                       // RESERVED: Reserved bits for future use or alignment

    .SSM_CONFIG = 0,                     // SSM_CONFIG: Special Function (SSM) enable:
                                         // 0h = Enable
                                         // 1h = Disable

    .STL_ENABLE = 0,                     // STL_ENABLE: Special Timing Logic (STL) enable:
                                         // 0h = Disable
                                         // 1h = Enable

    .INPUT_MAX_FREQUENCY = 0x2710,            // INPUT_MAX_FREQUENCY: Maximum frequency (in Hz) for frequency-based speed input:
                                         // Corresponds to 100% duty command.
                                         // DUTY_CMD (%) = (Applied Frequency / INPUT_MAX_FREQUENCY) * 100

    .PARITY = 0                          // PARITY: Parity bit for error detection:
                                         // 0h = No parity
                                         // 1h = Parity enabled
};



// Initialize the GD_CONFIG1 Register
GD_CONFIG1_REGISTER_MCT mctGdConfig1 = {
    .CSA_GAIN = 1, // Current Sense Amplifier (CSA) Gain
                   // 0h = 5 V/V gain
                   // 1h = 10 V/V gain
                   // 2h = 20 V/V gain
                   // 3h = 40 V/V gain
                   // Set to 0h for default 5 V/V gain.

    .RESERVED = 1, // Reserved bit
                   // Set to 0 as this bit is reserved and unused.

    .SEL_VDS_LVL = 0xF, // Select the VDS_OCP (Overcurrent Protection) Levels
                      // 0h = 0.06 V, 1h = 0.12 V, 2h = 0.18 V, 3h = 0.24 V,
                      // 4h = 0.30 V, 5h = 0.36 V, 6h = 0.42 V, 7h = 0.48 V,
                      // 8h = 0.60 V, 9h = 0.80 V, Ah = 1.00 V, Bh = 1.20 V,
                      // Ch = 1.40 V, Dh = 1.60 V, Eh = 1.80 V, Fh = 2.00 V
                      // Set to 0h for default 0.06 V.

    .RESERVED1 = 1, // Reserved bit
                    // Set to 0 as this bit is reserved and unused.

    .DIS_VDS_FLT = 0, // Disable VDS Fault
                      // 0h = Enable VDS OCP Fault (default)
                      // 1h = Disable VDS OCP Fault
                      // Set to 0h to enable VDS OCP Fault by default.

    .DIS_SNS_FLT = 0, // Disable Sense Fault
                      // 0h = Enable SNS OCP Fault (default)
                      // 1h = Disable SNS OCP Fault
                      // Set to 0h to enable SNS OCP Fault by default.

    .RESERVED2 = 0, // Reserved bits
                    // 5 bits reserved; set to 0 for safety and default.

    .OTS_AUTO_RECOVERY = 0, // OTS (Overtemperature Shutdown) Auto Recovery
                            // 0h = OTS Latched Fault (default)
                            // 1h = OTS Auto Recovery
                            // Set to 0h for latched fault behavior.

    .DIS_BST_FLT = 0, // Disable BST (Bootstrap) Fault
                      // 0h = Enable BST Fault (default)
                      // 1h = Disable BST Fault
                      // Set to 0h to enable BST Fault by default.

    .RESERVED3 = 1, // Reserved bit
                    // Set to 0 as this bit is reserved and unused.

    .VREF_SEL = 0, // Select CSA Configuration
                   // 0h = Uni-directional CSA (default)
                   // 1h = Bi-directional CSA
                   // Set to 0h for Uni-directional CSA configuration.

    .RESERVED4 = 0, // Reserved bit
                    // Set to 0 as this bit is reserved and unused.

    .RESERVED5 = 0, // Reserved bits
                    // 11 bits reserved; set to 0 for safety and default.

    .PARITY = 0    // Parity bit
                   // 0h = No parity (default)
                   // 1h = Parity enabled
                   // Used for error checking in data transmission, set to 0 for no parity.
};

// Initialize the GD_CONFIG2 Register
GD_CONFIG2_REGISTER_MCT mctGdConfig2 = {
    .RESERVED = 0, // Reserved bits
                   // 31 bits reserved; set to 0 for safety and default.

    .PARITY = 0    // Parity bit
                   // 0h = No parity (default)
                   // 1h = Parity enabled
                   // Used for error checking in data transmission, set to 0 for no parity.
};



// User Configure Settings 
uint32_t eeprom_configMct[24][2] = {
    {0x00000080, (uint32_t)&mctFoc_ISD_Config.raw_data}, // ISD_CONFIG
    {0x00000082, (uint32_t)&mctMotorStartup1.raw_data},  // MOTOR_STARTUP1     
    {0x00000084, (uint32_t)&mctMotorStartup2.raw_data},  // MOTOR_STARTUP2             
    {0x00000086, (uint32_t)&mctClosedLoop1.raw_data},    // CLOSED_LOOP1           
    {0x00000088, (uint32_t)&mctClosedLoop2.raw_data},    // CLOSED_LOOP2          	
    {0x0000008A, (uint32_t)&mctClosedLoop3.raw_data},    // CLOSED_LOOP3          
    {0x0000008C, (uint32_t)&mctClosedLoop4.raw_data},    // CLOSED_LOOP4      
    {0x0000008E, (uint32_t)&mctConstSpeed.raw_data},     // CONST_SPEED
    {0x00000090, (uint32_t)&mctConstPwr.raw_data},       // CONST_PWR  
    {0x00000092, (uint32_t)&mctFaultConfig1.raw_data},   // FAULT_CONFIG1
    {0x00000094, (uint32_t)&mctFaultConfig2.raw_data},   // FAULT_CONFIG2
    {0x00000096, (uint32_t)&mctDeg150TwoPhProfile.raw_data},   // 150_DEG_TWO_PH_PROFILE   
    {0x00000098, (uint32_t)&mctDeg150ThreePhProfile.raw_data}, // 150_DEG_THREE_PH_PROFILE
    {0x0000009A, (uint32_t)&mctRefProfiles1.raw_data},   // REF_PROFILES1         
    {0x0000009C, (uint32_t)&mctRefProfiles2.raw_data},   // REF_PROFILES2         
    {0x0000009E, (uint32_t)&mctRefProfiles3.raw_data},   // REF_PROFILES3         
    {0x000000A0, (uint32_t)&mctRefProfiles4.raw_data},   // REF_PROFILES4         
    {0x000000A2, (uint32_t)&mctRefProfiles5.raw_data},   // REF_PROFILES5         
    {0x000000A4, (uint32_t)&mctRefProfiles6.raw_data},   // REF_PROFILES6  		
    {0x000000A6, (uint32_t)&mctPinConfig1.raw_data},     // PIN_CONFIG1  
    {0x000000A8, (uint32_t)&mctPinConfig2.raw_data},     // PIN_CONFIG2 		
    {0x000000AA, (uint32_t)&mctDeviceConfig.raw_data},   // DEVICE_CONFIG		
    {0x000000AC, (uint32_t)&mctGdConfig1.raw_data},      // GD_CONFIG1
    {0x000000AE, (uint32_t)&mctGdConfig2.raw_data},      // GD_CONFIG2
};

// Default Configure Settings 
uint32_t default_eeprom_configMct[24][2] = {
    {0x00000080, 0x7F404D02},            // ISD_CONFIG
    {0x00000082, 0x6C9265B7},            // MOTOR_STARTUP1     
    {0x00000084, 0x332D3295},            // MOTOR_STARTUP2             
    {0x00000086, 0x1025E600},            // CLOSED_LOOP1           
    {0x00000088, 0x02A1A428},            // CLOSED_LOOP2          	
    {0x0000008A, 0x34C92001},            // CLOSED_LOOP3          
    {0x0000008C, 0x001AC953},            // CLOSED_LOOP4      
    {0x0000008E, 0x30010000},            // CONST_SPEED
    {0x00000090, 0x1F400640},            // CONST_PWR
    {0x00000092, 0x71783604},            // FAULT_CONFIG1
    {0x00000094, 0x7C85C00A},            // FAULT_CONFIG2
    {0x00000096, 0x24DB7200},            // 150_DEG_TWO_PH_PROFILE
    {0x00000098, 0x48DB6946},            // 150_DEG_THREE_PH_PROFILE
    {0x0000009A, 0x032184A6},            // REF_PROFILES1         
    {0x0000009C, 0x34C80AFC},            // REF_PROFILES2         
    {0x0000009E, 0x4787D70C},            // REF_PROFILES3         
    {0x000000A0, 0x000C9932},            // REF_PROFILES4         
    {0x000000A2, 0x1F6BF200},            // REF_PROFILES5         
    {0x000000A4, 0x00708000},            // REF_PROFILES6  		
    {0x000000A6, 0x20600002},            // PIN_CONFIG1  
    {0x000000A8, 0x3E0020AA},            // PIN_CONFIG2 		
    {0x000000AA, 0x27100008},            // DEVICE_CONFIG		
    {0x000000AC, 0x000600FC},            // GD_CONFIG1
    {0x000000AE, 0x00000000},            // GD_CONFIG2
};

 
  

bool setMctEEpromSettingsPtr(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*),bool (*i2cWrite32BitFunc)(uint8_t*, uint32_t),uint32_t settings[24][2]){
    unsigned int i;
  #define DEBUG_SET_MCT_EEPROM 1
	ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	};
 
	uint32_t temp=80; 
 
	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nRead MCT EEprom Value to Shadow Register");
	#endif
	controlAddress.op_rw=0;//write
	controlAddress.mem_addr=ALGO_CTRL1_REGISTER_ADDR;
	i2cWrite32BitFunc(controlAddress.raw_data8,0x40000000);

	delay(500);
	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nRead MCT Shadow Register");
	#endif
	controlAddress.op_rw=1;//Read
	// Read the initial EEPROM registers into pre_eeprom_write_regs array 
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=settings[i][0];
		i2cRead32BitFunc(controlAddress.raw_data8,&temp);
		#if DEBUG_SET_MCT_EEPROM 
		ddebug("\r\n i:%d regAddr:0x%X  Readvalue :0x%X",i,settings[i][0],temp);
		#endif
	} 
 	//return 0 ;

	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nWrite Default Value To MCT Shadow Register");
	#endif
	controlAddress.mem_addr=ALGO_CTRL1_REGISTER_ADDR;
	controlAddress.op_rw=0;//write
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=settings[i][0];
		while(!i2cWrite32BitFunc(controlAddress.raw_data8,*(uint32_t*)settings[i][1])){
				#if DEBUG_SET_MCT_EEPROM 
			ddebug("\r\nMCT Write EEprom ERROR" );
			#endif
		//	return false;
		}
		#if DEBUG_SET_MCT_EEPROM 
		ddebug("\r\n i:%d regAddr:0x%X  WriteValue :0x%X",i,settings[i][0],*(uint32_t*)settings[i][1]);
		#endif
	}
	delay(500);	

	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nRead MCT Shadow Register");
	#endif
	controlAddress.op_rw=1;//Read 
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=settings[i][0];
		i2cRead32BitFunc(controlAddress.raw_data8,&temp);
		if(temp!=*(uint32_t*)settings[i][1]){
			#if DEBUG_SET_MCT_EEPROM 
			ddebug("\r\nMCT Write EEprom Not Verified At: 0x%X Register",settings[i][0]);
			#endif
			return false;
		}
		#if DEBUG_SET_MCT_EEPROM 
		ddebug("\r\n i:%d regAddr:0x%X  Readvalue :0x%X",i,settings[i][0],temp);
		#endif
	}
	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nMCT Verfied Shadow Register");
 #endif
	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nWrite Shadow To EEprom Register");
	#endif
	controlAddress.op_rw=0;//write
	controlAddress.mem_addr=ALGO_CTRL1_REGISTER_ADDR;
	i2cWrite32BitFunc(controlAddress.raw_data8,0x8A500000);	
	delay(500);	
	//#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nMCT ImporT EEprom Setting Compelete Successfully");
	//#endif
return true;	
	
}
bool setMctEEpromSettings(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*),bool (*i2cWrite32BitFunc)(uint8_t*, uint32_t),uint32_t settings[24][2]){
    unsigned int i;
 
	ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	};
	
 #define DEBUG_SET_MCT_EEPROM 1
	uint32_t temp=80; 
	
	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nRead MCT EEprom Value to Shadow Register");
		#endif
	controlAddress.op_rw=0;//write
	controlAddress.mem_addr=ALGO_CTRL1_REGISTER_ADDR;
	if(!i2cWrite32BitFunc(controlAddress.raw_data8,0x40000000)){
		
			 #if DEBUG_SET_MCT_EEPROM 
			ddebug("\r\nMCT Write EEprom ERROR1" );
			#endif
		return 0;
	}

	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nRead MCT Shadow Register");
		#endif
	controlAddress.op_rw=1;//Read
	// Read the initial EEPROM registers into pre_eeprom_write_regs array 
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=settings[i][0];
		if(!i2cRead32BitFunc(controlAddress.raw_data8,&temp)){
		
			 #if DEBUG_SET_MCT_EEPROM 
			ddebug("\r\nMCT Read EEprom ERROR1" );
			#endif
		return 0;
	}
		#if DEBUG_SET_MCT_EEPROM 
		ddebug("\r\n i:%d regAddr:0x%X  Readvalue :0x%X",i,settings[i][0],temp);
	#endif
		}
	
	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nWrite Default Value To MCT Shadow Register");
	#endif
	//controlAddress.mem_addr=ALGO_CTRL1_REGISTER_ADDR;
	controlAddress.op_rw=0;//write
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=settings[i][0];
		i2cWrite32BitFunc(controlAddress.raw_data8,settings[i][1]);
		#if DEBUG_SET_MCT_EEPROM 
		ddebug("\r\n i:%d regAddr:0x%X  WriteValue :0x%X",i,settings[i][0],settings[i][1]);
		#endif
	}
	delay(500);	

	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nRead MCT Shadow Register");
	#endif
	controlAddress.op_rw=1;//Read 
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=settings[i][0];
		i2cRead32BitFunc(controlAddress.raw_data8,&temp);
		if(temp!=settings[i][1]){
			#if DEBUG_SET_MCT_EEPROM 
			ddebug("\r\nMCT Write EEprom Not Verified At: 0x%X Register",settings[i][0]);
			#endif
			return false;
		}
		#if DEBUG_SET_MCT_EEPROM 
		ddebug("\r\n i:%d regAddr:0x%X  Readvalue :0x%X",i,settings[i][0],temp);
		#endif
	}
	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nMCT Verfied Shadow Register");
 #endif
	#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nWrite Shadow To EEprom Register");
	#endif
	controlAddress.op_rw=0;//write
	controlAddress.mem_addr=ALGO_CTRL1_REGISTER_ADDR;
	i2cWrite32BitFunc(controlAddress.raw_data8,0x8A500000);	
	delay(500);	
	//#if DEBUG_SET_MCT_EEPROM 
	ddebug("\r\nMCT ImporT EEprom Setting Compelete Successfully");
	//#endif
return true;	
	
}


GATE_DRIVER_FAULT_STATUS_REGISTER_MCT getMctGateDriverFault(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	
	
	ControlWord24 controlAddress = {
	.op_rw = 1, // Read
	.crc_en = 0,
	.dlen = 1, // 32Bit
	.mem_sec = 0x0,
	.mem_page = 0x0,
	.mem_addr = GATE_DRIVER_FAULT_STATUS_REGISTER_ADDR,
	};
 
	GATE_DRIVER_FAULT_STATUS_REGISTER_MCT temp;
 
	if (i2cRead32BitFunc(controlAddress.raw_data8, &temp.raw_data)) {
			#if ALGO_VARIABLE_DEBUG
			ddebug("\r\nGATE_DRIVER_FAULT_STATUS 0x%X", temp.raw_data);
			#endif
 
	}else{
		
		ddebug("\r\nERROR READ: GATE_DRIVER_FAULT_STATUS");
	}
					
					
	return temp;
}

CONTROLLER_FAULT_STATUS_REGISTER_MCT getMctControllerFault(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	
	
	ControlWord24 controlAddress = {
	.op_rw = 1, // Read
	.crc_en = 0,
	.dlen = 1, // 32Bit
	.mem_sec = 0x0,
	.mem_page = 0x0,
	.mem_addr = CONTROLLER_FAULT_STATUS_REGISTER_ADDR,
	};
 
	CONTROLLER_FAULT_STATUS_REGISTER_MCT temp;
 
	if (i2cRead32BitFunc(controlAddress.raw_data8, &temp.raw_data)) {
			#if ALGO_VARIABLE_DEBUG
			ddebug("\r\nCONTROLLER_FAULT_STATUS 0x%X", temp.raw_data);
			#endif
 
	}else{
		
		ddebug("\r\nERROR READ:  CONTROLLER_FAULT_STATUS");
	}
					
					
	return temp;
}
SYS_STATUS1_REGISTER_MCT getMctSysStatus1(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	
	
	ControlWord24 controlAddress = {
	.op_rw = 1, // Read
	.crc_en = 0,
	.dlen = 1, // 32Bit
	.mem_sec = 0x0,
	.mem_page = 0x0,
	.mem_addr = SYS_STATUS1_REGISTER_ADDR,
	};
 
	SYS_STATUS1_REGISTER_MCT temp;
 
	if (i2cRead32BitFunc(controlAddress.raw_data8, &temp.raw_data)) {
			#if ALGO_VARIABLE_DEBUG
			ddebug("\r\nSYS_STATUS1 0x%X", temp.raw_data);
			#endif
 
	}else{
		
		ddebug("\r\nERROR READ: SYS_STATUS1");
	}
	// Represents the speed command in PWM/Analog/Frequency mode.
	// SPEED_CMD (%) = (SPEED_CMD / 32767) * 100%
	// This field provides a scaled value of the speed command, with the percentage calculated based on the 15-bit value				
	temp.speedCmd	=(float)((float)(temp.SPEED_CMD) / 32767.0f) * 100.0f;
	
	
	// Represents the applied DC voltage.
	// Input DC voltage (V) = VOLT_MAG / 10
	// This field provides a scaled value of the applied voltage, with the actual voltage calculated by dividing the value by 10.
	 temp.voltMag=(float)(temp.VOLT_MAG) / 10.0f;
	return temp;
}
SYS_STATUS2_REGISTER_MCT getMctSysStatus2(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	
	
	ControlWord24 controlAddress = {
	.op_rw = 1, // Read
	.crc_en = 0,
	.dlen = 1, // 32Bit
	.mem_sec = 0x0,
	.mem_page = 0x0,
	.mem_addr = SYS_STATUS2_REGISTER_ADDR,
	};
 
	SYS_STATUS2_REGISTER_MCT temp;
 
	if (i2cRead32BitFunc(controlAddress.raw_data8, &temp.raw_data)) {
			#if ALGO_VARIABLE_DEBUG
			ddebug("\r\nSYS_STATUS2 0x%X", temp.raw_data);
			#endif
 
	}else{
		
		ddebug("\r\nERROR READ: SYS_STATUS2");
	}
	// Speed output in electrical Hz, calculated as:
	// MOTOR_SPEED / 10
	// This field provides the current speed of the motor in Hertz.					
	temp.motorSpeedHz=temp.MOTOR_SPEED / 10;			


	temp.machineState=temp.STATE;
	
	return temp;
}
SYS_STATUS3_REGISTER_MCT getMctSysStatus3(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	
	
	ControlWord24 controlAddress = {
	.op_rw = 1, // Read
	.crc_en = 0,
	.dlen = 1, // 32Bit
	.mem_sec = 0x0,
	.mem_page = 0x0,
	.mem_addr = SYS_STATUS3_REGISTER_ADDR,
	};
 
	SYS_STATUS3_REGISTER_MCT temp;
 
	if (i2cRead32BitFunc(controlAddress.raw_data8, &temp.raw_data)) {
			#if ALGO_VARIABLE_DEBUG
			ddebug("\r\nSYS_STATUS3 0x%X", temp.raw_data);
			#endif
 
	}else{
		
		ddebug("\r\nERROR READ: SYS_STATUS3");
	}
				
 //Battery (input) power. Input Power (W) = DC_BATT_POW / 64
temp.dcBattPow=(float)temp.DC_BATT_POW/64.0f;
	
 //DC bus current. DC bus current (A) = DC_BUS_CURR / 256
temp.dcBusCurrent=(float)temp.DC_BUS_CURR/256.0f;

	
					
	return temp;
}
ALGO_CTRL1_REGISTER_MCT getAlgoCtrl1(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	
	
	ControlWord24 controlAddress = {
	.op_rw = 1, // Read
	.crc_en = 0,
	.dlen = 1, // 32Bit
	.mem_sec = 0x0,
	.mem_page = 0x0,
	.mem_addr = ALGO_CTRL1_REGISTER_ADDR,
	};
 
	ALGO_CTRL1_REGISTER_MCT temp;
 
	if (i2cRead32BitFunc(controlAddress.raw_data8, &temp.raw_data)) {
			#if ALGO_VARIABLE_DEBUG
			ddebug("\r\nALGO_CTRL1 0x%X", temp.raw_data);
			#endif
 
	}else{
		
		ddebug("\r\nERROR READ: ALGO_CTRL1");
	}
					
					
	return temp;
}
DEVICE_CONTROL_REGISTER_MCT getDeviceControl(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	
	
	ControlWord24 controlAddress = {
	.op_rw = 1, // Read
	.crc_en = 0,
	.dlen = 1, // 32Bit
	.mem_sec = 0x0,
	.mem_page = 0x0,
	.mem_addr = DEVICE_CTRL_REGISTER_ADDR,
	};
 
	DEVICE_CONTROL_REGISTER_MCT temp;
 
	if (i2cRead32BitFunc(controlAddress.raw_data8, &temp.raw_data)) {
			#if ALGO_VARIABLE_DEBUG
			ddebug("\r\nDEVICE_CTRL 0x%X", temp.raw_data);
			#endif
 
	}else{
		
		ddebug("\r\nERROR READ: DEVICE_CTRL");
	}
					
					
	return temp;
}




ALGORITHM_VARIABLES_REGISTER_MCT_Typedef readAlgorithmVariableRegisterMct(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*),ALGORITHM_VARIABLES_REGISTER_MCT registerAddress) {
    ControlWord24 controlAddress = {
        .op_rw = 1, // Read
        .crc_en = 0,
        .mem_sec = 0x0,
        .mem_page = 0x0,
        .mem_addr = registerAddress,
    };
 
		float MaximumPower=0;
		float MaximumSpeed=mctConstPwr.MAX_SPEED/16.0f;
		 		
		
		if(( mctConstPwr.MAX_POWER<=1023)&&(mctConstPwr.MAX_POWER>=0)){
			//Maximum power (W) =    MAX_POWER*10 mOhm /RSENSE            : {For MAX_POWER between 0 to 1023}. 
			MaximumPower= (mctConstPwr.MAX_POWER*10)/RSENSE;
		}else if(( mctConstPwr.MAX_POWER<=2047)&&(mctConstPwr.MAX_POWER>=1024)){ 
			//Maximum power (W) = (2*MAX_POWER - 1024)*10 mOhm / RSENSE   : {For MAX_POWER between 1024 to 2047}.
			MaximumPower=((2*mctConstPwr.MAX_POWER-1024)*10)/RSENSE;
		}
 
		#define ALGO_VARIABLE_DEBUG 0
    switch (registerAddress) {

        case INPUT_DUTY:
					controlAddress.dlen = 1; // 32Bit
					if (i2cRead32BitFunc(controlAddress.raw_data8, &algoVariable.INPUT_DUTY)) {

							algoVariable.dutyCyclePrecentage = (float)((float)algoVariable.INPUT_DUTY / 1073741824.0f) * 100.0f;
							#if ALGO_VARIABLE_DEBUG
							ddebug("\r\nINPUT_DUTY 0x%X   calc:%f", algoVariable.INPUT_DUTY,algoVariable.dutyCyclePrecentage);
							#endif
					}
				break;
				
				case CURRENT_DUTY:
					controlAddress.dlen = 1; // 32Bit
					if (i2cRead32BitFunc(controlAddress.raw_data8, &algoVariable.CURRENT_DUTY )) {
 
							algoVariable.currentDutyCyclePrecentage = (float)((float)algoVariable.CURRENT_DUTY  / 1073741824.0f) * 100.0f;
							#if ALGO_VARIABLE_DEBUG
							ddebug("\r\nCURRENT_DUTY 0x%X  calc:%f", algoVariable.CURRENT_DUTY,algoVariable.currentDutyCyclePrecentage );
							#endif
						
					}
				break;
				
				
				case SET_DUTY:
					controlAddress.dlen = 1; // 32Bit
					if (i2cRead32BitFunc(controlAddress.raw_data8, &algoVariable.SET_DUTY )) {
 
							algoVariable.setDutyCyclePrecentage = (float)((float)algoVariable.SET_DUTY  / 1073741824.0f) * 100.0f;
							#if ALGO_VARIABLE_DEBUG
							ddebug("\r\nSET_DUTY 0x%X  calc:%f", algoVariable.SET_DUTY,algoVariable.setDutyCyclePrecentage );
							#endif
						
					}
				break;
				
				
				case MOTOR_SPEED_PU:
					controlAddress.dlen = 1; // 32Bit
					if (i2cRead32BitFunc(controlAddress.raw_data8, &algoVariable.MOTOR_SPEED_PU)) {
							algoVariable.motorSpeedHz = (float)((float)algoVariable.MOTOR_SPEED_PU / 1073741824.0f) * MaximumSpeed;
							#if ALGO_VARIABLE_DEBUG
							ddebug("\r\nMOTOR_SPEED_PU 0x%X  calc:%f", algoVariable.MOTOR_SPEED_PU,algoVariable.motorSpeedHz);
							#endif
					}
				break;
				
				
				case DC_BUS_POWER_PU:
					controlAddress.dlen = 1; // 32Bit
					if (i2cRead32BitFunc(controlAddress.raw_data8, &algoVariable.DC_BUS_POWER_PU)) {
 
							algoVariable.dCBusPowerWatt = (float)((float)algoVariable.DC_BUS_POWER_PU / 1073741824.0f) * MaximumPower;
						
						
							#if ALGO_VARIABLE_DEBUG
							ddebug("\r\nMOTOR_BUSS_PWR_PU 0x%X  calc:%f", algoVariable.DC_BUS_POWER_PU,algoVariable.dCBusPowerWatt);
							#endif

					}
				break;
				
 
				
				
			}
		
		return algoVariable;
	}


MCT_ALL_FAULT_TYPE getMctAllFault(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	
	MCT_ALL_FAULT_TYPE temp; 
	
	
	return temp;
}
STATE_MACHINE_STATUS getMctState(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	SYS_STATUS2_REGISTER_MCT status2=getMctSysStatus2(i2cRead32BitFunc);
	return status2.machineState;
}
float getMctInputVoltage(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	SYS_STATUS1_REGISTER_MCT status1=getMctSysStatus1(i2cRead32BitFunc);
	return status1.voltMag;
}
float getMctCurrent(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	SYS_STATUS3_REGISTER_MCT status3=getMctSysStatus3(i2cRead32BitFunc);
	return status3.dcBusCurrent;
}
uint32_t getMctRpm(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){
	SYS_STATUS2_REGISTER_MCT status2=getMctSysStatus2(i2cRead32BitFunc);
	return status2.motorSpeedHz*16;
	
	
}
void printGateDriverFaultStatus(GATE_DRIVER_FAULT_STATUS_REGISTER_MCT status) {
    if (status.DRV_OFF) {
        ddebug("\r\nError: DRV Off state detected.");
    }
    if (status.GVDD_UV_FLT) {
        ddebug("\r\nError: GVDD undervoltage condition detected.");
    }
    if (status.BST_UV_FAULT) {
        ddebug("\r\nError: Bootstrap undervoltage condition detected.");
    }
    if (status.OCP_SNS_FAULT) {
        ddebug("\r\nError: Overcurrent condition detected by sense circuitry.");
    }
    if (status.OCP_VDS_FAULT) {
        ddebug("\r\nError: Overcurrent condition detected through VDS monitoring.");
    }
    if (status.DRIVER_FAULT) {
        ddebug("\r\nError: Gate Driver fault condition detected.");
    }
    if (status.PWR_ON == 0) {
        ddebug("\r\nError: Powerup condition detected.");
    }
}


void printControllerFaultStatus(CONTROLLER_FAULT_STATUS_REGISTER_MCT status) {
    if (!status.APP_RESET) {
        ddebug("\r\nError: App Reset Failed");
    }
    if (!status.STL_STATUS) {
        ddebug("\r\nError: STL Failed");
    }
    if (status.MTR_OVER_VOLTAGE) {
        ddebug("\r\nError: Motor Overvoltage Detected");
    }
    if (status.MTR_UNDER_VOLTAGE) {
        ddebug("\r\nError: Motor Undervoltage Detected");
    }
    if (status.LOCK_ILIMIT) {
        ddebug("\r\nError: Lock Current Limit Fault Detected");
    }
    if (status.CBC_ILIMIT) {
        ddebug("\r\nError: CBC Fault Detected");
    }
    if (status.MTR_LCK) {
        ddebug("\r\nError: Motor Lock Fault Detected");
    }
    if (!status.NO_MTR) {
        ddebug("\r\nError: Motor Fault Detected");
    }
    if (status.LOSS_OF_SYNC) {
        ddebug("\r\nError: Sync Loss Fault Detected");
    }
    if (status.ABN_SPEED) {
        ddebug("\r\nError: Abnormal Speed Fault Detected");
    }
    if (status.IPD_T1_FAULT) {
        ddebug("\r\nError: IPD T1 Fault Detected");
    }
    if (status.IPD_FREQ_FAULT) {
        ddebug("\r\nError: IPD Frequency Fault Detected");
    }
    if (status.CONTROLLER_FAULT) {
        ddebug("\r\nError: Controller Fault Detected");
    }
}


void printStateMachineStatus(STATE_MACHINE_STATUS status) {
    switch (status) {
        case MCT_SYSTEM_IDLE:
            ddebug("\r\nSystem is in Idle state");
            break;
        case MCT_MOTOR_START:
            ddebug("\r\nMotor is starting");
            break;
        case MCT_MOTOR_RUN:
            ddebug("\r\nMotor is running");
            break;
        case MCT_SYSTEM_INIT:
            ddebug("\r\nSystem is initializing");
            break;
        case MCT_MOTOR_IPD:
            ddebug("\r\nMotor is in Initial Position Detection (IPD)");
            break;
        case MCT_MOTOR_ALIGN:
            ddebug("\r\nMotor is aligning");
            break;
        case MCT_MOTOR_IDLE:
            ddebug("\r\nMotor is in idle state");
            break;
        case MCT_MOTOR_STOP:
            ddebug("\r\nMotor is stopping");
            break;
        case MCT_FAULT:
            ddebug("\r\nSystem is in a fault state");
            break;
        case MCT_MOTOR_DIRECTION:
            ddebug("\r\nMotor is determining direction");
            break;
        case MCT_HALL_ALIGN:
            ddebug("\r\nHall sensor alignment is in progress");
            break;
        case MCT_MOTOR_CALIBRATE:
            ddebug("\r\nMotor is calibrating");
            break;
        case MCT_MOTOR_DESCEL:
            ddebug("\r\nMotor is decelerating");
            break;
        case MCT_MOTOR_BRAKE:
            ddebug("\r\nMotor is braking");
            break;
        case MCT_N_A:
            ddebug("\r\nState not applicable");
            break;
        default:
            ddebug("\r\nUnknown state");
            break;
    }
}	
void printMctData(char* name,bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*)){

 
	
	GATE_DRIVER_FAULT_STATUS_REGISTER_MCT gateDriverFault= getMctGateDriverFault(i2cRead32BitFunc);
	CONTROLLER_FAULT_STATUS_REGISTER_MCT  controllerFault= getMctControllerFault(i2cRead32BitFunc);
	
	SYS_STATUS1_REGISTER_MCT status1=getMctSysStatus1(i2cRead32BitFunc);
	SYS_STATUS2_REGISTER_MCT status2=getMctSysStatus2(i2cRead32BitFunc);
	SYS_STATUS3_REGISTER_MCT status3=getMctSysStatus3(i2cRead32BitFunc);
	
	readAlgorithmVariableRegisterMct(i2cRead32BitFunc,INPUT_DUTY);
	readAlgorithmVariableRegisterMct(i2cRead32BitFunc,CURRENT_DUTY);
	readAlgorithmVariableRegisterMct(i2cRead32BitFunc,SET_DUTY);
	readAlgorithmVariableRegisterMct(i2cRead32BitFunc,MOTOR_SPEED_PU);
	readAlgorithmVariableRegisterMct(i2cRead32BitFunc,DC_BUS_POWER_PU);
	
	ddebug("\r\n***************************%s******************************* ",name);
 
	printStateMachineStatus(status2.machineState);
	ddebug("\r\n");
	printGateDriverFaultStatus(gateDriverFault);
	ddebug("\r\n");
	printControllerFaultStatus(controllerFault);
	ddebug("\r\n");
	ddebug("\r\nSpeed Cmd: %2.3f MotorSpdHz:%d  MotorSpdHzAlgo: %2.3f",status1.speedCmd,status2.motorSpeedHz,algoVariable.motorSpeedHz);
	ddebug("\r\nVoltMag: %2.3f DcBattPow: %2.3f  DcBusCurrent: %2.3f  busPowWatt: %2.3f",status1.voltMag,status3.dcBattPow,status3.dcBusCurrent,algoVariable.dCBusPowerWatt  );	
	ddebug("\r\nDutyCurrPrec:%2.3f DutySetPrec:%2.3f DutyPrec:%2.3f",algoVariable.currentDutyCyclePrecentage,algoVariable.setDutyCyclePrecentage,algoVariable.dutyCyclePrecentage);

	if(status2.motorSpeedHz>=280){
		setStarterDriveOff(true);
	}
}	
bool clearAllFault(bool (*i2cWrite32BitFunc)(uint8_t*, uint32_t)){
		ControlWord24 controlAddress={
	.op_rw=0,//write
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	.mem_addr=ALGO_CTRL1_REGISTER_ADDR
 
	};
	
	ALGO_CTRL1_REGISTER_MCT temp={.EXT_WD_STATUS_SET=0,.EEPROM_WRITE_ACCESS_KEY=0 ,.CLR_FLT_RETRY_COUNT=1,.CLR_FLT=1,.EEPROM_READ=0,.EEPROM_WRT=0,.RESERVED=0}; 
 
	return i2cWrite32BitFunc(controlAddress.raw_data8,temp.raw_data);
}

bool setMctSpeedPrecentage(bool (*i2cWrite32BitFunc)(uint8_t*, uint32_t),float precentage){
	ControlWord24 controlAddress={
	.op_rw=0,//write
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	.mem_addr=DEVICE_CTRL_REGISTER_ADDR
 
	};
	
	DEVICE_CONTROL_REGISTER_MCT temp={.OVERRIDE=1,.SPEED_CTRL=((precentage/100.0f)*32767),.RESERVED=0,.RESERVED1=0}; 
 
	return i2cWrite32BitFunc(controlAddress.raw_data8,temp.raw_data);
 
	
}
void printFinalData(void){
	
	ddebug(
		"\r\n={\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
			{%8X,%8X},\r\n\
		};",
		default_eeprom_configMct[0][0] ,default_eeprom_configMct[0][1],
		default_eeprom_configMct[1][0] ,default_eeprom_configMct[1][1],
		default_eeprom_configMct[2][0] ,default_eeprom_configMct[2][1],
		default_eeprom_configMct[3][0] ,default_eeprom_configMct[3][1],
		default_eeprom_configMct[4][0] ,default_eeprom_configMct[4][1],
		default_eeprom_configMct[5][0] ,default_eeprom_configMct[5][1],
		default_eeprom_configMct[6][0] ,default_eeprom_configMct[6][1],
		default_eeprom_configMct[7][0] ,default_eeprom_configMct[7][1],
		default_eeprom_configMct[8][0] ,default_eeprom_configMct[8][1],
		default_eeprom_configMct[9][0] ,default_eeprom_configMct[9][1],
		default_eeprom_configMct[10][0],default_eeprom_configMct[10][1],
		default_eeprom_configMct[11][0],default_eeprom_configMct[11][1],
		default_eeprom_configMct[12][0],default_eeprom_configMct[12][1],
		default_eeprom_configMct[13][0],default_eeprom_configMct[13][1],
		default_eeprom_configMct[14][0],default_eeprom_configMct[14][1],
		default_eeprom_configMct[15][0],default_eeprom_configMct[15][1],
		default_eeprom_configMct[16][0],default_eeprom_configMct[16][1],
		default_eeprom_configMct[17][0],default_eeprom_configMct[17][1],
		default_eeprom_configMct[18][0],default_eeprom_configMct[18][1],
		default_eeprom_configMct[19][0],default_eeprom_configMct[19][1],
		default_eeprom_configMct[20][0],default_eeprom_configMct[20][1],
		default_eeprom_configMct[21][0],default_eeprom_configMct[21][1],
		default_eeprom_configMct[22][0],default_eeprom_configMct[22][1],
		default_eeprom_configMct[23][0],default_eeprom_configMct[23][1]
		
	);
	
}
bool mctInit(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*),bool (*i2cWrite32BitFunc)(uint8_t*, uint32_t),void (*driveOff)(bool),uint32_t settings[24][2]){
	
	 
	setMctEEpromSettingsPtr(i2cRead32BitFunc,i2cWrite32BitFunc,eeprom_configMct);
//	setMctEEpromSettings(i2cRead32BitFunc,i2cWrite32BitFunc,default_eeprom_configMct);
	//driveOff(false);
	clearAllFault(i2cWrite32BitFunc);

	//STARTER_SET_SPEED_BLDC(0);
	//setMctEEpromSettings(i2cRead32BitFunc,i2cWrite32BitFunc,default_eeprom_configMct);
	 //setMctEEpromSettingsPtr(eeprom_configMct);
	//clearAllFault();
	//setSepDriveOff(false);
	//setStarterDriveOff(false);
	//setMctSpeedPrecentage(30);


	return true;
}