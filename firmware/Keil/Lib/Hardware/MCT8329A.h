#ifndef MCT8329A_H
#define MCT8329A_H

#include "main.h"
 
typedef enum {
                      
	MCT_SYSTEM_IDLE= 0x0, 
	MCT_MOTOR_START= 0x1, 
	MCT_MOTOR_RUN= 0x2, 
	MCT_SYSTEM_INIT= 0x3, 
	MCT_MOTOR_IPD= 0x4, 
	MCT_MOTOR_ALIGN= 0x5, 
	MCT_MOTOR_IDLE= 0x6,
	MCT_MOTOR_STOP= 0x7, 
	MCT_FAULT= 0x8, 
	MCT_MOTOR_DIRECTION= 0x9, 
	MCT_HALL_ALIGN= 0xA, 
	MCT_MOTOR_CALIBRATE= 0xC, 
	MCT_MOTOR_DESCEL= 0xD, 
	MCT_MOTOR_BRAKE= 0xE, 
	MCT_N_A= 0xF, 
	
} STATE_MACHINE_STATUS;

 

//################################################################################################################################
//*********************************************7.7 EEPROM (Non-Volatile) Register Map*********************************************
//################################################################################################################################


//*********************************************************************************************
//******************************Algorithm_Configuration Registers******************************
//*********************************************************************************************
//ISD_CONFIG_Register//QC
typedef struct {
    union {
        struct {
            uint32_t RESERVED              : 1;  // Reserved bit
            uint32_t MTR_STARTUP           : 2;  // R/W Reset: 0h
                                                // Motor start-up method:
                                                // 0h = Align
                                                // 1h = Double Align
                                                // 2h = IPD
                                                // 3h = Slow first cycle

            uint32_t RESYNC_MIN_THRESHOLD  : 3;  // R/W Reset: 0h
                                                // Minimum phase BEMF below which the motor is coasted instead of resync:
                                                // 0h = MIN_DUTY * DC_BUS_VOLTAGE
                                                // 1h = 300 mV
                                                // 2h = 400 mV
                                                // 3h = 500 mV
                                                // 4h = 600 mV
                                                // 5h = 800 mV
                                                // 6h = 1000 mV
                                                // 7h = 1250 mV

            uint32_t STARTUP_BRK_TIME      : 3;  // R/W Reset: 0h
                                                // Brake time when motor is stationary:
                                                // 0h = 1 ms
                                                // 1h = 10 ms
                                                // 2h = 25 ms
                                                // 3h = 50 ms
                                                // 4h = 100 ms
                                                // 5h = 250 ms
                                                // 6h = 500 ms
                                                // 7h = 1000 ms

            uint32_t HIZ_TIME              : 4;  // R/W Reset: 0h
                                                // Hi-Z time during MSS:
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

            uint32_t BRK_TIME              : 4;  // R/W Reset: 0h
                                                // Brake time during MSS:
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

            uint32_t RESERVED1             : 4;  // Reserved bit

            uint32_t BRK_MODE              : 1;  // R/W Reset: 0h
                                                // Brake mode:
                                                // 0h = All three low-side FETs turned ON
                                                // 1h = All three high-side FETs turned ON

            uint32_t STAT_DETECT_THR       : 3;  // R/W Reset: 0h
                                                // Stationary BEMF detect threshold, phase voltage scaled based on DYN_VOLT_SCALING_EN:
                                                // 0h = 5 mV
                                                // 1h = 10 mV
                                                // 2h = 15 mV
                                                // 3h = 20 mV
                                                // 4h = 25 mV
                                                // 5h = 30 mV
                                                // 6h = 50 mV
                                                // 7h = 100 mV

            uint32_t STAT_BRK_EN           : 1;  // R/W Reset: 0h
                                                // Enable or disable brake during stationary:
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t RESYNC_EN             : 1;  // R/W Reset: 0h
                                                // Resynchronization Enable:
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t RVS_DR_EN             : 1;  // R/W Reset: 0h
                                                // Reverse Drive Enable:
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t HIZ_EN                : 1;  // R/W Reset: 0h
                                                // Hi-Z enable during MSS:
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t BRAKE_EN              : 1;  // R/W Reset: 0h
                                                // Brake enable during MSS:
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t ISD_EN                : 1;  // R/W Reset: 0h
                                                // ISD Enable:
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t PARITY                : 1;  // R/W Reset: 0h
                                                // Parity bit
        };
        uint32_t raw_data;
    };
} ISD_CONFIG_REGISTER_MCT;


//MOTOR_STARTUP1_Register//QC
typedef struct {
    union {
        struct {
            uint32_t SLOW_FIRST_CYC_FREQ  : 4;  // Frequency of first cycle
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
	

            uint32_t IPD_REPEAT           : 2;  // Number of times IPD is executed:
                                                // 0h = 1 time
                                                // 1h = Average of 2 times
                                                // 2h = Average of 3 times
                                                // 3h = Average of 4 times

            uint32_t IPD_ADV_ANGLE        : 2;  // IPD advance angle:
                                                // 0h = 0�
                                                // 1h = 30�
                                                // 2h = 60�
                                                // 3h = 90�

            uint32_t IPD_CURR_THR         : 5;  // IPD current threshold (A) = (IPD_CURR_THR - Offset) / (CSA_GAIN * RSENSE).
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

            uint32_t IPD_CLK_FREQ         : 3;  // IPD clock frequency:
                                                // 0h = 50 Hz
                                                // 1h = 100 Hz
                                                // 2h = 250 Hz
                                                // 3h = 500 Hz
                                                // 4h = 1000 Hz
                                                // 5h = 2000 Hz
                                                // 6h = 5000 Hz
                                                // 7h = 10000 Hz

            uint32_t ALIGN_DUTY           : 2;  // Duty cycle limit during align:
                                                // 0h = 10 %
                                                // 1h = 25 %
                                                // 2h = 50 %
                                                // 3h = 100 %

            uint32_t ALIGN_CURR_THR       : 5;  // Align or slow first cycle current limit (% of BASE_CURRENT):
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

            uint32_t ALIGN_TIME           : 4;  // Align time:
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

            uint32_t ALIGN_RAMP_RATE      : 4;  // Align voltage ramp rate:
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

            uint32_t PARITY               : 1;  // Parity bit:
                                                // 0h = No parity
                                                // 1h = Parity enabled
        };
        uint32_t raw_data;
    };
} MOTOR_STARTUP1_REGISTER_MCT;
 
//MOTOR_STARTUP2_Register //QC
typedef struct {
    union {
        struct {
            uint32_t OL_HANDOFF_CYCLES     : 2;  // Open loop handoff cycles:
                                                // 0h = 3 cycles
                                                // 1h = 6 cycles
                                                // 2h = 12 cycles
                                                // 3h = 24 cycles

            uint32_t MIN_DUTY              : 4;  // Min operational duty cycle:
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

            uint32_t FIRST_CYCLE_FREQ_SEL  : 1;  // First cycle frequency during the Open Loop:
                                                // 0h = Defined by SLOW_FIRST_CYC_FREQ
                                                // 1h = 0 Hz

            uint32_t AUTO_HANDOFF          : 1;  // Auto handoff enable:
                                                // 0h = Disable Auto Handoff (use OPN_CL_HANDOFF_THR)
                                                // 1h = Enable Auto Handoff

            uint32_t OPN_CL_HANDOFF_THR    : 5;  // Open to closed loop handoff threshold:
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

            uint32_t OL_ACC_A2             : 5;  // Open loop acceleration A2:
                                                // 0h = 0.005 Hz/s�
                                                // 1h = 0.01 Hz/s�
                                                // 2h = 0.025 Hz/s�
                                                // 3h = 0.05 Hz/s�
                                                // 4h = 0.1 Hz/s�
                                                // 5h = 0.25 Hz/s�
                                                // 6h = 0.5 Hz/s�
                                                // 7h = 1 Hz/s�
                                                // 8h = 2.5 Hz/s�
                                                // 9h = 5 Hz/s�
                                                // Ah = 7.5 Hz/s�
                                                // Bh = 10 Hz/s�
                                                // Ch = 12.5 Hz/s�
                                                // Dh = 15 Hz/s�
                                                // Eh = 20 Hz/s�
                                                // Fh = 30 Hz/s�
                                                // 10h = 40 Hz/s�
                                                // 11h = 50 Hz/s�
                                                // 12h = 60 Hz/s�
                                                // 13h = 75 Hz/s�
                                                // 14h = 100 Hz/s�
                                                // 15h = 125 Hz/s�
                                                // 16h = 150 Hz/s�
                                                // 17h = 175 Hz/s�
                                                // 18h = 200 Hz/s�
                                                // 19h = 250 Hz/s�
                                                // 1Ah = 300 Hz/s�
                                                // 1Bh = 400 Hz/s�
                                                // 1Ch = 500 Hz/s�
                                                // 1Dh = 750 Hz/s�
                                                // 1Eh = 1000 Hz/s�
                                                // 1Fh = No Limit (32767 Hz/s�)

            uint32_t OL_ACC_A1             : 5;  // Open loop acceleration A1:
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

            uint32_t OL_ILIMIT             : 5;  // Open Loop current threshold:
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

            uint32_t OL_DUTY               : 3;  // Duty cycle limit during open loop:
                                                // 0h = 10%
                                                // 1h = 15%
                                                // 2h = 20%
                                                // 3h = 25%
                                                // 4h = 30%
                                                // 5h = 40%
                                                // 6h = 50%
                                                // 7h = 100%

            uint32_t PARITY                : 1;  // Parity bit:
                                                // 0h = No parity
                                                // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} MOTOR_STARTUP2_REGISTER_MCT;


//CLOSED_LOOP1_Register//QC
typedef struct {
    union {
        struct {
            uint32_t RESERVED1                : 1;  // Reserved bit

            uint32_t LD_ANGLE                 : 8;  // Lead Angle:
                                                    // Lead Angle (deg) = LD_ANGLE * 0.12

            uint32_t LD_ANGLE_POLARITY        : 1;  // Polarity of applied lead angle:
                                                    // 0h = Lag
                                                    // 1h = Lead

            uint32_t PWM_MODE                 : 1;  // PWM mode:
                                                    // 0h = Single Ended Mode
                                                    // 1h = Complementary Mode

            uint32_t PWM_MODUL                : 2;  // PWM modulation:
                                                    // 0h = High-Side Modulation
                                                    // 1h = Low-Side Modulation
                                                    // 2h = Mixed Modulation
                                                    // 3h = N/A

            uint32_t PWM_FREQ_OUT             : 5;  // Output PWM switching frequency:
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

            uint32_t CL_DEC                   : 5;  // Closed loop deceleration rate:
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

            uint32_t CL_DEC_CONFIG            : 1;  // Closed loop decel configuration:
                                                    // 0h = Closed loop deceleration defined by CL_DEC
                                                    // 1h = Closed loop deceleration defined by CL_ACC

            uint32_t CL_ACC                   : 5;  // Closed loop acceleration rate:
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

            uint32_t COMM_CONTROL             : 2;  // Trapezoidal commutation mode:
                                                    // 0h = 120� Commutation
                                                    // 1h = Variable commutation between 120� and 150�
                                                    // 2h = N/A
                                                    // 3h = N/A

            uint32_t PARITY                   : 1;  // Parity bit:
                                                    // 0h = No parity
                                                    // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CLOSED_LOOP1_REGISTER_MCT;

//CLOSED_LOOP2_Register//QC
typedef struct {
    union {
        struct {
            uint32_t INTEG_ZC_METHOD         : 1;  // Commutation method select:
                                                  // 0h = ZC based
                                                  // 1h = Integration based

            uint32_t OL_ILIMIT_CONFIG        : 1;  // Open loop current limit configuration:
                                                  // 0h = Open loop current limit defined by OL_ILIMIT
                                                  // 1h = Open loop current limit defined by CBC_ILIMIT

            uint32_t CBC_ILIMIT              : 5;  // Motor Run CBC current limit threshold:
                                                  // Motor Run current limit threshold (A) = (CBC_ILIMIT - Offset) / (CSA_GAIN * RSENSE).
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

            uint32_t AVS_EN                  : 1;  // AVS enable:
                                                  // 0h = Disable
                                                  // 1h = Enable

            uint32_t BRAKE_DUTY_THRESHOLD    : 3;  // Duty cycle threshold for BRAKE pin based low-side braking:
                                                  // 0h = Immediate
                                                  // 1h = 50%
                                                  // 2h = 25%
                                                  // 3h = 15%
                                                  // 4h = 10%
                                                  // 5h = 7.5%
                                                  // 6h = 5%
                                                  // 7h = 2.5%

            uint32_t ACT_SPIN_BRK_THR        : 3;  // Duty cycle threshold for motor stop using active spin down, low- and high-side braking:
                                                  // 0h = Immediate
                                                  // 1h = 50%
                                                  // 2h = 25%
                                                  // 3h = 15%
                                                  // 4h = 10%
                                                  // 5h = 7.5%
                                                  // 6h = 5%
                                                  // 7h = 2.5%

            uint32_t MTR_STOP_BRK_TIME       : 4;  // Brake time during motor stop when configured as Brake Mode:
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

            uint32_t MTR_STOP                : 3;  // Motor stop method:
                                                  // 0h = Hi-z
                                                  // 1h = Recirculation
                                                  // 2h = Low-side braking
                                                  // 3h = High-side braking
                                                  // 4h = Active spin down
                                                  // 5h = N/A
                                                  // 6h = N/A
                                                  // 7h = N/A

            uint32_t FG_BEMF_THR             : 3;  // FG output BEMF threshold, phase voltage scaled down based on DYN_VOLT_SCALING_EN:
                                                  // 0h = +/- 1 mV
                                                  // 1h = +/- 2 mV
                                                  // 2h = +/- 5 mV
                                                  // 3h = +/- 10 mV
                                                  // 4h = +/- 20 mV
                                                  // 5h = +/- 30 mV
                                                  // 6h = N/A
                                                  // 7h = N/A

            uint32_t DEAD_TIME_COMP          : 1;  // Closed Loop Power Control modes:
                                                  // 0h = Disable
                                                  // 1h = Enable

            uint32_t FG_DIV_FACTOR           : 4;  // FG division factor:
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

            uint32_t FG_SEL                  : 2;  // FG mode select:
                                                  // 0h = Output FG in open loop and closed loop
                                                  // 1h = Output FG in only closed loop
                                                  // 2h = Output FG in open loop for the first try
                                                  // 3h = N/A

            uint32_t PARITY                  : 1;  // Parity bit:
                                                  // 0h = No parity
                                                  // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CLOSED_LOOP2_REGISTER_MCT;


 
//CLOSED_LOOP3_Register//QC
typedef struct {
    union {
        struct {
            uint32_t DYN_DEGAUSS_EN          : 1;  // Dynamic degauss detection:
                                                  // 0h = Disable
                                                  // 1h = Enable

            uint32_t DEGAUSS_MAX_WIN         : 3;  // Maximum degauss window:
                                                  // 0h = 22.5�
                                                  // 1h = 10�
                                                  // 2h = 15�
                                                  // 3h = 18�
                                                  // 4h = 30�
                                                  // 5h = 37.5�
                                                  // 6h = 45�
                                                  // 7h = 60�

            uint32_t DYN_DGS_LOWER_LIM       : 2;  // Dynamic degauss voltage lower bound:
                                                  // 0h = 0.03 V
                                                  // 1h = 0.06 V
                                                  // 2h = 0.09 V
                                                  // 3h = 0.12 V

            uint32_t DYN_DGS_UPPER_LIM       : 2;  // Dynamic degauss voltage upper bound:
                                                  // 0h = (VM - 0.09) V
                                                  // 1h = (VM - 0.12) V
                                                  // 2h = (VM - 0.15) V
                                                  // 3h = (VM - 0.18) V

            uint32_t DYN_DGS_FILT_COUNT      : 3;  // Number of samples needed for dynamic degauss check:
                                                  // 0h = 3 samples
                                                  // 1h = 6 samples
                                                  // 2h = 9 samples
                                                  // 3h = 12 samples
                                                  // 4h = 15 samples
                                                  // 5h = 20 samples
                                                  // 6h = 30 samples
                                                  // 7h = 40 samples

            uint32_t BEMF_THRESHOLD1         : 6;  // BEMF threshold for integration-based commutation during rising floating phase voltage:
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

            uint32_t BEMF_THRESHOLD2         : 6;  // BEMF threshold for integration-based commutation during falling floating phase voltage:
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

            uint32_t INTEG_DUTY_THR_HIGH     : 2;  // Duty cycle above which commutation method switches from ZC to integration:
                                                  // 0h = 12%
                                                  // 1h = 15%
                                                  // 2h = 18%
                                                  // 3h = 20%

            uint32_t INTEG_DUTY_THR_LOW      : 2;  // Duty cycle below which commutation method switches from integration to ZC:
                                                  // 0h = 12%
                                                  // 1h = 15%
                                                  // 2h = 18%
                                                  // 3h = 20%

            uint32_t INTEG_CYCL_THR_HIGH     : 2;  // Number of BEMF samples per 30� above which commutation method switches from ZC to integration:
                                                  // 0h = 4 samples
                                                  // 1h = 6 samples
                                                  // 2h = 8 samples
                                                  // 3h = 10 samples

            uint32_t INTEG_CYCL_THR_LOW      : 2;  // Number of BEMF samples per 30� below which commutation method switches from integration to ZC:
                                                  // 0h = 3 samples
                                                  // 1h = 4 samples
                                                  // 2h = 6 samples
                                                  // 3h = 8 samples

            uint32_t PARITY                  : 1;  // Parity bit:
                                                  // 0h = No parity
                                                  // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CLOSED_LOOP3_REGISTER_MCT;


//CLOSED_LOOP4_Register//QC
typedef struct {
    union {
        struct {
            uint32_t FAST_BRK_DELTA           : 3;  // Fast deceleration exit speed delta:
                                                   // 0h = 0.5%
                                                   // 1h = 1%
                                                   // 2h = 1.5%
                                                   // 3h = 2%
                                                   // 4h = 2.5%
                                                   // 5h = 3%
                                                   // 6h = 4%
                                                   // 7h = 5%

            uint32_t FAST_DECEL_CURR_LIM      : 4;  // Deceleration current threshold:
                                                   // Fast Deceleration current limit upper threshold (A) = FAST_DECEL_CURR_LIM / (CSA_GAIN * RSENSE).
                                                   // This setting is applicable for VREF_SEL = BI-DIRECTIONAL CSA only.
                                                   // 0h = N/A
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

            uint32_t FAST_DECEL_EN            : 1;  // Fast deceleration enable:
                                                   // 0h = Disable
                                                   // 1h = Enable

            uint32_t DYNAMIC_BRK_CURR         : 1;  // Enable dynamic decrease in current limit during fast deceleration:
                                                   // 0h = Disable
                                                   // 1h = Enable

            uint32_t DYN_BRK_CURR_LOW_LIM     : 4;  // Fast deceleration dynamic current limit lower threshold:
                                                   // Deceleration current lower threshold (A) = DYN_BRK_CURR_LOW_LIM / (CSA_GAIN * RSENSE).
                                                   // This setting is applicable for VREF_SEL = BI-DIRECTIONAL CSA only.
                                                   // 0h = N/A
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

            uint32_t FAST_DEC_DUTY_THR        : 3;  // Fast deceleration duty threshold:
                                                   // 0h = 100%
                                                   // 1h = 95%
                                                   // 2h = 90%
                                                   // 3h = 85%
                                                   // 4h = 80%
                                                   // 5h = 75%
                                                   // 6h = 70%
                                                   // 7h = 65%

            uint32_t FAST_DEC_DUTY_WIN        : 3;  // Fast deceleration duty window:
                                                   // 0h = 0%
                                                   // 1h = 2.5%
                                                   // 2h = 5%
                                                   // 3h = 7.5%
                                                   // 4h = 10%
                                                   // 5h = 15%
                                                   // 6h = 20%
                                                   // 7h = 25%

            uint32_t WCOMP_BLANK_EN           : 1;  // Enable WCOMP blanking during fast deceleration:
                                                   // 0h = Disable
                                                   // 1h = Enable

            uint32_t FAST_DEC_DEG_TIME        : 2;  // Fast deceleration deglitch time:
                                                   // 0h = 2 탎
                                                   // 1h = 4 탎
                                                   // 2h = 8 탎
                                                   // 3h = 14 탎

            uint32_t RESERVED                 : 2;  // Reserved bit

            uint32_t RESERVED1                : 1;  // Reserved bit

            uint32_t AVS_NEG_CURR_LIMIT       : 3;  // AVS negative current limit:
                                                   // (AVS negative current limit (A) = (AVS_NEG_CURRENT_LIMIT * 3 / 4095) / (CSA_GAIN * RSENSE)).
                                                   // 0h = 0
                                                   // 1h = -60
                                                   // 2h = -40
                                                   // 3h = -30
                                                   // 4h = -20
                                                   // 5h = -10
                                                   // 6h = 15
                                                   // 7h = 30

            uint32_t AVS_LIMIT_HYST           : 1;  // AVS current hysteresis:
                                                   // (AVS positive current limit (A) = ((AVS_LIMIT_HYST + AVS_NEG_CURR_LIMIT) * 3 / 4095) / (CSA_GAIN * RSENSE)).
                                                   // 0h = 20
                                                   // 1h = 10

            uint32_t HIGH_RES_SAMP            : 1;  // Bandwidth of control loop:
                                                   // 0h = High bandwidth for control loop
                                                   // 1h = Low bandwidth for control loop

            uint32_t DYN_VOLT_SCALING_EN      : 1;  // Dynamic voltage scaling enable:
                                                   // 0h = Disable
                                                   // 1h = Enable

            uint32_t PARITY                   : 1;  // Parity bit:
                                                   // 0h = No parity
                                                   // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CLOSED_LOOP4_REGISTER_MCT;

// CONST_SPEED_REGISTER_MCT Definition//QC
typedef struct {
    union {
        struct {
            uint32_t CLOSED_LOOP_MODE  : 2;   // Closed Loop Mode
                                             // 0h = Disabled
                                             // 1h = Speed Loop
                                             // 2h = Power Loop
                                             // 3h = Reserved
                                             // This field selects the mode of operation for the closed loop. It can be disabled, set to control speed, or set to control power.

            uint32_t SPD_POWER_V_MIN   : 3;   // Lower Saturation Limit for Speed/Power Loop
                                             // 0h = 0 %
                                             // 1h = 2.5 %
                                             // 2h = 5 %
                                             // 3h = 7.5 %
                                             // 4h = 10 %
                                             // 5h = 15 %
                                             // 6h = 20 %
                                             // 7h = 25 %
                                             // This field sets the minimum saturation limit for the speed or power loop, defined as a percentage.

            uint32_t SPD_POWER_V_MAX   : 3;   // Upper Saturation Limit for Speed/Power Loop
                                             // 0h = 100 %
                                             // 1h = 95 %
                                             // 2h = 90 %
                                             // 3h = 85 %
                                             // 4h = 80 %
                                             // 5h = 75 %
                                             // 6h = 70 %
                                             // 7h = 65 %
                                             // This field sets the maximum saturation limit for the speed or power loop, defined as a percentage.

            uint32_t SPD_POWER_KI      : 12;  // Speed/Power Loop Integral Gain (Ki)
                                             // Ki = SPD_POWER_KI / 1000000
                                             // This field specifies the integral gain for the speed or power loop, which is used in the loop's PI controller.

            uint32_t SPD_POWER_KP      : 10;  // Speed/Power Loop Proportional Gain (Kp)
                                             // Kp = SPD_POWER_KP / 10000
                                             // This field specifies the proportional gain for the speed or power loop, used in the loop's PI controller.

            uint32_t RESERVED          : 1;   // RESERVED
                                             // Reserved for future use, should be set to 0.

            uint32_t PARITY            : 1;   // Parity Bit
                                             // 0h = No parity
                                             // 1h = Parity enabled
                                             // This bit enables parity checking for the register data.
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CONST_SPEED_REGISTER_MCT;

//CONST_PWR_REGISTER //QC
typedef struct {
    union {
        struct {
            uint32_t CONST_POWER_MODE          : 2;  // Input power regulation mode
                                                    // 0h = Voltage Control mode
                                                    // 1h = Closed Loop Power Control
                                                    // 2h = Power Limit Control
                                                    // 3h = Reserved

            uint32_t CONST_POWER_LIMIT_HYST    : 2;  // Hysteresis for input power regulation (% of MAX_POWER).
                                                    // Loop regulates power to reference only if the new reference
                                                    // exceeds CONST_POWER_LIMIT_HYST.
                                                    // 0h = 5 %
                                                    // 1h = 7.5 %
                                                    // 2h = 10 %
                                                    // 3h = 12.5 %

            uint32_t MAX_POWER                 : 11; // Maximum power (W).
                                                    // Calculation: 
                                                    // MAX_POWER < 1024: MAX_POWER * 10 mOhm / RSENSE
                                                    // MAX_POWER >= 1024: (2 * MAX_POWER - 1024) * 10 mOhm / RSENSE

            uint32_t MAX_SPEED                 : 16;  // Maximum Speed (Hz).
                                                    // Calculation: MAX_SPEED / 16

            uint32_t PARITY                    : 1;  // Parity bit
                                                    // 0h = No parity
                                                    // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CONST_PWR_REGISTER_MCT;

 
//150� Two-Phase Profile Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t RESERVED1         : 7;  // Reserved bits

            uint32_t TWOPH_STEP7       : 3;  // 150� modulation, Two-phase - step duty - 7
                                             // 0h = 0%
                                             // 1h = 50%
                                             // 2h = 75%
                                             // 3h = 83.75%
                                             // 4h = 87.5%
                                             // 5h = 93.75%
                                             // 6h = 97.5%
                                             // 7h = 99%

            uint32_t TWOPH_STEP6       : 3;  // 150� modulation, Two-phase - step duty - 6
                                             // 0h = 0%
                                             // 1h = 50%
                                             // 2h = 75%
                                             // 3h = 83.75%
                                             // 4h = 87.5%
                                             // 5h = 93.75%
                                             // 6h = 97.5%
                                             // 7h = 99%

            uint32_t TWOPH_STEP5       : 3;  // 150� modulation, Two-phase - step duty - 5
                                             // 0h = 0%
                                             // 1h = 50%
                                             // 2h = 75%
                                             // 3h = 83.75%
                                             // 4h = 87.5%
                                             // 5h = 93.75%
                                             // 6h = 97.5%
                                             // 7h = 99%

            uint32_t TWOPH_STEP4       : 3;  // 150� modulation, Two-phase - step duty - 4
                                             // 0h = 0%
                                             // 1h = 50%
                                             // 2h = 75%
                                             // 3h = 83.75%
                                             // 4h = 87.5%
                                             // 5h = 93.75%
                                             // 6h = 97.5%
                                             // 7h = 99%

            uint32_t TWOPH_STEP3       : 3;  // 150� modulation, Two-phase - step duty - 3
                                             // 0h = 0%
                                             // 1h = 50%
                                             // 2h = 75%
                                             // 3h = 83.75%
                                             // 4h = 87.5%
                                             // 5h = 93.75%
                                             // 6h = 97.5%
                                             // 7h = 99%

            uint32_t TWOPH_STEP2       : 3;  // 150� modulation, Two-phase - step duty - 2
                                             // 0h = 0%
                                             // 1h = 50%
                                             // 2h = 75%
                                             // 3h = 83.75%
                                             // 4h = 87.5%
                                             // 5h = 93.75%
                                             // 6h = 97.5%
                                             // 7h = 99%

            uint32_t TWOPH_STEP1       : 3;  // 150� modulation, Two-phase - step duty - 1
                                             // 0h = 0%
                                             // 1h = 50%
                                             // 2h = 75%
                                             // 3h = 83.75%
                                             // 4h = 87.5%
                                             // 5h = 93.75%
                                             // 6h = 97.5%
                                             // 7h = 99%

            uint32_t TWOPH_STEP0       : 3;  // 150� modulation, Two-phase - step duty - 0
                                             // 0h = 0%
                                             // 1h = 50%
                                             // 2h = 75%
                                             // 3h = 83.75%
                                             // 4h = 87.5%
                                             // 5h = 93.75%
                                             // 6h = 97.5%
                                             // 7h = 99%

            uint32_t PARITY            : 1;  // Parity bit
                                             // 0h = No parity
                                             // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} DEG_150_TWO_PH_PROFILE_REGISTER_MCT;


//150� Three-Phase Profile Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t RESERVED                : 5;  // Reserved bits

            uint32_t LEAD_ANGLE_150DEG_ADV   : 2;  // Angle advance for 150� modulation
                                                  // 0h = 0�
                                                  // 1h = 5�
                                                  // 2h = 10�
                                                  // 3h = 15�

            uint32_t THREEPH_STEP7           : 3;  // 150� modulation, Three-phase - step duty - 7
                                                  // 0h = 0%
                                                  // 1h = 50%
                                                  // 2h = 75%
                                                  // 3h = 83.75%
                                                  // 4h = 87.5%
                                                  // 5h = 93.75%
                                                  // 6h = 97.5%
                                                  // 7h = 99%

            uint32_t THREEPH_STEP6           : 3;  // 150� modulation, Three-phase - step duty - 6
                                                  // 0h = 0%
                                                  // 1h = 50%
                                                  // 2h = 75%
                                                  // 3h = 83.75%
                                                  // 4h = 87.5%
                                                  // 5h = 93.75%
                                                  // 6h = 97.5%
                                                  // 7h = 99%

            uint32_t THREEPH_STEP5           : 3;  // 150� modulation, Three-phase - step duty - 5
                                                  // 0h = 0%
                                                  // 1h = 50%
                                                  // 2h = 75%
                                                  // 3h = 83.75%
                                                  // 4h = 87.5%
                                                  // 5h = 93.75%
                                                  // 6h = 97.5%
                                                  // 7h = 99%

            uint32_t THREEPH_STEP4           : 3;  // 150� modulation, Three-phase - step duty - 4
                                                  // 0h = 0%
                                                  // 1h = 50%
                                                  // 2h = 75%
                                                  // 3h = 83.75%
                                                  // 4h = 87.5%
                                                  // 5h = 93.75%
                                                  // 6h = 97.5%
                                                  // 7h = 99%

            uint32_t THREEPH_STEP3           : 3;  // 150� modulation, Three-phase - step duty - 3
                                                  // 0h = 0%
                                                  // 1h = 50%
                                                  // 2h = 75%
                                                  // 3h = 83.75%
                                                  // 4h = 87.5%
                                                  // 5h = 93.75%
                                                  // 6h = 97.5%
                                                  // 7h = 99%

            uint32_t THREEPH_STEP2           : 3;  // 150� modulation, Three-phase - step duty - 2
                                                  // 0h = 0%
                                                  // 1h = 50%
                                                  // 2h = 75%
                                                  // 3h = 83.75%
                                                  // 4h = 87.5%
                                                  // 5h = 93.75%
                                                  // 6h = 97.5%
                                                  // 7h = 99%

            uint32_t THREEPH_STEP1           : 3;  // 150� modulation, Three-phase - step duty - 1
                                                  // 0h = 0%
                                                  // 1h = 50%
                                                  // 2h = 75%
                                                  // 3h = 83.75%
                                                  // 4h = 87.5%
                                                  // 5h = 93.75%
                                                  // 6h = 97.5%
                                                  // 7h = 99%

            uint32_t THREEPH_STEP0           : 3;  // 150� modulation, Three-phase - step duty - 0
                                                  // 0h = 0%
                                                  // 1h = 50%
                                                  // 2h = 75%
                                                  // 3h = 83.75%
                                                  // 4h = 87.5%
                                                  // 5h = 93.75%
                                                  // 6h = 97.5%
                                                  // 7h = 99%

            uint32_t PARITY                  : 1;  // Parity bit
                                                  // 0h = No parity
                                                  // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} DEG_150_THREE_PH_PROFILE_REGISTER_MCT;


//REF_PROFILES1 Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t DUTY_A              : 5;  // 5 MSB bits for Duty Cycle A.
                                               // Duty Cycle A (%) = {(DUTY_A / 255) * 100}

            uint32_t DUTY_CLAMP1         : 8;  // DUTY_CLAMP1 Configuration.
                                               // Duty Cycle for clamping speed (%) = {(DUTY_CLAMP1 / 255) * 100}

            uint32_t DUTY_OFF1           : 8;  // DUTY_OFF1 Configuration.
                                               // Turn Off Duty Cycle (%) = {(DUTY_OFF1 / 255) * 100}

            uint32_t DUTY_ON1            : 8;  // DUTY_ON1 Configuration.
                                               // Turn On Duty Cycle (%) = {(DUTY_ON1 / 255) * 100}

            uint32_t REF_PROFILE_CONFIG  : 2;  // Reference Profile Configuration
                                               // 0h = Duty Control Mode
                                               // 1h = Linear Mode
                                               // 2h = Staircase Mode
                                               // 3h = Forward Reverse Mode

            uint32_t PARITY              : 1;  // Parity bit
                                               // 0h = No parity
                                               // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES1_REGISTER_MCT;

//REF_PROFILES2 Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t DUTY_E              : 4;  // 4 MSB bits for Duty Cycle E.
                                               // Duty Cycle E (%) = {(DUTY_E / 255) * 100}

            uint32_t DUTY_D              : 8;  // DUTY_D Configuration.
                                               // Duty Cycle D (%) = {(DUTY_D / 255) * 100}

            uint32_t DUTY_C              : 8;  // DUTY_C Configuration.
                                               // Duty Cycle C (%) = {(DUTY_C / 255) * 100}

            uint32_t DUTY_B              : 8;  // DUTY_B Configuration.
                                               // Duty Cycle B (%) = {(DUTY_B / 255) * 100}

            uint32_t DUTY_A              : 3;  // 3 LSB bits for Duty Cycle A.
                                               // Duty Cycle A (%) = {(DUTY_A / 255) * 100}

            uint32_t PARITY              : 1;  // Parity bit
                                               // 0h = No parity
                                               // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES2_REGISTER_MCT;



//REF_PROFILES3 Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t RESERVED          : 1;  // Reserved bit

            uint32_t STEP_HYST_BAND     : 2;  // Hysteresis band used for step changes
                                              // 0h = 0%
                                              // 1h = 2%
                                              // 2h = 4%
                                              // 3h = 6%

            uint32_t DUTY_CLAMP2        : 8;  // DUTY_CLAMP2 Configuration.
                                              // Duty Cycle for clamping speed (%) = {(DUTY_CLAMP2 / 255) * 100}

            uint32_t DUTY_OFF2          : 8;  // DUTY_OFF2 Configuration.
                                              // Turn Off Duty Cycle (%) = {(DUTY_OFF2 / 255) * 100}

            uint32_t DUTY_ON2           : 8;  // DUTY_ON2 Configuration.
                                              // Turn On Duty Cycle (%) = {(DUTY_ON2 / 255) * 100}

            uint32_t DUTY_E             : 4;  // 4 LSB bits for Duty Cycle E.
                                              // Duty Cycle E (%) = {(DUTY_E / 255) * 100}

            uint32_t PARITY             : 1;  // Parity bit
                                              // 0h = No parity
                                              // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES3_REGISTER_MCT;


 
//REF_PROFILES4 Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t REF_B           : 7;  // 7 MSB bits for REF_B configuration.
                                           // REF_B (%) = {(REF_B / 255) * 100}

            uint32_t REF_A           : 8;  // REF_A configuration.
                                           // REF_A (%) = {(REF_A / 255) * 100}

            uint32_t REF_CLAMP1      : 8;  // REF_CLAMP1 configuration.
                                           // Clamp REF (%) = {(REF_CLAMP1 / 255) * 100}

            uint32_t REF_OFF1        : 8;  // Turn off REF configuration.
                                           // Turn off REF (%) = {(REF_OFF1 / 255) * 100}

            uint32_t PARITY          : 1;  // Parity bit
                                           // 0h = No parity
                                           // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES4_REGISTER_MCT;



 
//REF_PROFILES5 Register Definition//QC
typedef struct {
    union {
        struct {
 

					uint32_t RESERVED           : 6;  // RESERVED


					uint32_t REF_E              : 8;  // REF E Configuration. REF E% = {(REF_E/255)*100}.


					uint32_t REF_D              : 8;  // REF D configuration. REF D % = {(REF_D/255)*100}.


					uint32_t REF_C              : 8;  // REF C configuration. REF C % = {(REF_A/255)*100}.


					uint32_t REF_B              : 1;  // 1 LSB of REF_B configuration. REF B% = {(REF_B/255)*100}.


					uint32_t PARITY             : 1;  // Parity bit
																					 // 0h = No parity
																					 // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES5_REGISTER_MCT;


 
//REF_PROFILES6 Register Definition//QC
typedef struct {
    union {
        struct {
 
 
					
					uint32_t  RESERVED            : 15;  // RESERVED
					
					
					uint32_t REF_CLAMP2           : 8;  // Clamp REF Configuration. Clamp REF % ={(REF_CLAMP2/255)*100}.
					
					
					uint32_t REF_OFF2             : 8;  // Turn off REF Configuration. Turn off REF % ={(REF_OFF2/255)*100}
								
					
          uint32_t PARITY               : 1;  // Parity bit
                                               // 0h = No parity
                                               // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES6_REGISTER_MCT;



//*********************************************************************************************
//********************************FAULT_CONFIGURATION Registers********************************
//*********************************************************************************************
//FAULT_CONFIG1 Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t LCK_RETRY            : 3;  // Lock retry time
                                               // 0h = 100 ms
                                               // 1h = 500 ms
                                               // 2h = 1000 ms
                                               // 3h = 2000 ms
                                               // 4h = 3000 ms
                                               // 5h = 5000 ms
                                               // 6h = 7500 ms
                                               // 7h = 10000 ms

            uint32_t MTR_LCK_MODE         : 4;  // Motor lock mode
                                               // 0h = Motor lock detection causes latched fault; nFAULT active; Gate driver is tristated
                                               // 1h = Motor lock detection causes latched fault; nFAULT active; Gate driver is in recirculation mode
                                               // 2h = Motor lock detection causes latched fault; nFAULT active; Gate driver is in high-side brake mode (All high-side FETs are turned ON)
                                               // 3h = Motor lock detection causes latched fault; nFAULT active; Gate driver is in low-side brake mode (All low-side FETs are turned ON)
                                               // 4h = Automatic recovery after tLCK_RETRY; Gate driver is tristated
                                               // 5h = Automatic recovery after tLCK_RETRY; Gate driver is in recirculation mode
                                               // 6h = Automatic recovery after tLCK_RETRY; Gate driver is in high-side brake mode (All high-side FETs are turned ON)
                                               // 7h = Automatic recovery after tLCK_RETRY; Gate driver is in low-side brake mode (All low-side FETs are turned ON)
                                               // 8h = Motor lock detection is in report only but no action is taken
                                               // 9h to Fh = Motor lock detection is disabled

            uint32_t RESERVED            : 1;  // Reserved

            uint32_t CBC_RETRY_PWM_CYC   : 3;  // Number of PWM cycles for CBC current limit to retry
                                               // 0h = 0
                                               // 1h = 1
                                               // 2h = 2
                                               // 3h = 3
                                               // 4h = 4
                                               // 5h = 5
                                               // 6h = 6
                                               // 7h = 7

            uint32_t LOCK_ILIMIT_DEG     : 4;  // Lock detection current limit deglitch time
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

            uint32_t LOCK_ILIMIT_MODE    : 4;  // Lock detection current limit mode
                                               // 0h = Ilimit lock detection causes latched fault; nFAULT active; Gate driver is tristated
                                               // 1h = Ilimit lock detection causes latched fault; nFAULT active; Gate driver is in recirculation mode
                                               // 2h = Ilimit lock detection causes latched fault; nFAULT active; Gate driver is in high-side brake mode (All high-side FETs are turned ON)
                                               // 3h = Ilimit lock detection causes latched fault; nFAULT active; Gate driver is in low-side brake mode (All low-side FETs are turned ON)
                                               // 4h = Automatic recovery after tLCK_RETRY; Gate driver is tristated
                                               // 5h = Automatic recovery after tLCK_RETRY; Gate driver is in recirculation mode
                                               // 6h = Automatic recovery after tLCK_RETRY; Gate driver is in high-side brake mode (All high-side FETs are turned ON)
                                               // 7h = Automatic recovery after tLCK_RETRY; Gate driver is in low-side brake mode (All low-side FETs are turned ON)
                                               // 8h = Ilimit lock detection is in report only but no action is taken
                                               // 9h to Fh = Ilimit lock detection is disabled

            uint32_t LOCK_ILIMIT         : 5;  // Lock current threshold
                                               // (Lock current threshold (A) = Lock_CURR_THR / CSA_GAIN * RSHUNT)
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
                                               // 1Bh = 2.7 V
                                               // 1Ch to 1Fh = N/A

            uint32_t CBC_ILIMIT_MODE     : 4;  // Cycle by cycle current limit mode
                                               // This mode is applied for CBC_ILIMIT, OL_ILIMT, ALIGN_ILIMIT
                                               // 0h = Automatic recovery next PWM cycle; nFAULT active; driver is in recirculation mode
                                               // 1h = Automatic recovery next PWM cycle; nFAULT inactive; driver is in recirculation mode
                                               // 2h = Automatic recovery if current < ILIMIT; nFAULT active; driver is in recirculation mode (Only available with high-side modulation)
                                               // 3h = Automatic recovery if current < ILIMIT; nFAULT inactive; driver is in recirculation mode (Only available with high-side modulation)
                                               // 4h = Automatic recovery after CBC_RETRY_PWM_CYC; nFAULT active; driver is in recirculation mode
                                               // 5h = Automatic recovery after CBC_RETRY_PWM_CYC; nFAULT inactive; driver is in recirculation mode
                                               // 6h = Current > ILIMIT is report only but no action is taken
                                               // 7h to Fh = Cycle by Cycle limit is disabled

            uint32_t NO_MTR_DEG_TIME     : 3;  // No motor detect deglitch time
                                               // 0h = 1 ms
                                               // 1h = 10 ms
                                               // 2h = 25 ms
                                               // 3h = 50 ms
                                               // 4h = 100 ms
                                               // 5h = 250 ms
                                               // 6h = 500 ms
                                               // 7h = 1000 ms

            uint32_t PARITY             : 1;  // Parity bit
                                               // 0h = No parity
                                               // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} FAULT_CONFIG1_REGISTER_MCT;

//FAULT_CONFIG2 Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t ZERO_DUTY_THR            : 2;  // Duty cycle below which target speed is zero
                                                // 0h = 0%
                                                // 1h = 1%
                                                // 2h = 2.0%
                                                // 3h = 2.5%

            uint32_t ABN_LOCK_SPD_RATIO       : 2;  // Ratio of electrical speed between two consecutive cycles above
                                                // which abnormal speed lock fault is triggered
                                                // 0h = 2
                                                // 1h = 4
                                                // 2h = 6
                                                // 3h = 8

            uint32_t LOCK_MIN_SPEED           : 3;  // Speed below which lock fault is triggered
                                                // 0h = 0.5 Hz
                                                // 1h = 1 Hz
                                                // 2h = 2 Hz
                                                // 3h = 3 Hz
                                                // 4h = 5 Hz
                                                // 5h = 10 Hz
                                                // 6h = 15 Hz
                                                // 7h = 25 Hz

            uint32_t AUTO_RETRY_TIMES         : 3;  // Number of automatic retry attempts for LOCK faults
                                                // 0h = No Limit
                                                // 1h = 2
                                                // 2h = 3
                                                // 3h = 5
                                                // 4h = 7
                                                // 5h = 10
                                                // 6h = 15
                                                // 7h = 20

            uint32_t MIN_VM_MOTOR             : 3;  // Minimum voltage for running motor
                                                // 0h = No Limit
                                                // 1h = 5.0 V
                                                // 2h = 6.0 V
                                                // 3h = 7.0 V
                                                // 4h = 8.0 V
                                                // 5h = 10.0 V
                                                // 6h = 12.0 V
                                                // 7h = 15.0 V

            uint32_t MIN_VM_MODE              : 1;  // Minimum voltage mode
                                                // 0h = Latch on Undervoltage
                                                // 1h = Automatic clear if voltage in bounds

            uint32_t MAX_VM_MOTOR             : 3;  // Maximum voltage for running motor
                                                // 0h = No Limit
                                                // 1h = 10.0 V
                                                // 2h = 15.0 V
                                                // 3h = 22.0 V
                                                // 4h = 32.0 V
                                                // 5h = 40.0 V
                                                // 6h = 50.0 V
                                                // 7h = 60.0 V

            uint32_t MAX_VM_MODE              : 1;  // Maximum voltage mode
                                                // 0h = Latch on Overvoltage
                                                // 1h = Automatic clear if voltage in bounds

            uint32_t NO_MTR_THR              : 3;  // Lock current threshold
                                                // (Lock current threshold (A) = Lock_CURR_THR / (CSA_GAIN * RSENSE))
                                                // 0h = 0.005 V
                                                // 1h = 0.0075 V
                                                // 2h = 0.010 V
                                                // 3h = 0.0125 V
                                                // 4h = 0.020 V
                                                // 5h = 0.025 V
                                                // 6h = 0.030 V
                                                // 7h = 0.040 V

            uint32_t LOSS_SYNC_TIMES          : 3;  // Number of times sync lost for loss of sync lock fault
                                                // 0h = Trigger after losing sync 2 times
                                                // 1h = Trigger after losing sync 3 times
                                                // 2h = Trigger after losing sync 4 times
                                                // 3h = Trigger after losing sync 5 times
                                                // 4h = Trigger after losing sync 6 times
                                                // 5h = Trigger after losing sync 7 times
                                                // 6h = Trigger after losing sync 8 times
                                                // 7h = Trigger after losing sync 9 times

            uint32_t LOCK_ABN_SPEED           : 4;  // Abnormal speed lock threshold
                                                // 0h = 250 Hz
                                                // 1h = 500 Hz
                                                // 2h = 750 Hz
                                                // 3h = 1000 Hz
                                                // 4h = 1250 Hz
                                                // 5h = 1500 Hz
                                                // 6h = 1750 Hz
                                                // 7h = 2000 Hz
                                                // 8h = 2250 Hz
                                                // 9h = 2500 Hz
                                                // Ah = 2750 Hz
                                                // Bh = 3000 Hz
                                                // Ch = 3250 Hz
                                                // Dh = 3500 Hz
                                                // Eh = 3750 Hz
                                                // Fh = 4000 Hz

            uint32_t NO_MOTOR_EN             : 1;  // No Motor Enable
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t LOSS_OF_SYNC_EN         : 1;  // Loss of Sync Enable
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t ABN_SPD_EN              : 1;  // Abnormal Speed Enable
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t PARITY                  : 1;  // Parity bit
                                                // 0h = No parity
                                                // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} FAULT_CONFIG2_REGISTER_MCT;

 
//*********************************************************************************************
//******************************Hardware_Configuration Registers*******************************
//*********************************************************************************************
//PIN_CONFIG1 Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t RESERVED               : 1;  // Reserved bit, typically for alignment or future use

            uint32_t SPD_CTRL_MODE          : 2;  // Speed input configuration
                                                // 0h = Analog mode speed Input
                                                // 1h = PWM Mode Speed Input
                                                // 2h = I2C Speed Input mode
                                                // 3h = Frequency based speed Input mode

            uint32_t DIR_INPUT             : 2;  // Direction input configuration
                                                // 0h = Hardware Pin DIR
                                                // 1h = Overwrite Hardware pin with clockwise rotation OUTA-OUTB-OUTC
                                                // 2h = Overwrite Hardware pin with counter clockwise rotation OUTA-OUTC-OUTB
                                                // 3h = N/A

            uint32_t BRAKE_INPUT           : 2;  // Brake input configuration
                                                // 0h = Hardware pin based BRAKE
                                                // 1h = BRAKE always ON
                                                // 2h = BRAKE always OFF
                                                // 3h = N/A

            uint32_t RESERVED1            : 12;  // Reserved bits

            uint32_t DACOUT_VAR_ADDR       : 12;  // 12-bit address of variable to be monitored.

            uint32_t PARITY               : 1;  // Parity bit
                                               // 0h = No parity
                                               // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} PIN_CONFIG_1_REGISTER_MCT;


//PIN_CONFIG2 Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t ZERO_DUTY_HYST           : 2;  // Duty cycle hysteresis to exit standby
                                                // 0h = 0 %
                                                // 1h = 2 %
                                                // 2h = 4 %
                                                // 3h = 6 %

            uint32_t TPWDTH                   : 3;  // BEMF Comparator deglitch time
                                                // 0h = 0 탎
                                                // 1h = 1 탎
                                                // 2h = 2 탎
                                                // 3h = 3 탎
                                                // 4h = 4 탎
                                                // 5h = 5 탎
                                                // 6h = 6 탎
                                                // 7h = 7 탎

            uint32_t TBLANK                   : 4;  // BEMF Comparator Blanking time after PWM edge for ZC detection
                                                // 0h = 0 탎
                                                // 1h = 1 탎
                                                // 2h = 2 탎
                                                // 3h = 3 탎
                                                // 4h = 4 탎
                                                // 5h = 5 탎
                                                // 6h = 6 탎
                                                // 7h = 7 탎
                                                // 8h = 8 탎
                                                // 9h = 9 탎
                                                // Ah = 10 탎
                                                // Bh = 11 탎
                                                // Ch = 12 탎
                                                // Dh = 13 탎
                                                // Eh = 14 탎
                                                // Fh = 15 탎

            uint32_t FG_PIN_STOP_CONFIG       : 2;  // FG pin status when motor is stopped
                                                // 0h = FG Pin continues to toggle till motor stops
                                                // 1h = FG Pin in Hi-Z state, pulled up externally
                                                // 2h = FG Pin pulled Low
                                                // 3h = N/A

            uint32_t FG_PIN_FAULT_CONFIG      : 2;  // FG pin status on actionable and reported faults
                                                // 0h = FG Pin continues to toggle till motor stops
                                                // 1h = FG Pin in Hi-Z state, pulled up externally
                                                // 2h = FG Pin pulled Low
                                                // 3h = N/A

            uint32_t FG_CONFIG                : 1;  // Fault on FG Pin Configuration
                                                // 0h = FG Pin active till speed drops below BEMF threshold defined by FG_BEMF_THR
                                                // 1h = FG Pin toggles as long as motor is actively driven

            uint32_t RESERVED                 : 6;  // Reserved bit

            uint32_t I2C_TARGET_ADDR          : 7;  // I2C target address

            uint32_t SLEEP_TIME               : 2;  // Sleep Time
                                                // 0h = Check low for 50 탎
                                                // 1h = Check low for 200 탎
                                                // 2h = Check low for 20 ms
                                                // 3h = Check low for 200 ms

            uint32_t DAC_SOX_ANA_CONFIG       : 2;  // DAC_SOX_ANA_SPEED configuration
                                                // 0h = DACOUT
                                                // 1h = CSA_OUT
                                                // 2h = ANA_ON_PIN
                                                // 3h = N/A

            uint32_t PARITY                   : 1;  // Parity bit
                                                // 0h = No parity
                                                // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} PIN_CONFIG_2_REGISTER_MCT;


//DEVICE_CONFIG Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t DIG_DEAD_TIME               : 4;  // Digital Dead Time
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

            uint32_t EXT_CLK_CONFIG               : 3;  // External clock frequency
                                                // 0h = 8 kHz
                                                // 1h = 16 kHz
                                                // 2h = 32 kHz
                                                // 3h = 64 kHz
                                                // 4h = 128 kHz
                                                // 5h = 256 kHz
                                                // 6h = 512 kHz
                                                // 7h = 1024 kHz

            uint32_t EXT_CLK_EN                   : 1;  // External clock enable
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t CLK_SEL                     : 2;  // Clock source
                                                // 0h = Internal Oscillator
                                                // 1h = N/A
                                                // 2h = N/A
                                                // 3h = External Clock input

            uint32_t SPD_PWM_RANGE_SELECT         : 1;  // Speed Input PWM frequency range select
                                                // 0h = 325 Hz to 95 kHz speed PWM input
                                                // 1h = 10 Hz to 325 Hz speed PWM input

            uint32_t DEV_MODE                    : 1;  // Device mode select
                                                // 0h = Standby mode
                                                // 1h = Sleep mode

            uint32_t RESERVED                    : 2;  // Reserved bits

            uint32_t SSM_CONFIG                  : 1;  // SSM (Special Function) enable
                                                // 0h = Enable
                                                // 1h = Disable

            uint32_t STL_ENABLE                  : 1;  // STL (Special Timing Logic) enable
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t INPUT_MAX_FREQUENCY          : 15; // Maximum frequency (in Hz) for frequency-based speed input
                                                // Corresponding to 100% duty command.
                                                // DUTY_CMD (%) = (Applied Frequency / INPUT_MAX_FREQUENCY) * 100

            uint32_t PARITY                      : 1;  // Parity bit
                                                // 0h = No parity
                                                // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} DEVICE_CONFIG_REGISTER_MCT;



//*********************************************************************************************
//****************************GATE_DRIVER_CONFIGURATION Registers******************************
//*********************************************************************************************
//GD_CONFIG1 Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t CSA_GAIN                  : 2;  // Current Sense Amplifier (CSA) Gain
                                               // 0h = 5 V/V
                                               // 1h = 10 V/V
                                               // 2h = 20 V/V
                                               // 3h = 40 V/V

            uint32_t RESERVED                  : 1;  // Reserved bit

            uint32_t SEL_VDS_LVL               : 4;  // Select the VDS_OCP (Overcurrent Protection) Levels
                                               // 0h = 0.06 V
                                               // 1h = 0.12 V
                                               // 2h = 0.18 V
                                               // 3h = 0.24 V
                                               // 4h = 0.30 V
                                               // 5h = 0.36 V
                                               // 6h = 0.42 V
                                               // 7h = 0.48 V
                                               // 8h = 0.60 V
                                               // 9h = 0.80 V
                                               // Ah = 1.00 V
                                               // Bh = 1.20 V
                                               // Ch = 1.40 V
                                               // Dh = 1.60 V
                                               // Eh = 1.80 V
                                               // Fh = 2.00 V

            uint32_t RESERVED1                 : 1;  // Reserved bit

            uint32_t DIS_VDS_FLT               : 1;  // Disable VDS Fault
                                               // 0h = Enable VDS OCP Fault
                                               // 1h = Disable VDS OCP Fault

            uint32_t DIS_SNS_FLT               : 1;  // Disable Sense Fault
                                               // 0h = Enable SNS OCP Fault
                                               // 1h = Disable SNS OCP Fault

            uint32_t RESERVED2                 : 5;  // Reserved bits

            uint32_t OTS_AUTO_RECOVERY         : 1;  // OTS (Overtemperature Shutdown) Auto Recovery
                                               // 0h = OTS Latched Fault
                                               // 1h = OTS Auto Recovery

            uint32_t DIS_BST_FLT               : 1;  // Disable BST (Bootstrap) Fault
                                               // 0h = Enable BST Fault
                                               // 1h = Disable BST Fault

            uint32_t RESERVED3                 : 1;  // Reserved bit

            uint32_t VREF_SEL                  : 1;  // Select CSA Configuration
                                               // 0h = Uni-directional CSA
                                               // 1h = Bi-directional CSA

            uint32_t RESERVED4                 : 1;  // Reserved bit
            uint32_t RESERVED5                 : 11; // Reserved bits

            uint32_t PARITY                    : 1;  // Parity bit
                                               // 0h = No parity
                                               // 1h = Parity enabled

        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} GD_CONFIG1_REGISTER_MCT;

//GD_CONFIG2 Register Definition
typedef struct {
    union {
        struct {
           
            		 
							int32_t RESERVED               : 31;  // Parity bit
 
							int32_t PARITY               : 1;  // Parity bit
							 // 0h = No parity
							 // 1h = Parity enabled

        };
        uint32_t raw_data;
    };
} GD_CONFIG2_REGISTER_MCT;
//################################################################################################################################
//*******************************************END OF 7.7 EEPROM (Non-Volatile) Register Map****************************************
//################################################################################################################################

 
//################################################################################################################################
//*************************************************7.8 RAM (Volatile) Register Map************************************************
//################################################################################################################################
 //Enum for ALGORITHM_VARIABLES Registers Address
typedef enum {
	
	GATE_DRIVER_FAULT_STATUS_REGISTER_ADDR                = 0xE0, 
	CONTROLLER_FAULT_STATUS_REGISTER_ADDR                 = 0xE2, 
	SYS_STATUS1_REGISTER_ADDR               						  = 0xE4, 
	SYS_STATUS2_REGISTER_ADDR                							= 0xEA, 
	SYS_STATUS3_REGISTER_ADDR                							= 0xEC, 
	ALGO_CTRL1_REGISTER_ADDR            							    = 0xE6, 
	DEVICE_CTRL_REGISTER_ADDR               							= 0xE8, 
   
} VOLATILE_REGISTERADDR_ENUM;
//*********************************************************************************************
//*************************************FAULT_STATUS Registers**********************************
//*********************************************************************************************


// GATE_DRIVER_FAULT_STATUS_REGISTER_MCT Definition//QC
typedef struct {
    union {
        struct {
            uint32_t RESERVED        : 24; // Reserved bits, always set to 0.

            uint32_t DRV_OFF         : 1;  // DRV OFF Status
                                           // 0h = DRV is ON
                                           // 1h = DRV Off state detected.
                                           // This field indicates whether the driver is turned off.

            uint32_t GVDD_UV_FLT     : 1;  // GVDD Undervoltage Fault Status
                                           // 0h = No GVDD undervoltage condition detected
                                           // 1h = GVDD undervoltage condition detected.
                                           // This field flags a fault when the gate driver voltage (GVDD) is too low.

            uint32_t BST_UV_FAULT    : 1;  // Bootstrap Undervoltage Fault Status
                                           // 0h = No BST undervoltage condition detected
                                           // 1h = BST undervoltage condition detected.
                                           // This field flags a fault when the bootstrap voltage is too low.

            uint32_t OCP_SNS_FAULT   : 1;  // Overcurrent Sense Fault Status
                                           // 0h = No overcurrent condition detected
                                           // 1h = Overcurrent condition detected.
                                           // This field indicates if an overcurrent condition was detected by the sense circuitry.

            uint32_t OCP_VDS_FAULT   : 1;  // Overcurrent VDS Fault Status
                                           // 0h = No overcurrent condition detected
                                           // 1h = Overcurrent condition detected.
                                           // This field indicates if an overcurrent condition was detected through the VDS monitoring.

            uint32_t RESERVED1       : 1;  // Reserved bit, should be set to 0.

            uint32_t PWR_ON          : 1;  // Power On Detection
                                           // 0h = Powerup condition detected
                                           // 1h = Powerup condition cleared.
                                           // This field indicates whether the power-up condition has been detected or cleared.

            uint32_t DRIVER_FAULT    : 1;  // Driver Fault Status
                                           // 0h = No Gate Driver fault condition detected
                                           // 1h = Gate Driver fault condition detected.
                                           // This field indicates if any driver fault has been detected.
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register.
    };
} GATE_DRIVER_FAULT_STATUS_REGISTER_MCT;



// CONTROLLER_FAULT_STATUS_Register Definition//QC
typedef struct {
    union {
        struct {
            uint32_t APP_RESET            : 1;  // Application Reset Status
                                           // 0h = App Reset Failed
                                           // 1h = App Reset Successful

            uint32_t STL_STATUS           : 1;  // STL Success Criteria Status
                                           // 0h = STL Failed
                                           // 1h = STL Passed

            uint32_t STL_EN               : 1;  // STL Enable Status
                                           // 0h = STL Disabled in EEPROM
                                           // 1h = STL Enabled in EEPROM

            uint32_t RESERVED             : 12; // Reserved bits, always set to 0.

            uint32_t RESERVED2            : 1;  // Reserved bit

            uint32_t MTR_OVER_VOLTAGE     : 1;  // Motor Overvoltage Fault Status
                                           // 0h = No Motor Overvoltage Detected
                                           // 1h = Motor Overvoltage Detected

            uint32_t MTR_UNDER_VOLTAGE    : 1;  // Motor Undervoltage Fault Status
                                           // 0h = No Motor Undervoltage Detected
                                           // 1h = Motor Undervoltage Detected

            uint32_t LOCK_ILIMIT          : 1;  // Lock Detection Current Limit Fault Status
                                           // 0h = No Lock Current Limit Fault Detected
                                           // 1h = Lock Current Limit Fault Detected

            uint32_t CBC_ILIMIT           : 1;  // CBC Current Limit Fault Status
                                           // 0h = No CBC Fault Detected
                                           // 1h = CBC Fault Detected

            uint32_t MTR_LCK              : 1;  // Motor Lock Fault Status
                                           // 0h = No Motor Lock Fault Detected
                                           // 1h = Motor Lock Fault Detected

            uint32_t NO_MTR               : 1;  // No Motor Fault Status
                                           // 0h = Motor Fault Not Detected
                                           // 1h = No Motor Fault Detected

            uint32_t LOSS_OF_SYNC         : 1;  // Sync Loss Fault Status
                                           // 0h = No Sync Loss Fault Detected
                                           // 1h = Sync Loss Fault Detected

            uint32_t ABN_SPEED            : 1;  // Abnormal Speed Fault Status
                                           // 0h = No Abnormal Speed Fault Detected
                                           // 1h = Abnormal Speed Fault Detected

            uint32_t RESERVED3            : 3;  // Reserved bits, always set to 0.

            uint32_t RESERVED4            : 1;  // Reserved bit

            uint32_t IPD_T1_FAULT         : 1;  // IPD T1 Fault Status
                                           // 0h = No IPD T1 Fault Detected
                                           // 1h = IPD T1 Fault Detected

            uint32_t IPD_FREQ_FAULT       : 1;  // IPD Frequency Fault Status
                                           // 0h = No IPD Frequency Fault Detected
                                           // 1h = IPD Frequency Fault Detected

            uint32_t RESERVED5            : 3;  // Reserved bits, always set to 0.

            uint32_t CONTROLLER_FAULT     : 1;  // Overall Controller Fault Status
                                           // 0h = No Fault Detected
                                           // 1h = Controller Fault Detected
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CONTROLLER_FAULT_STATUS_REGISTER_MCT;




//*********************************************************************************************
//************************************SYSTEM_STATUS Registers**********************************
//*********************************************************************************************
 
// SYS_STATUS1_REGISTER_MCT Definition//QC
typedef struct {
	float speedCmd;
	float voltMag;
    union {
        struct {
            uint32_t I2C_ENTRY_STATUS    : 1;   // I2C Mode Entry Status
                                        // 0h = I2C mode not entered through pin sequence
                                        // 1h = I2C mode entered through pin sequence
                                        // This bit indicates whether the system has entered I2C mode through the specified pin sequence.

            uint32_t SPEED_CMD           : 15;  // Decoded Speed Command
                                        // Represents the speed command in PWM/Analog/Frequency mode.
                                        // SPEED_CMD (%) = (SPEED_CMD / 32767) * 100%
                                        // This field provides a scaled value of the speed command, with the percentage calculated based on the 15-bit value.

            uint32_t VOLT_MAG            : 16;  // Applied DC Input Voltage
                                        // Represents the applied DC voltage.
                                        // Input DC voltage (V) = VOLT_MAG / 10
                                        // This field provides a scaled value of the applied voltage, with the actual voltage calculated by dividing the value by 10.
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} SYS_STATUS1_REGISTER_MCT;


// SYS_STATUS2_REGISTER_MCT Definition//QC
typedef struct {
	
	uint32_t motorSpeedHz;
	STATE_MACHINE_STATUS machineState;
	
    union {
        struct {
            uint32_t MOTOR_SPEED        : 16;  // Motor Speed Output
                                            // Speed output in electrical Hz, calculated as:
                                            // MOTOR_SPEED / 10
                                            // This field provides the current speed of the motor in Hertz.

            uint32_t RESERVED           : 1;   // Reserved bit, always set to 0.
                                            // This bit is reserved and should not be used.

            uint32_t STL_FAULT          : 1;   // STL Fault Status
                                            // 0h = STL (System Test Loop) Pass
                                            // 1h = STL Fail
                                            // This bit indicates whether the System Test Loop has passed or failed.

            uint32_t RESERVED2          : 10;  // Reserved bits, always set to 0.
                                            // These bits are reserved and should not be used.

            uint32_t STATE              : 4;   // Current Status of State Machine
                                            // 4-bit value indicating the current status of the state machine.
                                            // Possible values:
                                            // 0h = SYSTEM_IDLE
                                            // 1h = MOTOR_START
                                            // 2h = MOTOR_RUN
                                            // 3h = SYSTEM_INIT
                                            // 4h = MOTOR_IPD
                                            // 5h = MOTOR_ALIGN
                                            // 6h = MOTOR_IDLE
                                            // 7h = MOTOR_STOP
                                            // 8h = FAULT
                                            // 9h = MOTOR_DIRECTION
                                            // Ah = HALL_ALIGN
                                            // Ch = MOTOR_CALIBRATE
                                            // Dh = MOTOR_DESCEL
                                            // Eh = MOTOR_BRAKE
                                            // Fh = N/A (not applicable)
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} SYS_STATUS2_REGISTER_MCT;


// SYS_STATUS3 REGISTER Definition
typedef struct {
    union {
        struct {
            uint32_t DC_BATT_POW        : 16; // Battery (input) power. Input Power (W) = DC_BATT_POW / 64
						uint32_t DC_BUS_CURR        : 16; // DC bus current. DC bus current (A) = DC_BUS_CURR / 256
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
		float dcBattPow,dcBusCurrent;
		
} SYS_STATUS3_REGISTER_MCT;





//*********************************************************************************************
//*************************************ALGO_CONTROL Registers**********************************
//*********************************************************************************************

// ALGO_CTRL1_REGISTER_MCT Definition//QC
typedef struct {
    union {
        struct {
            uint32_t EXT_WD_STATUS_SET        : 1;  // External Watchdog Status Set
                                               // 0h = Watchdog reset automatically by the MCC (Microcontroller Core)
                                               // 1h = Set the EXT_WD_STATUS_SET to indicate external watchdog status
                                               // This bit is used in I2C watchdog mode to control the status flag.

            uint32_t RESERVED                 : 19;  // Reserved bit, always set to 0.

            uint32_t EEPROM_WRITE_ACCESS_KEY  : 8;  // EEPROM Write Access Key
                                               // 1h = Unlock the EEPROM write command by setting this bit
                                               // This bit is used as a key to allow writing to the EEPROM.

            uint32_t CLR_FLT_RETRY_COUNT      : 1;  // Clear Fault Retry Count
                                               // 1h = Clear the lock fault retry counts
                                               // This bit is used to reset the fault retry count to zero.

            uint32_t CLR_FLT                 : 1;  // Clear Faults
                                               // 1h = Clear all driver and controller faults
                                               // This bit is used to clear all faults detected in the driver and controller.

            uint32_t EEPROM_READ             : 1;  // EEPROM Read
                                               // 1h = Read the default configuration from EEPROM into shadow registers
                                               // This bit initiates reading configuration data from EEPROM.

            uint32_t EEPROM_WRT              : 1;  // EEPROM Write
                                               // 1h = Write the configuration from shadow registers to EEPROM
                                               // This bit is used to save the configuration data from shadow registers to EEPROM.
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} ALGO_CTRL1_REGISTER_MCT;




//*********************************************************************************************
//************************************DEVICE_CONTROL Registers*********************************
//*********************************************************************************************

// DEVICE_CONTROL_REGISTER_MCT Definition//QC
typedef struct {
    union {
        struct {
            uint32_t RESERVED        : 15;  // Reserved bit, always set to 0.
					
						uint32_t OVERRIDE        : 1;  // Speed Input Select
																					 // 0h = Use SPEED_CMD with Analog/Frequency/PWM mode.
																					 // 1h = Use SPEED_CMD based on the SPEED_CTRL[14:0] value.
																					 // This bit determines whether the speed input is selected from I2C or directly from a speed pin.


            uint32_t SPEED_CTRL      : 15; // Digital Speed Command
                                           // The speed command is represented by a 15-bit value.
                                           // SPEED_CTRL (%) = (SPEED_CTRL / 32767) * 100%
                                           // This allows a speed range of 0% to 100% with a granularity defined by the 15-bit value.



            uint32_t RESERVED1        : 1; // Reserved bits, always set to 0.
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} DEVICE_CONTROL_REGISTER_MCT;







//*********************************************************************************************
//**********************************Algorithm_Variables Registers******************************
//*********************************************************************************************

//Enum for ALGORITHM_VARIABLES Registers
typedef enum {
	
    INPUT_DUTY                = 0x40C,  // Current Algorithm State Register
    CURRENT_DUTY              = 0x512,  // FG Speed Feedback Register
    SET_DUTY                  = 0x522,  // Calculated DC Bus Current Register
    MOTOR_SPEED_PU            = 0x5CE,  // Measured Current on Phase A Register
    DC_BUS_POWER_PU           = 0x714,  // Measured Current on Phase B Register
    
} ALGORITHM_VARIABLES_REGISTER_MCT;

typedef struct {
 

    uint32_t INPUT_DUTY;                     // 32-bit value indicating the duty cycle that the user commands. Input
    float   dutyCyclePrecentage;             // duty cycle (in %) = (Input Duty Cycle / 2^30) * 100

    uint32_t CURRENT_DUTY;                    // 32-bit value indicating the duty cycle that is currently being applied
    float   currentDutyCyclePrecentage ;     // Current duty cycle (in %) = (Current Duty Cycle / 2^30) * 100

    uint32_t SET_DUTY;                 			 // 32-bit value indicating the duty cycle that the existing state (start up,OL, CL) of algorithm wants. 
    float   setDutyCyclePrecentage;          // Set duty cycle (in %) = (Set Duty Cycle /2^30) * 100

    uint32_t MOTOR_SPEED_PU;                  // 32-bit value indicating the speed of the motor (functional in closedloop)
    float   motorSpeedHz;                    // Motor speed (in Hz) = (Motor Speed in PU / 2^13230) * Maximum speed

    uint32_t DC_BUS_POWER_PU;                 // 32-bit value indicating the power drawn by the motor (functional in closed loop).
    float   dCBusPowerWatt;               	 // DC Bus Power (in W) = (DC Bus Power in PU / 2^30) *Maximum power

     

} ALGORITHM_VARIABLES_REGISTER_MCT_Typedef;
//################################################################################################################################
//***********************************************END 7.8 RAM (Volatile) Register Map**********************************************
//################################################################################################################################
typedef struct {
	bool isAnyFault;
	GATE_DRIVER_FAULT_STATUS_REGISTER_MCT gateDriverFault;
	CONTROLLER_FAULT_STATUS_REGISTER_MCT controllerFault;
}MCT_ALL_FAULT_TYPE;
	
 

//***********************************************************************************************************************************
typedef struct {
    union {
        struct {
					uint32_t mem_addr : 12; // 12 bits for MEM_ADDR
					uint8_t mem_page  : 4;  // 4 bits for MEM_PAGE
					uint8_t mem_sec   : 4;  // 4 bits for MEM_SEC
					uint8_t dlen      : 2;  // 2 bits for DLEN
					uint8_t crc_en    : 1;  // 1 bit for CRC_EN
					uint8_t op_rw     : 1;  // 1 bit for OP_RW
        };
				uint32_t raw_data;
        uint8_t raw_data8[3];     // 32-bit raw data access
				
    };
} ControlWord24Mct;
 

//***********************************************************************************************************************************

void printMctData(char* name,bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*));
bool setMctSpeedPrecentage(bool (*i2cWrite32BitFunc)(uint8_t*, uint32_t),float precentage);
MCT_ALL_FAULT_TYPE getMctAllFault(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*));
bool clearAllFault(bool (*i2cWrite32BitFunc)(uint8_t*, uint32_t));
STATE_MACHINE_STATUS getMctState(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*));
uint32_t getMctRpm(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*));
float getMctCurrent(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*));
float getMctInputVoltage(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*));
void printFinalData(void);
extern uint32_t default_eeprom_configMct[24][2];

bool mctInit(bool (*i2cRead32BitFunc)(uint8_t*, uint32_t*),bool (*i2cWrite32BitFunc)(uint8_t*, uint32_t),void (*driveOff)(bool),uint32_t settings[24][2]);
//***********************************************************************************************************************************
	
#define STARTER_INITIATE_BLDC(n) mctInit(starterI2cRead32bit,starterI2cWrite32bit,setStarterDriveOff,starter_eeprom_configMct)
#define STARTER_SET_SPEED_BLDC(n) setMctSpeedPrecentage(starterI2cWrite32bit,n)
#define STARTER_CLEAR_ALL_FAULT_BLDC(n) clearAllFault(starterI2cWrite32bit)
#define STARTER_DRIVER_OFF_BLDC(n) setStarterDriveOff(true)
#define STARTER_DRIVER_ON_BLDC(n) setStarterDriveOff(false)
#define STARTER_GET_FAULT_BLDC(n) getMctAllFault(starterI2cRead32bit)
#define STARTER_GET_STATE_BLDC(n) getMctState(starterI2cRead32bit)
#define STARTER_GET_RPM_BLDC(n) getMctRpm(starterI2cRead32bit)
#define STARTER_GET_VOLT_BLDC(n) getMctInputVoltage(starterI2cRead32bit)
#define STARTER_GET_AMP_BLDC(n) getMctCurrent(starterI2cRead32bit)
#define STARTER_PRINT_ALL_STATE_BLDC(n) printMctData("STARTER BLDC",starterI2cRead32bit)


#define FOP_INITIATE_BLDC(n) mctInit(fopI2cRead32bit,fopI2cWrite32bit,setFopDriveOff,fop_eeprom_configMct)
#define FOP_SET_SPEED_BLDC(n) setMctSpeedPrecentage(fopI2cWrite32bit,n)
#define FOP_CLEAR_ALL_FAULT_BLDC(n) clearAllFault(fopI2cWrite32bit)
#define FOP_DRIVER_OFF_BLDC(n) setFopDriveOff(true)
#define FOP_DRIVER_ON_BLDC(n) setFopDriveOff(false)
#define FOP_GET_FAULT_BLDC(n) getMctAllFault(fopI2cRead32bit)
#define FOP_GET_STATE_BLDC(n) getMctState(fopI2cRead32bit)
#define FOP_GET_RPM_BLDC(n) getMctRpm(fopI2cRead32bit)
#define FOP_GET_VOLT_BLDC(n) getMctInputVoltage(fopI2cRead32bit)
#define FOP_GET_AMP_BLDC(n) getMctCurrent(fopI2cRead32bit)
#define FOP_PRINT_ALL_STATE_BLDC(n) printMctData("FOP BLDC",fopI2cRead32bit)


#define SEP_INITIATE_BLDC(n) mctInit(sepI2cRead32bit,sepI2cWrite32bit,setSepDriveOff,sep_eeprom_configMct)
#define SEP_SET_SPEED_BLDC(n) setMctSpeedPrecentage(sepI2cWrite32bit,n)
#define SEP_CLEAR_ALL_FAULT_BLDC(n) clearAllFault(sepI2cWrite32bit)
#define SEP_DRIVER_OFF_BLDC(n) setSepDriveOff(true)
#define SEP_DRIVER_ON_BLDC(n) setSepDriveOff(false)
#define SEP_GET_FAULT_BLDC(n) getMctAllFault(sepI2cRead32bit)
#define SEP_GET_STATE_BLDC(n) getMctState(sepI2cRead32bit)
#define SEP_GET_RPM_BLDC(n) getMctRpm(sepI2cRead32bit)
#define SEP_GET_VOLT_BLDC(n) getMctInputVoltage(sepI2cRead32bit)
#define SEP_GET_AMP_BLDC(n) getMctCurrent(fopI2cRead32bit)
#define SEP_PRINT_ALL_STATE_BLDC(n) printMctData("SEP BLDC",sepI2cRead32bit)
 


#endif


