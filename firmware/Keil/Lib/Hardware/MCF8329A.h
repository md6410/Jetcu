#ifndef MCF8329A_H
#define MCF8329A_H

#include "main.h"
//################################################################################################################################
//*********************************************7.7 EEPROM (Non-Volatile) Register Map*********************************************
//################################################################################################################################


//*********************************************************************************************
//******************************Algorithm_Configuration Registers******************************
//*********************************************************************************************
//ISD_CONFIG_Register;//QC2 
typedef struct {
    union {
        struct {
          uint32_t REV_DRV_OPEN_LOOP_CURRENT : 2; // R/W Reset: 0h Desc: Open loop current limit during reverse drive (% of BASE_CURRENT) 0h = 15%, 1h = 25%, 2h = 35%, 3h = 50%
																									//Open loop current limit during reverse drive (% of BASE_CURRENT)
																									//0h = 15%
																									//1h = 25%
																									//2h = 35%
																									//3h = 50%           
					uint32_t REV_DRV_HANDOFF_THR       : 4; // R/W Reset: 0h Desc: Speed threshold used to transition to open loop during reverse drive (% of MAX_SPEED)
																									//Speed threshold used to transition to open loop during reverse drive
																									//(% of MAX_SPEED)
																									//0h = 2.5%
																									//1h = 5%
																									//2h = 7.5%
																									//3h = 10%
																									//4h = 12.5%
																									//5h = 15%
																									//6h = 20%
																									//7h = 25%
																									//8h = 30%
																									//9h = 40%
																									//Ah = 50%
																									//Bh = 60%
																									//Ch = 70%
																									//Dh = 80%
																									//Eh = 90%
																									//Fh = 100%
            uint32_t STAT_DETECT_THR           : 3; // R/W Reset: 0h Desc: BEMF threshold to detect if motor is stationary (mV)
																									//BEMF threshold to detect if motor is stationary
																									//0h = 100 mV
																									//1h = 150 mV
																									//2h = 200 mV
																									//3h = 500 mV
																									//4h = 1000 mV
																									//5h = 1500 mV
																									//6h = 2000 mV
																									//7h = 3000 mV
            uint32_t HIZ_TIME                  : 4; // R/W Reset: 0h Desc: Hi-Z time during MSS
																									//Hi-Z time during MSS
																									//0h = 10 ms
																									//1h = 50 ms
																									//2h = 100 ms
																									//3h = 200 ms
																									//4h = 300 ms
																									//5h = 400 ms
																									//6h = 500 ms
																									//7h = 750 ms
																									//8h = 1 s
																									//9h = 2 s
																									//Ah = 3 s
																									//Bh = 4 s
																									//Ch = 5 s
																									//Dh = 7.5 s
																									//Eh = 10 s
																									//Fh = 15 s
            uint32_t BRK_TIME                  : 4; // R/W Reset: 0h Desc: Brake time during MSS
																									//Brake time during MSS
																									//0h = 10 ms
																									//1h = 50 ms
																									//2h = 100 ms
																									//3h = 200 ms
																									//4h = 300 ms
																									//5h = 400 ms
																									//6h = 500 ms
																									//7h = 750 ms
																									//8h = 1 s
																									//9h = 2 s
																									//Ah = 3 s
																									//Bh = 4 s
																									//Ch = 5 s
																									//Dh = 7.5 s
																									//Eh = 10 s
																									//Fh = 15 s
            uint32_t SINGLE_SHUNT_BLANKING_TIME: 4; // R/W Reset: 0h Desc: Blanking time before current is sampled from the PWM Edge
          																				//Blanking time before current is sampled from the PWM Edge
																									//0h = 0.25 µs
																									//1h = 0.5 µs
																									//2h = 0.75 µs
																									//3h = 1 µs
																									//4h = 1.25 µs
																									//5h = 1.5 µs
																									//6h = 1.75 µs
																									//7h = 2 µs
																									//8h = 2.25 µs
																									//9h = 2.5 µs
																									//Ah = 2.75 µs
																									//Bh = 3 µs
																									//Ch = 3.5 µs
																									//Dh = 4 µs
																									//Eh = 5 µs
																									//Fh = 6 µs  
						uint32_t reserved									 : 1;																			
						uint32_t FW_DRV_RESYN_THR          : 4; // R/W Reset: 0h Desc: Minimum Speed threshold to resynchronize to close loop (% of MAX_SPEED)
																										//Minimum Speed threshold to resynchronize to close loop (% of
																										//MAX_SPEED)
																										//0h = 5%
																										//1h = 10%
																										//2h = 15%
																										//3h = 20%
																										//4h = 25%
																										//5h = 30%
																										//6h = 35%
																										//7h = 40%
																										//8h = 45%
																										//9h = 50%
																										//Ah = 55%
																										//Bh = 60%
																										//Ch = 70%
																										//Dh = 80%
																										//Eh = 90%
																										//Fh = 100%            
						uint32_t RESYNC_EN                 : 1; // R/W Reset: 0h Desc: Resynchronization Enable
																								//0h = Disable
																								//1h = Enable
					
            uint32_t RVS_DR_EN                 : 1; // R/W Reset: 0h Desc: Reverse Drive Enable
																								//0h = Disable
																								//1h = Enable
					
            uint32_t HIZ_EN                    : 1; // R/W Reset: 0h Desc: Hi-Z enable during MSS
																								//0h = Disable
																								//1h = Enable
					
            uint32_t BRAKE_EN                  : 1; // R/W Reset: 0h Desc: Brake enable during MSS
																								//0h = Disable
																								//1h = Enable
					
            uint32_t ISD_EN                    : 1; // R/W Reset: 0h Desc: ISD Enable
																								//0h = Disable
																								//1h = Enable
																								
            uint32_t PARITY                    : 1; // R/W Reset: 0h Desc: Parity bit
        };
        uint32_t raw_data;
    };
} ISD_CONFIG_Register; //QC



//REV_DRIVE_CONFIG_Register;//QC2
typedef struct {
    union {
        struct {
            uint32_t ACTIVE_BRAKE_KI           : 10; // R/W Reset: 0h Desc: 10-bit value for active braking PI loop Ki.
                                                    // Ki = ACTIVE_BRAKE_KI / 29

            uint32_t ACTIVE_BRAKE_KP           : 10; // R/W Reset: 0h Desc: 10-bit value for active braking PI loop Kp.
                                                    // Kp = ACTIVE_BRAKE_KP / 27

            uint32_t ACTIVE_BRAKE_CURRENT_LIMIT: 3;  // R/W Reset: 0h Desc: Bus current limit during active braking (% of BASE_CURRENT)
                                                    // 0h = 10%
                                                    // 1h = 20%
                                                    // 2h = 30%
                                                    // 3h = 40%
                                                    // 4h = 50%
                                                    // 5h = 60%
                                                    // 6h = 70%
                                                    // 7h = 80%

            uint32_t REV_DRV_OPEN_LOOP_ACCEL_A2: 4;  // R/W Reset: 0h Desc: Open loop acceleration coefficient A2 during reverse drive
                                                    // 0h = 0.0 Hz/s2
                                                    // 1h = 0.05 Hz/s2
                                                    // 2h = 1 Hz/s2
                                                    // 3h = 2.5 Hz/s2
                                                    // 4h = 5 Hz/s2
                                                    // 5h = 10 Hz/s2
                                                    // 6h = 25 Hz/s2
                                                    // 7h = 50 Hz/s2
                                                    // 8h = 75 Hz/s2
                                                    // 9h = 100 Hz/s2
                                                    // Ah = 250 Hz/s2
                                                    // Bh = 500 Hz/s2
                                                    // Ch = 750 Hz/s2
                                                    // Dh = 1000 Hz/s2
                                                    // Eh = 5000 Hz/s2
                                                    // Fh = 10000 Hz/s2

            uint32_t REV_DRV_OPEN_LOOP_ACCEL_A1: 4;  // R/W Reset: 0h Desc: Open loop acceleration coefficient A1 during reverse drive
                                                    // 0h = 0.01 Hz/s
                                                    // 1h = 0.05 Hz/s
                                                    // 2h = 1 Hz/s
                                                    // 3h = 2.5 Hz/s
                                                    // 4h = 5 Hz/s
                                                    // 5h = 10 Hz/s
                                                    // 6h = 25 Hz/s
                                                    // 7h = 50 Hz/s
                                                    // 8h = 75 Hz/s
                                                    // 9h = 100 Hz/s
                                                    // Ah = 250 Hz/s
                                                    // Bh = 500 Hz/s
                                                    // Ch = 750 Hz/s
                                                    // Dh = 1000 Hz/s
                                                    // Eh = 5000 Hz/s
                                                    // Fh = 10000 Hz/s

            uint32_t PARITY                    : 1;  // R/W Reset: 0h Desc: Parity bit
        };
        uint32_t raw_data;
    };
}  REV_DRIVE_CONFIG_Register;//QC


//MOTOR_STARTUP1_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t REV_DRV_CONFIG        : 1;  // Open loop configuration setting for reverse drive
                                                // 0h = Based on forward drive
                                                // 1h = Based on reverse drive

            uint32_t ACTIVE_BRAKE_EN       : 1;  // Enable active braking during deceleration
                                                // 0h = Disable active brake
                                                // 1h = Enable active brake

            uint32_t IQ_RAMP_DOWN_EN       : 1;  // Iq ramp down for transition from open loop to closed loop
                                                // 0h = Disable Iq ramp down
                                                // 1h = Enable Iq ramp down

            uint32_t OL_ILIMIT_CONFIG      : 1;  // Open loop current limit configuration
                                                // 0h = Current limit defined by OL_ILIMIT
                                                // 1h = Current limit defined by ILIMIT

            uint32_t IPD_REPEAT            : 2;  // Number of times IPD is executed
                                                // 0h = 1 time
                                                // 1h = Average of 2 times
                                                // 2h = Average of 3 times
                                                // 3h = Average of 4 times

            uint32_t IPD_ADV_ANGLE         : 2;  // IPD advance angle
                                                // 0h = 0°
                                                // 1h = 30°
                                                // 2h = 60°
                                                // 3h = 90°

            uint32_t RESERVED              : 1;  // Reserved bit

            uint32_t IPD_CURR_THR          : 5;  // IPD Current Threshold (% of BASE_CURRENT)
                                                // 0h = 2.5%
                                                // 1h = 5%
                                                // 2h = 7.5%
                                                // 3h = 10%
                                                // 4h = 12.5%
                                                // 5h = 15%
                                                // 6h = 20%
                                                // 7h = 25%
                                                // 8h = 30%
                                                // 9h = 36.67%
                                                // Ah = 40%
                                                // Bh = 46.67%
                                                // Ch = 53.33%
                                                // Dh = 60%
                                                // Eh = 66.67%
                                                // Fh = 72%
                                                // 10h - 1Fh = Not applicable

            uint32_t IPD_CLK_FREQ          : 3;  // IPD (Initial Position Detection) Clock Frequency
                                                // 0h = 50 Hz
                                                // 1h = 100 Hz
                                                // 2h = 250 Hz
                                                // 3h = 500 Hz
                                                // 4h = 1000 Hz
                                                // 5h = 2000 Hz
                                                // 6h = 5000 Hz
                                                // 7h = 10000 Hz

            uint32_t ALIGN_OR_SLOW_CURRENT_ILIMIT: 4;  // Align or slow first cycle current limit (% of BASE_CURRENT)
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

            uint32_t ALIGN_TIME            : 4;  // Align time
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

            uint32_t ALIGN_SLOW_RAMP_RATE  : 4;  // Align, slow first cycle, and open loop current ramp rate
                                                // 0h = 1 A/s
                                                // 1h = 5 A/s
                                                // 2h = 10 A/s
                                                // 3h = 25 A/s
                                                // 4h = 50 A/s
                                                // 5h = 100 A/s
                                                // 6h = 150 A/s
                                                // 7h = 250 A/s
                                                // 8h = 500 A/s
                                                // 9h = 1000 A/s
                                                // Ah = 2000 A/s
                                                // Bh = 5000 A/s
                                                // Ch = 10000 A/s
                                                // Dh = 20000 A/s
                                                // Eh = 50000 A/s
                                                // Fh = No limit (A/s)

            uint32_t MTR_STARTUP           : 2;  // Motor startup option
                                                // 0h = Align
                                                // 1h = Double Align
                                                // 2h = IPD (Initial Position Detection)
                                                // 3h = Slow first cycle

            uint32_t PARITY                : 1;  // Parity bit
                                                // 0h = No parity
                                                // 1h = Parity enabled
        };
        uint32_t raw_data;
    };
} MOTOR_STARTUP1_Register;//QC


//MOTOR_STARTUP2_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t THETA_ERROR_RAMP_RATE     : 3;  // Ramp rate for reducing difference between estimated angle and open loop angle
                                                // 0h = 0.01 deg/ms
                                                // 1h = 0.05 deg/ms
                                                // 2h = 0.1 deg/ms
                                                // 3h = 0.15 deg/ms
                                                // 4h = 0.2 deg/ms
                                                // 5h = 0.5 deg/ms
                                                // 6h = 1 deg/ms
                                                // 7h = 2 deg/ms

            uint32_t FIRST_CYCLE_FREQ_SEL      : 1;  // First cycle frequency in open loop for align, double align and IPD startup options
                                                // 0h = 0 Hz
                                                // 1h = Defined by SLOW_FIRST_CYC_FREQ

            uint32_t SLOW_FIRST_CYC_FREQ       : 4;  // Frequency of first cycle in slow first cycle startup (% of MAX_SPEED)
                                                // 0h = 0.1%
                                                // 1h = 0.2%
                                                // 2h = 0.3%
                                                // 3h = 0.4%
                                                // 4h = 0.5%
                                                // 5h = 0.7%
                                                // 6h = 1.0%
                                                // 7h = 1.2%
                                                // 8h = 1.5%
                                                // 9h = 2.0%
                                                // Ah = 2.5%
                                                // Bh = 3%
                                                // Ch = 3.5%
                                                // Dh = 4%
                                                // Eh = 4.5%
                                                // Fh = 5%

            uint32_t ALIGN_ANGLE               : 5;  // Align Angle
                                                // 0h = 0 deg
                                                // 1h = 10 deg
                                                // 2h = 20 deg
                                                // 3h = 30 deg
                                                // 4h = 45 deg
                                                // 5h = 60 deg
                                                // 6h = 70 deg
                                                // 7h = 80 deg
                                                // 8h = 90 deg
                                                // 9h = 110 deg
                                                // Ah = 120 deg
                                                // Bh = 135 deg
                                                // Ch = 150 deg
                                                // Dh = 160 deg
                                                // Eh = 170 deg
                                                // Fh = 180 deg
                                                // 10h = 190 deg
                                                // 11h = 210 deg
                                                // 12h = 225 deg
                                                // 13h = 240 deg
                                                // 14h = 250 deg
                                                // 15h = 260 deg
                                                // 16h = 270 deg
                                                // 17h = 280 deg
                                                // 18h = 290 deg
                                                // 19h = 315 deg
                                                // 1Ah = 330 deg
                                                // 1Bh = 340 deg
                                                // 1Ch = 350 deg
                                                // 1Dh = Reserved
                                                // 1Eh = Reserved
                                                // 1Fh = Reserved

            uint32_t OPN_CL_HANDOFF_THR        : 5;  // Open to Close loop Handoff Threshold (% of MAX_SPEED)
                                                // 0h = 1%
                                                // 1h = 2%
                                                // 2h = 3%
                                                // 3h = 4%
                                                // 4h = 5%
                                                // 5h = 6%
                                                // 6h = 7%
                                                // 7h = 8%
                                                // 8h = 9%
                                                // 9h = 10%
                                                // Ah = 11%
                                                // Bh = 12%
                                                // Ch = 13%
                                                // Dh = 14%
                                                // Eh = 15%
                                                // Fh = 16%
                                                // 10h = 17%
                                                // 11h = 18%
                                                // 12h = 19%
                                                // 13h = 20%
                                                // 14h = 22.5%
                                                // 15h = 25%
                                                // 16h = 27.5%
                                                // 17h = 30%
                                                // 18h = 32.5%
                                                // 19h = 35%
                                                // 1Ah = 37.5%
                                                // 1Bh = 40%
                                                // 1Ch = 42.5%
                                                // 1Dh = 45%
                                                // 1Eh = 47.5%
                                                // 1Fh = 50%

            uint32_t AUTO_HANDOFF_EN           : 1;  // Auto Handoff Enable
                                                // 0h = Disable Auto Handoff (and use OPN_CL_HANDOFF_THR)
                                                // 1h = Enable Auto Handoff

            uint32_t OL_ACC_A2                 : 4;  // Open loop acceleration coefficient A2
                                                // 0h = 0.0 Hz/s²
                                                // 1h = 0.05 Hz/s²
                                                // 2h = 1 Hz/s²
                                                // 3h = 2.5 Hz/s²
                                                // 4h = 5 Hz/s²
                                                // 5h = 10 Hz/s²
                                                // 6h = 25 Hz/s²
                                                // 7h = 50 Hz/s²
                                                // 8h = 75 Hz/s²
                                                // 9h = 100 Hz/s²
                                                // Ah = 250 Hz/s²
                                                // Bh = 500 Hz/s²
                                                // Ch = 750 Hz/s²
                                                // Dh = 1000 Hz/s²
                                                // Eh = 5000 Hz/s²
                                                // Fh = 10000 Hz/s²

            uint32_t OL_ACC_A1                 : 4;  // Open loop acceleration coefficient A1
                                                // 0h = 0.01 Hz/s
                                                // 1h = 0.05 Hz/s
                                                // 2h = 1 Hz/s
                                                // 3h = 2.5 Hz/s
                                                // 4h = 5 Hz/s
                                                // 5h = 10 Hz/s
                                                // 6h = 25 Hz/s
                                                // 7h = 50 Hz/s
                                                // 8h = 75 Hz/s
                                                // 9h = 100 Hz/s
                                                // Ah = 250 Hz/s
                                                // Bh = 500 Hz/s
                                                // Ch = 750 Hz/s
                                                // Dh = 1000 Hz/s
                                                // Eh = 5000 Hz/s
                                                // Fh = 10000 Hz/s

            uint32_t OL_ILIMIT                 : 4;  // Open Loop current limit (% of BASE_CURRENT)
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

            uint32_t PARITY                    : 1;  // Parity bit
                                                // 0h = No parity
                                                // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} MOTOR_STARTUP2_Register;//QC

//CLOSED_LOOP1_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t LOW_SPEED_RECIRC_BRAKE_EN : 1;  // Motor stop option applied when MTR_STOP is recirculation Mode and motor is running in align or open loop
                                                // 0h = Hi-z
                                                // 1h = Low Side Brake

            uint32_t RESERVED1                : 1;  // Reserved

            uint32_t DEADTIME_COMP_EN         : 1;  // Deadtime compensation enable
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t AVS_EN                   : 1;  // AVS enable
                                                // 0h = Disable
                                                // 1h = Enable

            uint32_t FG_BEMF_THR              : 3;  // FG output BEMF threshold, calculated as voltage at SHx pin divided by voltage gain
                                                // Voltage gain = 20 V/V, BUS_VOLT = 60
                                                // Voltage gain = 10 V/V, BUS_VOLT = 30
                                                // Voltage gain = 5 V/V, BUS_VOLT = 15
                                                // 0h = +/- 1mV
                                                // 1h = +/- 2mV
                                                // 2h = +/- 5mV
                                                // 3h = +/- 10mV
                                                // 4h = +/- 20mV
                                                // 5h = +/- 30mV
                                                // 6h = Not Applicable
                                                // 7h = Not Applicable

            uint32_t FG_CONFIG                : 1;  // FG output configuration
                                                // 0h = FG active as long as motor is driven
                                                // 1h = FG active till BEMF drops below BEMF threshold defined by FG_BEMF_THR

            uint32_t FG_DIV                   : 4;  // FG Division factor
                                                // 0h = Divide by 1 (2-pole motor mechanical speed)
                                                // 1h = Divide by 1 (2-pole motor mechanical speed)
                                                // 2h = Divide by 2 (4-pole motor mechanical speed)
                                                // 3h = Divide by 3 (6-pole motor mechanical speed)
                                                // 4h = Divide by 4 (8-pole motor mechanical speed)
                                                // ... 
                                                // Fh = Divide by 15 (30-pole motor mechanical speed)

            uint32_t FG_SEL                   : 2;  // FG select
                                                // 0h = Output FG in ISD, open loop, and closed loop (HW config)
                                                // 1h = Output FG in only closed loop
                                                // 2h = Output FG in open loop for the first try
                                                // 3h = Not Defined

            uint32_t RESERVED2                : 1;  // Reserved

            uint32_t PWM_FREQ_OUT             : 4;  // PWM output frequency
                                                // 0h = 10 kHz
                                                // 1h = 15 kHz
                                                // 2h = 20 kHz
                                                // 3h = 25 kHz
                                                // 4h = 30 kHz
                                                // 5h = 35 kHz
                                                // 6h = 40 kHz
                                                // 7h = 45 kHz
                                                // 8h = 50 kHz
                                                // 9h = 55 kHz
                                                // Ah = 60 kHz
                                                // Bh = 65 kHz
                                                // Ch = 70 kHz
                                                // Dh = 75 kHz
                                                // Eh = Not Applicable
                                                // Fh = Not Applicable

            uint32_t CL_DEC                  : 5;  // Closed loop deceleration
                                                // Speed Mode (Hz/s)
                                                // Power Mode (W/s)
                                                // Current Mode (A/s)
                                                // Voltage Mode (0.1% modulation index per second)
                                                // 0h = 0.5
                                                // 1h = 1
                                                // 2h = 2.5
                                                // 3h = 5
                                                // 4h = 7.5
                                                // 5h = 10
                                                // 6h = 20
                                                // 7h = 40
                                                // 8h = 60
                                                // 9h = 80
                                                // Ah = 100
                                                // Bh = 200
                                                // Ch = 300
                                                // Dh = 400
                                                // Eh = 500
                                                // Fh = 600
                                                // 10h = 700
                                                // 11h = 800
                                                // 12h = 900
                                                // 13h = 1000
                                                // 14h = 2000
                                                // 15h = 4000
                                                // 16h = 6000
                                                // 17h = 8000
                                                // 18h = 10000
                                                // 19h = 20000
                                                // 1Ah = 30000
                                                // 1Bh = 40000
                                                // 1Ch = 50000
                                                // 1Dh = 60000
                                                // 1Eh = 70000
                                                // 1Fh = No limit

            uint32_t CL_DEC_CONFIG           : 1;  // Closed loop deceleration configuration
                                                // 0h = Closed loop deceleration defined by CL_DEC
                                                // 1h = Closed loop deceleration defined by CL_ACC

            uint32_t CL_ACC                  : 5;  // Closed loop acceleration
                                                // Speed Mode (Hz/s)
                                                // Power Mode (W/s)
                                                // Current Mode (A/s)
                                                // Voltage Mode (0.1% modulation index per second)
                                                // 0h = 0.5
                                                // 1h = 1
                                                // 2h = 2.5
                                                // 3h = 5
                                                // 4h = 7.5
                                                // 5h = 10
                                                // 6h = 20
                                                // 7h = 40
                                                // 8h = 60
                                                // 9h = 80
                                                // Ah = 100
                                                // Bh = 200
                                                // Ch = 300
                                                // Dh = 400
                                                // Eh = 500
                                                // Fh = 600
                                                // 10h = 700
                                                // 11h = 800
                                                // 12h = 900
                                                // 13h = 1000
                                                // 14h = 2000
                                                // 15h = 4000
                                                // 16h = 6000
                                                // 17h = 8000
                                                // 18h = 10000
                                                // 19h = 20000
                                                // 1Ah = 30000
                                                // 1Bh = 40000
                                                // 1Ch = 50000
                                                // 1Dh = 60000
                                                // 1Eh = 70000
                                                // 1Fh = No limit

            uint32_t RESERVED3                : 1;  // Reserved

            uint32_t PARITY                   : 1;  // Parity bit
                                                // 0h = No parity
                                                // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CLOSED_LOOP1_Register;//QC

//CLOSED_LOOP2_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t MOTOR_IND               : 8;  // 8-bit values for motor phase inductance

            uint32_t MOTOR_RES               : 8;  // 8-bit values for motor phase resistance

            uint32_t BRAKE_SPEED_THRESHOLD   : 4;  // Speed threshold below which brake is applied for BRAKE pin and Motor stop options (Low side Braking)
                                                // (% of MAX_SPEED)
                                                // 0h = 100%
                                                // 1h = 90%
                                                // 2h = 80%
                                                // 3h = 70%
                                                // 4h = 60%
                                                // 5h = 50%
                                                // 6h = 45%
                                                // 7h = 40%
                                                // 8h = 35%
                                                // 9h = 30%
                                                // Ah = 25%
                                                // Bh = 20%
                                                // Ch = 15%
                                                // Dh = 10%
                                                // Eh = 5%
                                                // Fh = 2.5%

            uint32_t ACT_SPIN_THR            : 4;  // Speed threshold for active spin down (% of MAX_SPEED)
                                                // 0h = 100%
                                                // 1h = 90%
                                                // 2h = 80%
                                                // 3h = 70%
                                                // 4h = 60%
                                                // 5h = 50%
                                                // 6h = 45%
                                                // 7h = 40%
                                                // 8h = 35%
                                                // 9h = 30%
                                                // Ah = 25%
                                                // Bh = 20%
                                                // Ch = 15%
                                                // Dh = 10%
                                                // Eh = 5%
                                                // Fh = 2.5%

            uint32_t MTR_STOP_BRK_TIME       : 4;  // Brake time during motor stop
                                                // 0h = 1 ms
                                                // 1h = 1 ms
                                                // 2h = 1 ms
                                                // 3h = 1 ms
                                                // 4h = 1 ms
                                                // 5h = 5 ms
                                                // 6h = 10 ms
                                                // 7h = 50 ms
                                                // 8h = 100 ms
                                                // 9h = 250 ms
                                                // Ah = 500 ms
                                                // Bh = 1000 ms
                                                // Ch = 2500 ms
                                                // Dh = 5000 ms
                                                // Eh = 10000 ms
                                                // Fh = 15000 ms

            uint32_t MTR_STOP                : 3;  // Motor stop option
                                                // 0h = Hi-z
                                                // 1h = Recirculation Mode
                                                // 2h = Low side braking
                                                // 3h = Low side braking
                                                // 4h = Active spin down
                                                // 5h = Not Defined
                                                // 6h = Not Defined
                                                // 7h = Not Defined

            uint32_t PARITY                  : 1;  // Parity bit
                                                // 0h = No parity
                                                // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CLOSED_LOOP2_Register;//QC

 
//CLOSED_LOOP3_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t SPD_LOOP_KP             : 3;  // 3 MSB bits for speed loop Kp
                                               // SPD_LOOP_KP is divided into 2 sections:
                                               // SCALE (bits 9:8) and VALUE (bits 7:0).
                                               // Kp = 0.01 × VALUE / 10^SCALE

            uint32_t CURR_LOOP_KI            : 10; // 10-bit Ki value for Iq and Id PI loop
                                               // CURR_LOOP_KI is divided into 2 sections:
                                               // SCALE (bits 9:8) and VALUE (bits 7:0).
                                               // Ki = 1000 × VALUE / 10^SCALE
                                               // Set to 0 for auto calculation of current Kp and Ki

            uint32_t CURR_LOOP_KP            : 10; // 10-bit Kp value for Iq and Id PI loop
                                               // CURR_LOOP_KP is divided into 2 sections:
                                               // SCALE (bits 9:8) and VALUE (bits 7:0).
                                               // Kp = VALUE / 10^SCALE
                                               // Set to 0 for auto calculation of current Kp and Ki

            uint32_t MOTOR_BEMF_CONST        : 8;  // 8-bit values for motor BEMF Constant

            uint32_t PARITY                  : 1;  // Parity bit
                                               // 0h = No parity
                                               // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CLOSED_LOOP3_Register;//QC


//CLOSED_LOOP4_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t MAX_SPEED               : 14; // 14-bit value for setting the maximum speed in electrical Hz
                                              // 14-bit value for setting the maximum speed.
                                              // Value is interpreted as follows:
                                              // 0 - 9600: MAX_SPEED / 6
                                              // 9601 - 16383: (MAX_SPEED / 4) - 800
                                              // Example:
                                              // MAX_SPEED = 0x5DC (1500d) -> Max speed = 1500 / 6 = 250 Hz
                                              // MAX_SPEED = 0x2710 (10000d) -> Max speed = (10000 / 4) - 800 = 1700 Hz

            uint32_t SPD_LOOP_KI             : 10; // 10-bit value for speed loop Ki
                                              // 10-bit value for speed loop Ki.
                                              // SPD_LOOP_KI is divided into 2 sections:
                                              // SCALE (bits 9:8) and VALUE (bits 7:0).
                                              // Ki = 0.1 × VALUE / 10^SCALE

            uint32_t SPD_LOOP_KP             : 7;  // 7 LSB bits for speed loop Kp
                                              // 7 LSB bits for speed loop Kp.
                                              // SPD_LOOP_KP is divided into 2 sections:
                                              // SCALE (bits 10:9) and VALUE (bits 8:0).
                                              // Kp = 0.01 × VALUE / 10^SCALE

            uint32_t PARITY                  : 1;  // Parity bit
                                              // 0h = No parity
                                              // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CLOSED_LOOP4_Register;//QC



//REF_PROFILES1_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t DUTY_A                  : 5;  // 5 MSB bits for Duty Cycle A
                                              // Represents the duty cycle A value.
                                              // Duty Cycle A is expressed in a percentage.

            uint32_t DUTY_CLAMP1             : 8;  // 8-bit Duty Cycle for clamping
                                              // Duty Cycle for clamping (%) = {(DUTY_CLAMP1 / 255) × 100}
                                              // 8-bit value representing the duty cycle for clamping as a percentage.

            uint32_t DUTY_OFF1               : 8;  // 8-bit Turn Off Duty Cycle
                                              // Turn Off Duty Cycle (%) = {(DUTY_OFF1 / 255) × 100}
                                              // 8-bit value representing the duty cycle when turning off, expressed as a percentage.

            uint32_t DUTY_ON1                : 8;  // 8-bit Turn On Duty Cycle
                                              // Turn On Duty Cycle (%) = {(DUTY_ON1 / 255) × 100}
                                              // 8-bit value representing the duty cycle when turning on, expressed as a percentage.

            uint32_t REF_PROFILE_CONFIG      : 2;  // 2-bit Configuration for Reference profiles
                                              // Configuration for Reference profiles:
                                              // 0h = Reference Mode
                                              // 1h = Linear Mode
                                              // 2h = Staircase Mode
                                              // 3h = Forward Reverse Mode

            uint32_t PARITY                  : 1;  // Parity bit
                                              // 0h = No parity
                                              // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES1_Register;//QC

 
//REF_PROFILES2_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t DUTY_E                  : 4;  // 4 MSB bits for Duty Cycle E
                                              // Represents the duty cycle E value.
                                              // Duty Cycle E is expressed as a percentage.

            uint32_t DUTY_D                  : 8;  // 8-bit Duty Cycle D
                                              // Duty Cycle D (%) = {(DUTY_D / 255) × 100}
                                              // 8-bit value representing the duty cycle for D, expressed as a percentage.

            uint32_t DUTY_C                  : 8;  // 8-bit Duty Cycle C
                                              // Duty Cycle C (%) = {(DUTY_C / 255) × 100}
                                              // 8-bit value representing the duty cycle for C, expressed as a percentage.

            uint32_t DUTY_B                  : 8;  // 8-bit Duty Cycle B
                                              // Duty Cycle B (%) = {(DUTY_B / 255) × 100}
                                              // 8-bit value representing the duty cycle for B, expressed as a percentage.

            uint32_t DUTY_A                  : 3;  // 3 LSB bits for Duty Cycle A
                                              // 3 LSB bits for Duty Cycle A.
                                              // Duty Cycle A (%) = {(DUTY_A / 255) × 100}
                                              // 3-bit value representing the least significant bits of the duty cycle for A, expressed as a percentage.

            uint32_t PARITY                  : 1;  // Parity bit
                                              // 0h = No parity
                                              // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES2_Register;//QC



//REF_PROFILES3_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t RESERVED                : 1;  // Reserved
                                              // Reserved bit, always set to 0.

            uint32_t DUTY_HYS                : 2;  // Duty hysteresis
                                              // Duty hysteresis value.
                                              // 0h = 0%
                                              // 1h = 0.8%
                                              // 2h = 2%
                                              // 3h = 4%

            uint32_t DUTY_CLAMP2             : 8;  // Duty Cycle for clamping (%)
                                              // Duty Cycle for clamping.
                                              // Duty Cycle for clamping (%) = {(DUTY_CLAMP2 / 255) × 100}
                                              // 8-bit value representing the duty cycle for clamping, expressed as a percentage.

            uint32_t DUTY_OFF2               : 8;  // Turn Off Duty Cycle (%)
                                              // Turn Off Duty Cycle.
                                              // Turn Off Duty Cycle (%) = {(DUTY_OFF2 / 255) × 100}
                                              // 8-bit value representing the duty cycle for turning off, expressed as a percentage.

            uint32_t DUTY_ON2                : 8;  // Turn On Duty Cycle (%)
                                              // Turn On Duty Cycle.
                                              // Turn On Duty Cycle (%) = {(DUTY_ON2 / 255) × 100}
                                              // 8-bit value representing the duty cycle for turning on, expressed as a percentage.

            uint32_t DUTY_E                  : 4;  // 4 LSB bits for Duty Cycle E
                                              // 4 LSB bits for Duty Cycle E.
                                              // Duty Cycle E (%) = {(DUTY_E / 255) × 100}
                                              // 4-bit value representing the least significant bits of the duty cycle for E, expressed as a percentage.

            uint32_t PARITY                  : 1;  // Parity bit
                                              // 0h = No parity
                                              // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES3_Register;//QC

//REF_PROFILES4_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t REF_B                   : 7;  // R/W Reset: 0h Desc: 7 MSB of REF_B configuration
                                              // 7 most significant bits of REF_B configuration.
                                              // REF_B (% of Maximum Reference) = {(REF_B / 255) × 100}
            uint32_t REF_A                   : 8;  // R/W Reset: 0h Desc: Ref A configuration
                                              // Ref A configuration.
                                              // Ref A (% of Maximum Reference) = {(REF_A / 255) × 100}
            uint32_t REF_CLAMP1              : 8;  // R/W Reset: 0h Desc: Clamp Ref (% of Maximum Reference)
                                              // Clamp Ref configuration.
                                              // Clamp Ref (% of Maximum Reference) = {(REF_CLAMP1 / 255) × 100}
            uint32_t REF_OFF1                : 8;  // R/W Reset: 0h Desc: Turn off ref Configuration
                                              // Turn off reference configuration.
                                              // Turn off reference (% of Maximum Reference) = {(REF_OFF1 / 255) × 100}
            uint32_t PARITY                  : 1;  // R/W Reset: 0h Desc: Parity bit
                                              // 0h = No parity
                                              // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES4_Register;//QC

//REF_PROFILES5_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t RESERVED                : 6;  // R/W Reset: 0h Desc: Reserved
                                              // Reserved bits, always set to 0.

            uint32_t REF_E                   : 8;  // R/W Reset: 0h Desc: Ref E Configuration
                                              // Ref E configuration.
                                              // Ref E (% of Maximum Reference) = {(REF_E / 255) × 100}
            uint32_t REF_D                   : 8;  // R/W Reset: 0h Desc: Ref D configuration
                                              // Ref D configuration.
                                              // Ref D (% of Maximum Reference) = {(REF_D / 255) × 100}
            uint32_t REF_C                   : 8;  // R/W Reset: 0h Desc: Ref C configuration
                                              // Ref C configuration.
                                              // Ref C (% of Maximum Reference) = {(REF_C / 255) × 100}
            uint32_t REF_B                   : 1;  // R/W Reset: 0h Desc: 1 LSB of REF_B configuration
                                              // 1 least significant bit of REF_B configuration.
                                              // Ref B (% of Maximum Reference) = {(REF_B / 255) × 100}
            uint32_t PARITY                  : 1;  // R/W Reset: 0h Desc: Parity bit
                                              // 0h = No parity
                                              // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES5_Register;//QC
//REF_PROFILES6_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t RESERVED                : 15; // R/W Reset: 0h Desc: Reserved
                                              // Reserved bits, always set to 0.

            uint32_t REF_CLAMP2              : 8;  // R/W Reset: 0h Desc: Clamp Ref (% of Maximum Reference)
                                              // Clamp Ref configuration.
                                              // Clamp Ref (% of Maximum Reference) = {(REF_CLAMP2 / 255) × 100}
            uint32_t REF_OFF2                : 8;  // R/W Reset: 0h Desc: Turn off Ref Configuration
                                              // Turn off reference configuration.
                                              // Turn off Ref (% of Maximum Reference) = {(REF_OFF2 / 255) × 100}
            uint32_t PARITY                  : 1;  // R/W Reset: 0h Desc: Parity bit
                                              // 0h = No parity
                                              // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} REF_PROFILES6_Register;//QC






 
//*********************************************************************************************
//************************Internal_Algorithm_Configuration Registers***************************
//*********************************************************************************************
//INT_ALGO_1_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t REV_DRV_OPEN_LOOP_DEC       : 3;  // R/W Reset: 0h Desc: % of open loop acceleration to be applied during open loop deceleration in reverse drive
                                                  // Percentage of open loop acceleration to apply during open loop deceleration in reverse drive.
                                                  // 0h = 50%
                                                  // 1h = 60%
                                                  // 2h = 70%
                                                  // 3h = 80%
                                                  // 4h = 90%
                                                  // 5h = 100%
                                                  // 6h = 125%
                                                  // 7h = 150%
            uint32_t MPET_OPEN_LOOP_SLEW_RATE    : 3;  // R/W Reset: 0h Desc: Open loop acceleration for MPET
                                                  // Open loop acceleration rate for MPET.
                                                  // 0h = 0.1 Hz/s
                                                  // 1h = 0.5 Hz/s
                                                  // 2h = 1 Hz/s
                                                  // 3h = 2 Hz/s
                                                  // 4h = 3 Hz/s
                                                  // 5h = 5 Hz/s
                                                  // 6h = 10 Hz/s
                                                  // 7h = 20 Hz/s
            uint32_t MPET_OPEN_LOOP_SPEED_REF    : 2;  // R/W Reset: 0h Desc: Open Loop Speed Reference for MPET (% of MAXIMUM_SPEED)
                                                  // Open loop speed reference for MPET as a percentage of maximum speed.
                                                  // 0h = 15%
                                                  // 1h = 25%
                                                  // 2h = 35%
                                                  // 3h = 50%
            uint32_t MPET_OPEN_LOOP_CURR_REF     : 3;  // R/W Reset: 0h Desc: Open Loop Current Reference for MPET (% of BASE_CURRENT)
                                                  // Open loop current reference for MPET as a percentage of base current.
                                                  // 0h = 10%
                                                  // 1h = 20%
                                                  // 2h = 30%
                                                  // 3h = 40%
                                                  // 4h = 50%
                                                  // 5h = 60%
                                                  // 6h = 70%
                                                  // 7h = 80%
            uint32_t RESERVED1                   : 2;  // R/W Reset: 0h Desc: Reserved
                                                  // Reserved bits, always set to 0.
            uint32_t RESERVED2                   : 2;  // R/W Reset: 0h Desc: Reserved
                                                  // Reserved bits, always set to 0.
            uint32_t RESERVED3                   : 2;  // R/W Reset: 0h Desc: Reserved
                                                  // Reserved bits, always set to 0.
            uint32_t AUTO_HANDOFF_MIN_BEMF       : 3;  // R/W Reset: 0h Desc: Minimum BEMF for auto handoff
                                                  // Minimum Back-EMF required for automatic handoff.
                                                  // 0h = 0 mV
                                                  // 1h = 100 mV
                                                  // 2h = 200 mV
                                                  // 3h = 500 mV
                                                  // 4h = 1000 mV
                                                  // 5h = 2000 mV
                                                  // 6h = 2500 mV
                                                  // 7h = 3000 mV
            uint32_t ISD_TIMEOUT                 : 2;  // R/W Reset: 0h Desc: Timeout in case ISD is unable to reliably detect speed or direction
                                                  // Timeout duration if ISD cannot reliably detect speed or direction.
                                                  // 0h = 500 ms
                                                  // 1h = 750 ms
                                                  // 2h = 1000 ms
                                                  // 3h = 2000 ms
            uint32_t ISD_RUN_TIME                : 2;  // R/W Reset: 0h Desc: Persistence time for declaring motor is running
                                                  // Persistence time to declare the motor as running.
                                                  // 0h = 1 ms
                                                  // 1h = 5 ms
                                                  // 2h = 50 ms
                                                  // 3h = 100 ms
            uint32_t ISD_STOP_TIME               : 2;  // R/W Reset: 0h Desc: Persistence time for declaring motor has stopped
                                                  // Persistence time to declare the motor has stopped.
                                                  // 0h = 1 ms
                                                  // 1h = 5 ms
                                                  // 2h = 50 ms
                                                  // 3h = 100 ms
            uint32_t FAST_ISD_EN                 : 1;  // R/W Reset: 0h Desc: Enable fast speed detection during ISD
                                                  // Enable or disable fast speed detection during ISD.
                                                  // 0h = Disable Fast ISD
                                                  // 1h = Enable Fast ISD
            uint32_t SPEED_PIN_GLITCH_FILTER     : 2;  // R/W Reset: 0h Desc: Glitch filter applied on SPEED/WAKE pin in PWM and Frequency input mode
                                                  // Glitch filter settings for the SPEED/WAKE pin in PWM and frequency input mode.
                                                  // 0h = No Glitch Filter
                                                  // 1h = 0.2 µs
                                                  // 2h = 0.5 µs
                                                  // 3h = 1.0 µs
            uint32_t ACTIVE_BRAKE_SPEED_DELTA_LIMIT_EXIT : 2;  // R/W Reset: 0h Desc: Speed Reference difference (% of MAX_SPEED) to come out of Active Brake state
                                                  // Speed reference difference needed to exit the active brake state.
                                                  // 0h = 2.5%
                                                  // 1h = 5%
                                                  // 2h = 7.5%
                                                  // 3h = 10%
            uint32_t PARITY                      : 1;  // R/W Reset: 0h Desc: Parity bit
                                                  // Parity bit for error checking.
                                                  // 0h = No parity
                                                  // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} INT_ALGO_1_Register;//QC

//INT_ALGO_2_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t IPD_HIGH_RESOLUTION_EN      : 1;  // R/W Reset: 0h Desc: IPD high resolution enable
                                                  // Enable or disable high resolution for IPD (Input Power Detection).
                                                  // 0h = Disable
                                                  // 1h = Enable
            uint32_t MPET_KE_MEAS_PARAMETER_SELECT : 1; // R/W Reset: 0h Desc: MPET parameters selection
                                                  // Selects between normal motor operation parameters and MPET-specific parameters.
                                                  // 0h = Configured parameters for normal motor operation
                                                  // (e.g., OL_ACC_A1, OL_ACC_A2 for slew rate, OL_ILIMIT for current reference, OPN_CL_HANDOFF_THR for speed reference).
                                                  // 1h = MPET specific parameters
                                                  // (e.g., MPET_OPEN_LOOP_SLEW_RATE for slew rate, MPET_OPEN_LOOP_CURR_REF for current reference, MPET_OPEN_LOOP_SPEED_REF for speed reference).
            uint32_t RESERVED1                   : 1;  // R/W Reset: 0h Desc: Reserved
                                                  // Reserved bit, always set to 0.
            uint32_t ACTIVE_BRAKE_BUS_CURRENT_SLEW_RATE : 3; // R/W Reset: 0h Desc: Bus Current slew rate during active braking (A/s)
                                                  // Slew rate of bus current during active braking.
                                                  // 0h = 10 A/s
                                                  // 1h = 50 A/s
                                                  // 2h = 100 A/s
                                                  // 3h = 250 A/s
                                                  // 4h = 500 A/s
                                                  // 5h = 1000 A/s
                                                  // 6h = 5000 A/s
                                                  // 7h = No Limit
            uint32_t CL_SLOW_ACC                 : 4;  // R/W Reset: 0h Desc: Closed loop acceleration when estimator is not yet fully aligned after transition to closed loop
                                                  // Acceleration rate for the closed loop when the estimator is not yet fully aligned right after transitioning to closed loop mode.
                                                  // Speed Mode (Hz/s), Power Mode (W/s), Current Mode (A/s), Voltage Mode (0.1% modulation index per second)
                                                  // 0h = 0.1
                                                  // 1h = 1
                                                  // 2h = 2
                                                  // 3h = 3
                                                  // 4h = 5
                                                  // 5h = 10
                                                  // 6h = 20
                                                  // 7h = 30
                                                  // 8h = 40
                                                  // 9h = 50
                                                  // Ah = 100
                                                  // Bh = 200
                                                  // Ch = 500
                                                  // Dh = 750
                                                  // Eh = 1000
                                                  // Fh = 2000
            uint32_t FLUX_WEAKENING_EN           : 1;  // R/W Reset: 0h Desc: Flux Weakening Enable
                                                  // Enable or disable flux weakening control.
                                                  // 0h = Flux Weakening Disabled
                                                  // 1h = Flux Weakening Enabled
            uint32_t FLUX_WEAKENING_KI           : 10; // R/W Reset: 0h Desc: 10-bit value for flux weakening Ki
                                                  // 10-bit value for the integral gain (Ki) of the flux weakening control.
                                                  // FLUX_WEAKENING_KI is divided into two sections:
                                                  // SCALE(9:8) and VALUE(7:0)
                                                  // Ki = 10.0 × VALUE / 10^SCALE
            uint32_t FLUX_WEAKENING_KP           : 10; // R/W Reset: 0h Desc: 10-bit value for flux weakening Kp
                                                  // 10-bit value for the proportional gain (Kp) of the flux weakening control.
                                                  // FLUX_WEAKENING_KP is divided into two sections:
                                                  // SCALE(9:8) and VALUE(7:0)
                                                  // Kp = 0.1 × VALUE / 10^SCALE
            uint32_t PARITY                      : 1;  // R/W Reset: 0h Desc: Parity bit
                                                  // Parity bit for error checking.
                                                  // 0h = No parity
                                                  // 1h = Parity enabled
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} INT_ALGO_2_Register;//QC


 
//*********************************************************************************************
//******************************Hardware_Configuration Registers*******************************
//*********************************************************************************************
//PIN_CONFIG Register Definition//QC2
typedef struct {
    union {
        struct {
            uint32_t SPEED_MODE                : 2;  // R/W Reset: 0h - Configure Reference Command mode from Speed pin
                                                     // 0h = Analog Mode
                                                     // 1h = Controlled by Duty Cycle of SPEED Input Pin
                                                     // 2h = Register Override mode
                                                     // 3h = Controlled by Frequency of SPEED Input Pin
            uint32_t BRAKE_INPUT               : 2;  // R/W Reset: 0h - Brake pin override
                                                     // 0h = Hardware Pin BRAKE
                                                     // 1h = Override pin and brake according to BRAKE_PIN_MODE
                                                     // 2h = Override pin and do not brake / align
                                                     // 3h = Hardware Pin BRAKE
            uint32_t RESERVED_4                : 1;  // R/W Reset: 0h - Reserved
            uint32_t BRAKE_PIN_MODE            : 1;  // R/W Reset: 0h - Brake Pin Mode
                                                     // 0h = Low side Brake
                                                     // 1h = Reserved
            uint32_t RESERVED_6                : 1;  // R/W Reset: 0h - Reserved
            uint32_t FG_FAULT_CONFIG           : 2;  // R/W Reset: 0h - FG signal behavior during fault
                                                     // 0h = FG is Hi-Z (Externally Pulled up)
                                                     // 1h = FG is Hi-Z (Externally Pulled up)
                                                     // 2h = FG is pulled to Low
                                                     // 3h = FG active till BEMF drops below BEMF threshold defined by FG_BEMF_THR if FG_CONFIG is 1
            uint32_t FG_IDLE_CONFIG            : 2;  // R/W Reset: 0h - FG Configuration During Stop
                                                     // 0h = FG continues and end state not defined
                                                     // 1h = FG is Hi-Z (Externally Pulled up)
                                                     // 2h = FG is pulled to Low
                                                     // 3h = FG is Hi-Z (Externally Pulled up)
            uint32_t MAX_POWER                 : 11; // R/W Reset: 0h - Maximum power (Watts)
                                                     // 0-1023 = 1 × Bit Value
                                                     // 1024-2047 = 2 × (Bit Value - 1024) + 1024
            uint32_t LEAD_ANGLE                : 5;  // R/W Reset: 0h - Lead Angle (deg)
                                                     // 0-15 = 1 × Bit Value
                                                     // 15-31 = 2 × (Bit Value - 15) + 15
            uint32_t VDC_FILTER_DISABLE          : 1;  // R/W Reset: 0h - Vdc filter disable
                                                     // 0h = Vdc filter Enable
                                                     // 1h = Vdc filter Disable
            uint32_t FLUX_WEAKENING_CURRENT_RATIO : 3;  // R/W Reset: 0h - Max value of Flux Weakening Current Reference as % of ILIMIT
                                                     // 0h = Only circular limit in place
                                                     // 1h = 80%
                                                     // 2h = 70%
                                                     // 3h = 60%
                                                     // 4h = 50%
                                                     // 5h = 40%
                                                     // 6h = 30%
                                                     // 7h = 20%
            uint32_t PARITY                    : 1;  // R/W Reset: 0h - Parity bit
        };
        uint32_t raw_data;
    };
} PIN_CONFIG_Register;

//DEVICE_CONFIG1 Register Definition//QC2
typedef struct {
    union {
        struct {
            uint32_t BUS_VOLT                  : 2;  // R/W Reset: 0h - Maximum DC Bus Voltage Configuration (V)
                                                     // 0h = 15 V
                                                     // 1h = 30 V
                                                     // 2h = 60 V
                                                     // 3h = Not defined
            uint32_t PULLUP_ENABLE             : 1;  // R/W Reset: 0h - Internal Pull up Enable for nFault and FG Pins
                                                     // 0h = Disable
                                                     // 1h = Enable
            uint32_t SLEW_RATE_I2C_PINS        : 2;  // R/W Reset: 0h - Slew Rate Control for I2C Pins
                                                     // 0h = 4.8 mA
                                                     // 1h = 3.9 mA
                                                     // 2h = 1.86 mA
                                                     // 3h = 30.8 mA
            uint32_t RESERVED_5_19             : 15; // R/W Reset: 0h - Reserved (bits 5-19)
            
            uint32_t I2C_SLAVE_ADDR            : 7;  // R/W Reset: 0h - I2C slave address
            
            uint32_t RESERVED_27               : 1;  // R/W Reset: 0h - Reserved (bit 27)
            
            uint32_t DAC_SOX_ANA_CONFIG        : 2;  // R/W Reset: 0h - Pin 33 configuration
                                                     // 0h = DACOUT
                                                     // 1h = CSA_OUT
                                                     // 2h = ANA_ON_PIN
                                                     // 3h = CSA_OUT
            
            uint32_t MTPA_EN                   : 1;  // R/W Reset: 0h - Enable Maximum Torque Per Ampere Operation
                                                     // 0h = MTPA disabled
                                                     // 1h = MTPA enabled
            
            uint32_t PARITY                    : 1;  // R/W Reset: 0h - Parity bit
        };
        uint32_t raw_data;
    };
} DEVICE_CONFIG1_Register;



 
 
//DEVICE_CONFIG2 Register Definition//QC2
typedef struct {
    union {
        struct {
            uint32_t EXT_WD_FAULT_MODE          : 1;  // R/W Reset: 0h - External Watchdog Fault Mode
                                                      // 0h = Report Only
                                                      // 1h = Latch with Hi-z
            uint32_t RESERVED_1                 : 1;  // R/W Reset: 0h - Reserved
            uint32_t EXT_WD_CONFIG              : 2;  // R/W Reset: 0h - External Watchdog Configuration in I2C mode
                                                      // 0h = 1s
                                                      // 1h = 2s
                                                      // 2h = 5s
                                                      // 3h = 10s
            uint32_t EXT_WD_EN                  : 1;  // R/W Reset: 0h - Enable external Watch Dog
                                                      // 0h = Disable
                                                      // 1h = Enable
            uint32_t EXT_CLK_CONFIG             : 3;  // R/W Reset: 0h - External Clock Configuration
                                                      // 0h = 8KHz
                                                      // 1h = 16KHz
                                                      // 2h = 32KHz
                                                      // 3h = 64KHz
                                                      // 4h = 128 KHz
                                                      // 5h = 256 KHz
                                                      // 6h = 512KHz
                                                      // 7h = 1024 KHz
            uint32_t EXT_CLK_EN                 : 1;  // R/W Reset: 0h - Enable External Clock mode
                                                      // 0h = Disable
                                                      // 1h = Enable
            uint32_t CLK_SEL                    : 2;  // R/W Reset: 0h - Clock Source
                                                      // 0h = Internal Oscillator
                                                      // 1h = N/A
                                                      // 2h = N/A
                                                      // 3h = External Clock input
            uint32_t DEV_MODE                   : 1;  // R/W Reset: 0h - Device mode select
                                                      // 0h = Standby Mode
                                                      // 1h = Sleep Mode
            uint32_t DYNAMIC_VOLTAGE_GAIN_EN    : 1;  // R/W Reset: 0h - Adjust voltage gain for optimal resolution
                                                      // 0h = Disabled
                                                      // 1h = Enabled
            uint32_t RESERVED_13                : 1;  // R/W Reset: 0h - Reserved
            uint32_t SLEEP_ENTRY_TIME           : 2;  // R/W Reset: 0h - Sleep entry time threshold
                                                      // 0h = 50µs
                                                      // 1h = 200µs
                                                      // 2h = 20ms
                                                      // 3h = 200ms
            uint32_t INPUT_MAXIMUM_FREQ         : 15; // R/W Reset: 0h - Max frequency input for speed pin control mode
            uint32_t PARITY                     : 1;  // R/W Reset: 0h - Parity bit
        };
        uint32_t raw_data;
    };
} DEVICE_CONFIG2_Register;


//PERI_CONFIG1 Register Definition//QC2
typedef struct {
    union {
        struct {
            uint32_t SALIENCY_PERCENTAGE        : 4;  // R/W Reset: 0h - Saliency Percentage ((Lq-Ld) × 100)/(4 × (Lq+Ld))
            uint32_t CTRL_MODE                  : 2;  // R/W Reset: 0h - Control mode
                                                     // 0h = Speed Control
                                                     // 1h = Power Control
                                                     // 2h = Current Control
                                                     // 3h = Modulation index Control
            uint32_t FLUX_WEAKENING_REFERENCE   : 2;  // R/W Reset: 0h - Modulation Index Reference in Flux Weakening mode
                                                     // 0h = 70%
                                                     // 1h = 80%
                                                     // 2h = 90%
                                                     // 3h = 95%
            uint32_t RESERVED_8                 : 1;  // R/W Reset: 0h - Reserved
            uint32_t SPD_RANGE_SELECT           : 1;  // R/W Reset: 0h - SPEED/WAKE pin PWM input frequency selection
                                                     // 0h = 325Hz to 100KHz speed PWM input
                                                     // 1h = 10Hz to 325Hz speed PWM input
            uint32_t ACTIVE_BRAKE_MOD_INDEX_LIMIT : 3;  // R/W Reset: 0h - Modulation Index limit for active braking
                                                     // 0h = 0%
                                                     // 1h = 40%
                                                     // 2h = 50%
                                                     // 3h = 60%
                                                     // 4h = 70%
                                                     // 5h = 80%
                                                     // 6h = 90%
                                                     // 7h = 100%
            uint32_t ACTIVE_BRAKE_SPEED_DELTA_LIMIT_ENTRY : 4;  // R/W Reset: 0h - Speed Reference difference to enter Active Brake state
                                                     // 0h = 2.5%
                                                     // 1h = 5%
                                                     // 2h = 10%
                                                     // 3h = 15%
                                                     // 4h = 20%
                                                     // 5h = 25%
                                                     // 6h = 30%
                                                     // 7h = 35%
                                                     // 8h = 40%
                                                     // 9h = 45%
                                                     // Ah = 50%
                                                     // Bh = 60%
                                                     // Ch = 70%
                                                     // Dh = 80%
                                                     // Eh = 90%
                                                     // Fh = 100%
						uint32_t RESERVED_9                 : 1;  // R/W Reset: 0h - Reserved
            uint32_t DIR_CHANGE_MODE            : 1;  // R/W Reset: 0h - Response to change of DIR pin status
                                                     // 0h = Follow motor stop options and ISD routine on detecting DIR change
                                                     // 1h = Change direction via Reverse Drive while continuously driving the motor
            uint32_t DIR_INPUT                  : 2;  // R/W Reset: 0h - DIR pin override
                                                     // 0h = Hardware Pin DIR
                                                     // 1h = Override DIR pin with clockwise rotation OUTA-OUTB-OUTC
                                                     // 2h = Override DIR pin with counterclockwise rotation OUTA-OUTC-OUTB
                                                     // 3h = Hardware Pin DIR
            uint32_t BUS_CURRENT_LIMIT_ENABLE   : 1;  // R/W Reset: 0h - Bus Current Limit Enable
                                                     // 0h = Disable
                                                     // 1h = Enable
            uint32_t BUS_CURRENT_LIMIT          : 4;  // R/W Reset: 0h - Bus Current Limit (% of BASE_CURRENT)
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
            uint32_t DIG_DEAD_TIME              : 4;  // R/W Reset: 0h - Dead time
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
            uint32_t SPREAD_SPECTRUM_MODULATION_DIS : 1;  // R/W Reset: 1h - Spread Spectrum Modulation Disable
                                                     // 0h = Enabled
                                                     // 1h = Disabled
            uint32_t PARITY                     : 1;  // R/W Reset: 0h - Parity bit
        };
        uint32_t raw_data;
    };
} PERI_CONFIG1_Register;
 
//GD_CONFIG1 Register Definition//QC2
typedef struct {
    union {
        struct {
            uint32_t CSA_GAIN          : 2;  // R/W Reset: 0h - Current Sense Amplifier (CSA) Gain
                                             // 00b = 5 V/V
                                             // 01b = 10 V/V
                                             // 10b = 20 V/V
                                             // 11b = 40 V/V

            uint32_t RESERVED_1        : 1;  // R/W Reset: 0h - Reserved

            uint32_t SEL_VDS_LVL       : 4;  // R/W Reset: 0h - Select the VDS_OCP Levels
                                             // 00000b = 0.06 V
                                             // 00001b = 0.12 V
                                             // 00010b = 0.18 V
                                             // 00011b = 0.24 V
                                             // 00100b = 0.3 V
                                             // 00101b = 0.36 V
                                             // 00110b = 0.42 V
                                             // 00111b = 0.48 V
                                             // 01000b = 0.6 V
                                             // 01001b = 0.6 V
                                             // 01010b = 0.72 V
                                             // 01011b = 0.84 V
                                             // 01100b = 1.0 V
                                             // 01101b = 1.2 V
                                             // 01110b = 1.4 V
                                             // 01111b = 1.6 V
                                             // 10000b = 1.8 V
                                             // 10001b = 2.0 V

            uint32_t RESERVED_2        : 1;  // R/W Reset: 0h - Reserved

            uint32_t DIS_VDS_FLT       : 1;  // R/W Reset: 0h - Disable VDS Fault
                                             // 0b = Enable VDS Fault
                                             // 1b = Disable VDS Fault

            uint32_t DIS_SNS_FLT       : 1;  // R/W Reset: 0h - Disable Sense Fault
                                             // 0b = Enable SNS OCP Fault
                                             // 1b = Disable SNS OCP Fault
																						 
						uint32_t RESERVED_4        : 5;  // R/W Reset: 0h - Reserved
						
            uint32_t OTS_AUTO_RECOVERY : 1;  // R/W Reset: 0h - OTS Auto Recovery
                                             // 0b = OTS Latched Fault
                                             // 1b = OTS Auto Recovery

            uint32_t DIS_BST_FLT       : 1;  // R/W Reset: 0h - Disable BST Fault
                                             // 0b = Enable BST Fault
                                             // 1b = Disable BST Fault

            uint32_t RESERVED_3        : 3;  // R/W Reset: 0h - Reserved

            uint32_t GVDD_UV_MODE      : 1;  // R/W Reset: 0h - GVDD Under Voltage Fault Mode
                                             // 0b = Latch Mode
                                             // 1b = Retry after tLCK_RETRY

            uint32_t BST_UV_MODE       : 1;  // R/W Reset: 0h - BST Under Voltage Fault Mode
                                             // 0b = Latch Mode
                                             // 1b = Retry after tLCK_RETRY

            uint32_t VDS_FLT_MODE      : 1;  // R/W Reset: 0h - VDS Over Current Fault Mode
                                             // 0b = Latch Mode
                                             // 1b = Retry after tLCK_RETRY

            uint32_t SNS_FLT_MODE      : 1;  // R/W Reset: 0h - Sense Over Current Fault Mode
                                             // 0b = Latch Mode
                                             // 1b = Retry after tLCK_RETRY

            uint32_t BST_CHRG_TIME     : 2;  // R/W Reset: 0h - Bootstrap Capacitor Charging Time
                                             // 00b = 0 ms
                                             // 01b = 3 ms
                                             // 10b = 6 ms
                                             // 11b = 12 ms

            uint32_t RESERVED_6        : 5;  // R/W Reset: 0h - Reserved

            uint32_t PARITY            : 1;  // R/W Reset: 0h - Parity bit
        };
        uint32_t raw_data;
    };
} GD_CONFIG1_Register;

 
//GD_CONFIG2 Register Definition//QC2
typedef struct {
    union {
        struct {
					uint32_t BASE_CURRENT :15;// R/W Reset: 0h - Base current (15 bit value) calculated based on gain settings
																		//Base Current in Ampere = 1.5/(RSENSE × CSA_GAIN)
																		//BASE_CURRENT = Base Current in Ampere × 32768/1200
																		//Example: for 15A, enter 15 × 32768 / 1200
            uint32_t RESERVED_2                 : 16;  // R/W Reset: 0h - Reserved
            uint32_t PARITY                     : 1;  // R/W Reset: 0h - Parity bit
        };
        uint32_t raw_data;
    };
} GD_CONFIG2_Register;



//*********************************************************************************************
//******************************Fault_ConfigurationRegisters***********************************
//*********************************************************************************************
// FAULT_CONFIG1 Register Definition//QC2
typedef struct {
    union {
        struct {
            uint32_t SATURATION_FLAGS_EN       : 1;  // R/W Reset: 0h - Enable indication of current loop and speed loop saturation
                                                    // 0h = Disable
                                                    // 1h = Enable
            uint32_t IPD_FREQ_FAULT_EN         : 1;  // R/W Reset: 0h - IPD frequency fault Enable
                                                    // 0h = Disable
                                                    // 1h = Enable
            uint32_t IPD_TIMEOUT_FAULT_EN      : 1;  // R/W Reset: 0h - IPD timeout fault Enable
                                                    // 0h = Disable
                                                    // 1h = Enable
            uint32_t MTR_LCK_MODE              : 4;  // R/W Reset: 0h - Motor lock mode
                                                    // 0h = Latched fault
                                                    // 1h = Low side brake
                                                    // 2h = Auto retry
                                                    // 3h = Low side brake with auto retry
            uint32_t LCK_RETRY                 : 4;  // R/W Reset: 0h - Lock detection retry time
                                                    // 0h = 300 ms
                                                    // 1h = 500 ms
                                                    // ... up to Fh = 14 s
					  uint32_t LOCK_ILIMIT_DEG           : 4; // R/W Reset: 0h - Lock detection current limit deglitch time
                                                    // 0h = No deglitch
                                                    // ... up to Fh = 1000 ms
            uint32_t LOCK_ILIMIT_MODE          : 4;  // R/W Reset: 0h - Lock current limit mode
                                                    // 0h = Latched fault
                                                    // Fh = Disabled
            uint32_t LOCK_ILIMIT               : 4;  // R/W Reset: 0h - ADC based lock detection current threshold
                                                    // 0h = 5% of BASE_CURRENT
                                                    // ... up to Fh = 95% of BASE_CURRENT
            uint32_t HW_LOCK_ILIMIT            : 4;  // R/W Reset: 0h - Comparator based lock detection current limit
                                                    // 0h = 5% of BASE_CURRENT
                                                    // ... up to Fh = 95% of BASE_CURRENT
            uint32_t ILIMIT                    : 4;  // R/W Reset: 0h - Current limit setting
                                                    // 0h = 5% of BASE_CURRENT
                                                    // ... up to Fh = 95% of BASE_CURRENT

            uint32_t PARITY                    : 1;  // R/W Reset: 0h - Parity bit
                                                    // 0h = Even parity
                                                    // 1h = Odd parity
        };
        uint32_t raw_data;
    };
} FAULT_CONFIG1_t;
// FAULT_CONFIG2 Register Definition //QC2
typedef struct {
    union {
        struct {
            uint32_t AUTO_RETRY_TIMES          : 3;  // R/W Reset: 0h - Automatic retry attempts for faults
                                                    // 0h = No Limit
                                                    // 1h = 2 retries
                                                    // ... up to 7h = 20 retries
            uint32_t MAX_VM_MODE               : 1;  // R/W Reset: 0h - DC Bus Overvoltage Fault Recovery Mode
                                                    // 0h = Latch on Overvoltage
                                                    // 1h = Automatic clear if voltage in bounds
            uint32_t MAX_VM_MOTOR              : 3;  // R/W Reset: 0h - DC Bus Overvoltage for running motor
                                                    // 0h = No Limit
                                                    // 1h = 10.0 V
                                                    // ... up to 7h = 60.0 V
            uint32_t MIN_VM_MODE               : 1;  // R/W Reset: 0h - DC Bus Undervoltage Fault Recovery Mode
                                                    // 0h = Latch on Undervoltage
                                                    // 1h = Automatic clear if voltage in bounds
            uint32_t MIN_VM_MOTOR              : 3;  // R/W Reset: 0h - DC Bus Undervoltage for running motor
                                                    // 0h = No Limit
                                                    // ... up to 7h = 15.0 V
            uint32_t VM_UV_OV_HYS              : 1;  // R/W Reset: 0h - Hysteresis for DC Bus Undervoltage/Overvoltage Auto Recovery
                                                    // 0h = 0.5V for UV, 1V for OV
                                                    // 1h = 1V for UV, 2V for OV
            uint32_t HW_LOCK_ILIMIT_DEG        : 3;  // R/W Reset: 0h - Hardware Lock Detection Current Limit Deglitch Time
                                                    // 0h = No Deglitch
                                                    // 1h = 1 us
                                                    // ... up to 7h = 7 us
            uint32_t HW_LOCK_ILIMIT_MODE       : 4;  // R/W Reset: 0h - Hardware Lock Detection Current Mode
                                                    // 0h = Latched fault
                                                    // ... up to Fh = Disabled
           

            uint32_t NO_MTR_THR                : 3;  // R/W Reset: 0h - No motor lock threshold (% of BASE_CURRENT)
                                                    // 0h = 1%
                                                    // ... up to 7h = 20%
         
						uint32_t ABNORMAL_BEMF_THR         : 3;  // R/W Reset: 0h - Abnormal BEMF lock threshold (% of expected BEMF)
                                                    // 0h = 40%
          
						uint32_t LOCK_ABN_SPEED            : 3;  // R/W Reset: 0h - Abnormal speed lock threshold (% of MAX_SPEED)
                                                    // 0h = 130%
          
						uint32_t LOCK3_EN                  : 1;  // R/W Reset: 0h - Lock 3 (No Motor) Enable
                                                    // 0h = Disable
            
						uint32_t LOCK2_EN                  : 1;  // R/W Reset: 0h - Lock 2 (Abnormal BEMF) Enable
                                                    // 0h = Disable
                                                    // 1h = Enable                                                                                                  // ... up to 7h = 200%                                                    // ... up to 7h = 70%

						uint32_t LOCK1_EN                  : 1;  // R/W Reset: 0h - Lock 1 (Abnormal Speed) Enable
                                                    // 0h = Disable
                                                    // 1h = Enable


            uint32_t PARITY                    : 1;  // R/W Reset: 0h - Parity bit
                                                    // 0h = Even parity
                                                    // 1h = Odd parity
        };
        uint32_t raw_data;
    };
} FAULT_CONFIG2_t;



//################################################################################################################################
//*******************************************END OF 7.7 EEPROM (Non-Volatile) Register Map****************************************
//################################################################################################################################
//GATE_DRIVER_FAULT_STATUS_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t RESERVED        : 24; // R Reset: 0h Desc: Reserved bits, always set to 0.
                                           // Reserved.

            uint32_t DRV_OFF         : 1;  // R Reset: 0h Desc: DRV OFF STATUS
                                           // 0h = DRV is ON
                                           // 1h = DRVOff state detected.

            uint32_t GVDD_UV_FLT     : 1;  // R Reset: 0h Desc: GVDD UV fault status
                                           // 0h = No GVDD undervoltage condition is detected on VM
                                           // 1h = GVDD undervoltage condition is detected on VM.

            uint32_t BST_UV_FAULT    : 1;  // R Reset: 0h Desc: Boot Strap UV protection status
                                           // 0h = No BST undervoltage condition is detected on VM
                                           // 1h = BST undervoltage condition is detected on VM.

            uint32_t OCP_SNS_FAULT   : 1;  // R Reset: 0h Desc: Overcurrent Sense Fault status
                                           // 0h = No overcurrent condition is detected
                                           // 1h = Overcurrent condition is detected.

            uint32_t OCP_VDS_FAULT   : 1;  // R Reset: 0h Desc: Overcurrent VDS Fault status
                                           // 0h = No overcurrent condition is detected
                                           // 1h = Overcurrent condition is detected.

            uint32_t OTS_FAULT       : 1;  // R Reset: 0h Desc: Over Temperature Fault
                                           // 0h = No overtemperature warning/shutdown is detected
                                           // 1h = Overtemperature warning/shutdown is detected.

            uint32_t RESERVED2       : 1;  // R Reset: 0h Desc: Reserved bit
                                           // Reserved.

            uint32_t DRIVER_FAULT    : 1;  // R Reset: 0h Desc: Logic OR of driver fault registers
                                           // 0h = No Gate Driver fault condition is detected
                                           // 1h = Gate Driver fault condition is detected.
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register.
    };
} GATE_DRIVER_FAULT_STATUS_Register;
//CONTROLLER_FAULT_STATUS_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t RESERVED            : 3;  // R Reset: 0h Desc: Reserved
                                              // Reserved bits, always set to 0.

            uint32_t WATCHDOG_FAULT       : 1;  // R Reset: 0h Desc: Indicates Watchdog fault
                                              // 0h = No fault detected
                                              // 1h = Watchdog fault detected.

            uint32_t RESERVED2            : 10;  // R Reset: 0h Desc: Reserved
                                              // Reserved bits, always set to 0.

            uint32_t CURRENT_LOOP_SATURATION : 1;  // R Reset: 0h Desc: Indicates current loop saturation
                                                  // 0h = No saturation detected
                                                  // 1h = Current loop saturation detected.

            uint32_t SPEED_LOOP_SATURATION  : 1;  // R Reset: 0h Desc: Indicates speed loop saturation
                                                  // 0h = No saturation detected
                                                  // 1h = Speed loop saturation detected.

            uint32_t DCBUS_OVER_VOLTAGE   : 1;  // R Reset: 0h Desc: Indicates DC bus overvoltage fault
                                              // 0h = No overvoltage detected
                                              // 1h = Overvoltage detected.

            uint32_t DCBUS_UNDER_VOLTAGE  : 1;  // R Reset: 0h Desc: Indicates DC bus undervoltage fault
                                              // 0h = No undervoltage detected
                                              // 1h = Undervoltage detected.

            uint32_t HW_LOCK_LIMIT        : 1;  // R Reset: 0h Desc: Indicates Hardware Lock limit fault
                                              // 0h = No fault detected
                                              // 1h = Hardware Lock limit fault detected.

            uint32_t LOCK_LIMIT           : 1;  // R Reset: 0h Desc: Indicates Lock limit fault
                                              // 0h = No fault detected
                                              // 1h = Lock limit fault detected.

            uint32_t MTR_LCK              : 1;  // R Reset: 0h Desc: Indicates when one of the motor lock is triggered
                                              // 0h = No motor lock detected
                                              // 1h = Motor lock detected.

            uint32_t NO_MTR               : 1;  // R Reset: 0h Desc: Indicates No Motor fault
                                              // 0h = No fault detected
                                              // 1h = No motor fault detected.

            uint32_t ABN_BEMF             : 1;  // R Reset: 0h Desc: Indicates Abnormal BEMF motor lock condition
                                              // 0h = No abnormal condition detected
                                              // 1h = Abnormal BEMF motor lock condition detected.

            uint32_t ABN_SPEED            : 1;  // R Reset: 0h Desc: Indicates Abnormal speed motor lock condition
                                              // 0h = No abnormal condition detected
                                              // 1h = Abnormal speed motor lock condition detected.

            uint32_t MPET_BEMF_FAULT      : 1;  // R Reset: 0h Desc: Indicates error during BEMF constant measurement
                                              // 0h = No error detected
                                              // 1h = Error detected.

            uint32_t RESERVED3            : 1;  // R Reset: 0h Desc: Reserved
                                              // Reserved bits, always set to 0.

            uint32_t BUS_CURRENT_LIMIT_STATUS : 1;  // R Reset: 0h Desc: Indicates status of Bus Current limit
                                                    // 0h = No limit exceeded
                                                    // 1h = Bus Current limit exceeded.

            uint32_t RESERVED4            : 1;  // R Reset: 0h Desc: Reserved
                                              // Reserved bits, always set to 0.

            uint32_t IPD_T1_FAULT         : 1;  // R Reset: 0h Desc: Indicates IPD T1 fault
                                              // 0h = No fault detected
                                              // 1h = IPD T1 fault detected.

            uint32_t IPD_FREQ_FAULT       : 1;  // R Reset: 0h Desc: Indicates IPD frequency fault
                                              // 0h = No fault detected
                                              // 1h = IPD frequency fault detected.

            uint32_t RESERVED5            : 1;  // R Reset: 0h Desc: Reserved
                                              // Reserved bits, always set to 0.

            uint32_t CONTROLLER_FAULT     : 1;  // R Reset: 0h Desc: Logic OR of Controller FAULT status registers
                                              // 0h = No fault detected
                                              // 1h = Controller fault detected.
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register.
    };
} CONTROLLER_FAULT_STATUS_Register;
//ALGO_DEBUG1_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t RESERVED                : 10; // W  Reset: 0h  Desc: Reserved
                                                  // Reserved bits, always set to 0.
            uint32_t FORCE_ALIGN_ANGLE_SRC_SEL : 1; // W  Reset: 0h  Desc: Force Align Angle State Source Select
                                                  // 0h = Force Align Angle defined by ALIGN_ANGLE
                                                  // 1h = Force Align Angle defined by FORCED_ALIGN_ANGLE
            uint32_t FORCE_ISD_EN             : 1; // W  Reset: 0h  Desc: Force ISD enable
                                                  // 0h = Disable Force ISD state
                                                  // 1h = Enable Force ISD state
            uint32_t FORCE_IPD_EN             : 1; // W  Reset: 0h  Desc: Force IPD enable
                                                  // 0h = Disable Force IPD state
                                                  // 1h = Enable Force IPD state
            uint32_t FORCE_SLOW_FIRST_CYCLE_EN: 1; // W  Reset: 0h  Desc: Force Slow First Cycle enable
                                                  // 0h = Disable Force Slow First Cycle state
                                                  // 1h = Enable Force Slow First Cycle state
            uint32_t FORCE_ALIGN_EN           : 1; // W  Reset: 0h  Desc: Force Align enable
                                                  // 0h = Disable Force Align state
                                                  // 1h = Enable Force Align state
            uint32_t CLOSED_LOOP_DIS          : 1; // W  Reset: 0h  Desc: Disable Closed Loop
                                                  // 0h = Enable Closed Loop
                                                  // 1h = Disable Closed Loop
            uint32_t DIGITAL_SPEED_CTRL       : 15; // W  Reset: 0h  Desc: Digital Speed Control
                                                  // Digital Duty Command through I2C
                                                  // If OVERRIDE = 1, then SPEED_MODE is using DIGITAL_SPEED_CTRL
            uint32_t SPEED_OVER_RIDE          : 1;  // W  Reset: 0h  Desc: Speed override
                                                  // Use to control the SPEED_MODE bits
                                                  // 0h = SPEED_MODE using Analog/PWM mode
                                                  // 1h = SPEED_MODE using DIGITAL_SPEED_CTRL
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} ALGO_DEBUG1_Register;
//ALGO_DEBUG2_Register//QC2
typedef struct {
    union {
        struct {
					
uint32_t MPET_WRITE_SHADOW            : 1;  // W Reset: 0h
					
uint32_t MPET_MECH                    : 1;  // W Reset: 0h
													// Enables motor mechanical parameter measurement during motor parameter measurement routine.
													// 0h = Disables motor mechanical parameter measurement.
													// 1h = Enables motor mechanical parameter measurement.                                           // Write measured parameters to shadow register when set to 1.

uint32_t MPET_KE                      : 1;  // W Reset: 0h
													// Enables motor BEMF constant measurement during motor parameter measurement routine.
													// 0h = Disables motor BEMF constant measurement.
													// 1h = Enables motor BEMF constant measurement.

uint32_t RESERVED                     : 2;  // W Reset: 0h
					
													// Reserved bits
uint32_t MPET_CMD                     : 1;  // W Reset: 0h
													// Initiates motor parameter measurement routine when set to 1.
					
uint32_t FORCE_VQ_CURRENT_LOOP_DIS    : 10; // W Reset: 0h
													// Control when current loop and speed loop are disabled.
													// If CURRENT_LOOP_DIS = 0b1, then Vq is controlled using FORCE_VQ_CURRENT_LOOP_DIS.
													// Valid values: 0 to 500 and 524 to 1024
													
uint32_t FORCE_VD_CURRENT_LOOP_DIS    : 10; // W Reset: 0h
													// Control when current loop and speed loop are disabled.
													// If CURRENT_LOOP_DIS = 0b1, then Vd is controlled using FORCE_VD_CURRENT_LOOP_DIS.
													// Valid values: 0 to 500 and 524 to 1024
													
uint32_t CURRENT_LOOP_DIS             : 1;  // W Reset: 0h
													// Control the Force_VD_CURRENT_LOOP_DIS and Force_VQ_CURRENT_LOOP_DIS.
													// 0h = Enable current loop
													// 1h = Disable current loop
													
uint32_t FORCE_RECIRCULATE_STOP_EN    : 1;  // W Reset: 0h
													// Force recirculate stop enable.
													// 0h = Disable Force recirculate stop
													// 1h = Enable Force recirculate stop																			
													
uint32_t FORCE_RECIRCULATE_STOP_SECTOR : 3;  // W Reset: 0h
													 // Use to do the recirculation at specific sector during force motor stop condition.
													 // 0h = The last sector before stop condition
													 // 1h = Sector1
													 // 2h = Sector2
													 // 3h = Sector3
													 // 4h = Sector4
													 // 5h = Sector5
													 // 6h = Sector6
													 // 7h = The last sector before stop condition



uint32_t RESERVED1                     : 1;  // W Reset: 0h // Reserved bits

  



        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} ALGO_DEBUG2_Register;
//CURRENT_PI_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t CURRENT_LOOP_KP     : 16;  // R Reset: 0h Desc: 10 bit for current loop kp
                                                // Same Scaling as CURR_LOOP_KP
            uint32_t CURRENT_LOOP_KI     : 16;  // R Reset: 0h Desc: 10 bit for current loop ki
                                                // Same Scaling as CURR_LOOP_KI
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} CURRENT_PI_Register;
//SPEED_PI_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t SPEED_LOOP_KP       : 16;  // R Reset: 0h Desc: 10 bit for speed loop kp
                                                // Same Scaling as SPD_LOOP_KI
            uint32_t SPEED_LOOP_KI       : 16;  // R Reset: 0h Desc: 10 bit for speed loop ki
                                                // Same Scaling as SPD_LOOP_KP
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} SPEED_PI_Register;
//DAC_1_Register//QC2
typedef struct {
    union {
        struct {
            uint32_t DACOUT1_VAR_ADDR         : 12; // R/W Reset: 0h  Desc: 12-bit address of variable to be monitored
                                                   // The address of the variable to monitor in DACOUT1.

            uint32_t DACOUT1_UNIPOLAR         : 1;  // W   Reset: 0h  Desc: Configures output of DACOUT1
                                                   // 0h = Bipolar (Offset of 1.5 V)
                                                   // 1h = Unipolar (No Offset)

            uint32_t DACOUT1_SCALING          : 4;  // W   Reset: 0h  Desc: Scaling factor for DACOUT1
                                                   // Enum values from 0h to Fh representing scaling factors from 1/8 to 15/8.
                                                   // Adjusts the output voltage scaling.

            uint32_t DACOUT1_ENUM_SCALING     : 4;  // W   Reset: 0h  Desc: Multiplication Factor for DACOUT1
                                                   // Algorithm Variable extracted from the address
                                                   // 0h = Treated as Enum with max value being 31.
                                                   // Effective only if DACOUT1_SCALING is zero.

            uint32_t RESERVED                 : 11; // R   Reset: 0h  Desc: Reserved
                                                   // Reserved bits, always set to 0.
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} DAC_1_Register;

// ALGO_STATUS Register //QC2
typedef struct {
    union {
        struct {
					uint32_t RESERVED_2      : 2;  // R Reset: 0h
															 // Reserved bit.
					uint32_t SYS_ENABLE_FLAG : 1;  // R Reset: 0h
															 // 1 indicates GUI can control the register.
															 // 0 indicates GUI is still copying default parameters from shadow memory.+
					uint32_t RESERVED        : 1;  // R Reset: 0h
															 // Reserved bits.
																				 // Modulation index applied = VOLT_MAG * 100 / 32768 %
					uint32_t DUTY_CMD        : 12; // R Reset: 0h
															 // 12-bit value indicating decoded Duty command in PWM/Analog mode.
															 // DUTY_CMD(%) = DUTY_CMD/4096 * 100%
					uint32_t VOLT_MAG        : 16; // R Reset: 0h
															 // 16-bit value indicating applied Modulation index.
 
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} ALGO_STATUS_Register;


// MTR_PARAMS Register//QC2
typedef struct {
    union {
        struct {
            uint32_t RESERVED        : 16; // R Reset: 0h
                                           // Reserved bits.
            uint32_t MOTOR_BEMF_CONST : 8;  // R Reset: 0h
                                           // 8-bit value indicating measured BEMF constant.
            uint32_t RESERVED_2      : 8;  // R Reset: 0h
                                           // Reserved bits.
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} MTR_PARAMS_Register;


// ALGO_STATUS_MPET Register//QC2
typedef struct {
    union {
        struct {
					
					uint32_t RESERVED_2         : 24; // R Reset: 0h
															 // Reserved bits.
					uint32_t MPET_PWM_FREQ      : 4;  // R Reset: 0h
															 // 4-bit value indicating PWM frequency used during BEMF constant measurement.

					uint32_t MPET_MECH_STATUS   : 1;  // R Reset: 0h
															 // Indicates status of mechanical parameter measurement.
					uint32_t MPET_KE_STATUS     : 1;  // R Reset: 0h
															 // Indicates status of BEMF constant measurement.

					uint32_t RESERVED          : 2;  // R Reset: 0h
															 // Reserved bits.
 
        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} ALGO_STATUS_MPET_Register;


// ALGO_CTRL1 Register//QC2
typedef struct {
    union {
        struct {
					
		uint32_t FLUX_MODE_REFERENCE    : 10; // W Reset: 0h
																// Sets ID Ref (% of BASE_CURRENT) when motor is in closed loop operation.
																// idRef = (FLUX_MODE_REFERENCE / 500) * BASE_CURRENT if FLUX_MODE_REFERENCE < 500
																// idRef = (FLUX_MODE_REFERENCE - 1024)/500 * BASE_CURRENT if FLUX_MODE_REFERENCE > 524
																// Valid values: 0 to 500 and 524 to 1024.
		uint32_t WATCHDOG_TICKLE        : 1;  // W Reset: 0h
																// RAM bit to tickle watchdog in I2C mode. 
		uint32_t FORCED_ALIGN_ANGLE     : 9;  // W Reset: 0h
																// 9-bit value (in degrees) used during forced Align state (FORCE_ALIGN_EN = 1).
																// Angle applied = FORCED_ALIGN_ANGLE * 360 degrees.
		uint32_t EEPROM_WRITE_ACCESS_KEY : 8; // W Reset: 0h
																// EEPROM write access key.
		uint32_t CLR_FLT_RETRY_COUNT    : 1;  // W Reset: 0h
																// Clears fault retry count.
		uint32_t CLR_FLT                : 1;  // W Reset: 0h
																// Clears all faults.
		uint32_t EEPROM_READ            : 1;  // R/W Reset: 0h
																// Read the default configuration from EEPROM.

		uint32_t EEPROM_WRT             : 1;  // R/W Reset: 0h
																// Write the configuration to EEPROM.


        };
        uint32_t raw_data;  // Raw 32-bit data representation of the register
    };
} ALGO_CTRL1_Register;





typedef enum {
    MOTOR_IDLE = 0x0,                         // 0h = MOTOR_IDLE
    MOTOR_ISD = 0x1,                          // 1h = MOTOR_ISD
    MOTOR_TRISTATE = 0x2,                     // 2h = MOTOR_TRISTATE
    MOTOR_BRAKE_ON_START = 0x3,               // 3h = MOTOR_BRAKE_ON_START
    MOTOR_IPD = 0x4,                          // 4h = MOTOR_IPD
    MOTOR_SLOW_FIRST_CYCLE = 0x5,             // 5h = MOTOR_SLOW_FIRST_CYCLE
    MOTOR_ALIGN = 0x6,                        // 6h = MOTOR_ALIGN
    MOTOR_OPEN_LOOP = 0x7,                    // 7h = MOTOR_OPEN_LOOP
    MOTOR_CLOSED_LOOP_UNALIGNED = 0x8,        // 8h = MOTOR_CLOSED_LOOP_UNALIGNED
    MOTOR_CLOSED_LOOP_ALIGNED = 0x9,          // 9h = MOTOR_CLOSED_LOOP_ALIGNED
    MOTOR_CLOSED_LOOP_ACTIVE_BRAKING = 0xA,   // Ah = MOTOR_CLOSED_LOOP_ACTIVE_BRAKING
    MOTOR_SOFT_STOP = 0xB,                    // Bh = MOTOR_SOFT_STOP
    MOTOR_RECIRCULATE_STOP = 0xC,             // Ch = MOTOR_RECIRCULATE_STOP
    MOTOR_BRAKE_ON_STOP = 0xD,                // Dh = MOTOR_BRAKE_ON_STOP
    MOTOR_FAULT = 0xE,                        // Eh = MOTOR_FAULT
    MOTOR_MPET_MOTOR_STOP_CHECK = 0xF,        // Fh = MOTOR_MPET_MOTOR_STOP_CHECK
    MOTOR_MPET_MOTOR_STOP_WAIT = 0x10,        // 10h = MOTOR_MPET_MOTOR_STOP_WAIT
    MOTOR_MPET_MOTOR_BRAKE = 0x11,            // 11h = MOTOR_MPET_MOTOR_BRAKE
    MOTOR_MPET_ALGORITHM_PARAMETERS_INIT = 0x12, // 12h = MOTOR_MPET_ALGORITHM_PARAMETERS_INIT
    MOTOR_MPET_RL_MEASURE = 0x13,             // 13h = MOTOR_MPET_RL_MEASURE
    MOTOR_MPET_KE_MEASURE = 0x14,             // 14h = MOTOR_MPET_KE_MEASURE
    MOTOR_MPET_STALL_CURRENT_MEASURE = 0x15,  // 15h = MOTOR_MPET_STALL_CURRENT_MEASURE
    MOTOR_MPET_TORQUE_MODE = 0x16,            // 16h = MOTOR_MPET_TORQUE_MODE
    MOTOR_MPET_DONE = 0x17,                   // 17h = MOTOR_MPET_DONE
    MOTOR_MPET_FAULT = 0x18                   // 18h = MOTOR_MPET_FAULT
} ALGORITHM_STATE_Register;
typedef enum {
    ISD_INIT                    = 0x0,  // 0h = ISD_INIT
    ISD_MOTOR_STOP_CHECK        = 0x1,  // 1h = ISD_MOTOR_STOP_CHECK
    ISD_ESTIM_INIT              = 0x2,  // 2h = ISD_ESTIM_INIT
    ISD_RUN_MOTOR_CHECK         = 0x3,  // 3h = ISD_RUN_MOTOR_CHECK
    ISD_MOTOR_DIRECTION_CHECK   = 0x4,  // 4h = ISD_MOTOR_DIRECTION_CHECK
    ISD_COMPLETE                = 0x5,  // 5h = ISD_COMPLETE
    ISD_FAULT                   = 0x6   // 6h = ISD_FAULT
} ISD_STATE_Register;
typedef enum {
    IPD_INIT                = 0x0,  // 0h: IPD initialization
    IPD_VECTOR_CONFIG       = 0x1,  // 1h: IPD vector configuration
    IPD_RUN                 = 0x2,  // 2h: IPD run
    IPD_SLOW_RISE_CLOCK     = 0x3,  // 3h: IPD slow rise clock
    IPD_SLOW_FALL_CLOCK     = 0x4,  // 4h: IPD slow fall clock
    IPD_WAIT_CURRENT_DECAY  = 0x5,  // 5h: IPD wait for current decay
    IPD_GET_TIMES           = 0x6,  // 6h: IPD get times
    IPD_SET_NEXT_VECTOR     = 0x7,  // 7h: IPD set next vector
    IPD_CALC_SECTOR_RISE    = 0x8,  // 8h: IPD calculate sector rise
    IPD_CALC_ROTOR_POSITION = 0x9,  // 9h: IPD calculate rotor position
    IPD_CALC_ANGLE          = 0xA,  // Ah: IPD calculate angle
    IPD_COMPLETE            = 0xB,  // Bh: IPD complete
    IPD_FAULT               = 0xC   // Ch: IPD fault
} IPD_STATE_t;


//Enum for ALGORITHM_VARIABLES Registers
typedef enum {
    ALGORITHM_STATE                = 0x196,  // Current Algorithm State Register
    FG_SPEED_FDBK                  = 0x19C,  // FG Speed Feedback Register
    BUS_CURRENT                    = 0x40E,  // Calculated DC Bus Current Register
    PHASE_CURRENT_A                = 0x43C,  // Measured Current on Phase A Register
    PHASE_CURRENT_B                = 0x43E,  // Measured Current on Phase B Register
    PHASE_CURRENT_C                = 0x440,  // Measured Current on Phase C Register
    CSA_GAIN_FEEDBACK              = 0x450,  // CSA Gain Register
    VOLTAGE_GAIN_FEEDBACK          = 0x458,  // Voltage Gain Register
    VM_VOLTAGE                     = 0x45C,  // VM Voltage Register
    PHASE_VOLTAGE_VA               = 0x460,  // Phase A Voltage Register
    PHASE_VOLTAGE_VB               = 0x462,  // Phase B Voltage Register
    PHASE_VOLTAGE_VC               = 0x464,  // Phase C Voltage Register
    SIN_COMMUTATION_ANGLE          = 0x4AA,  // Sine of Commutation Angle
    COS_COMMUTATION_ANGLE          = 0x4AC,  // Cosine of Commutation Angle
    IALPHA                         = 0x4CC,  // IALPHA Current Register
    IBETA                          = 0x4CE,  // IBETA Current Register
    VALPHA                         = 0x4D0,  // VALPHA Voltage Register
    VBETA                          = 0x4D2,  // VBETA Voltage Register
    ID                             = 0x4DC,  // Measured d-axis Current Register
    IQ                             = 0x4DE,  // Measured q-axis Current Register
    VD                             = 0x4E0,  // VD Voltage Register
    VQ                             = 0x4E2,  // VQ Voltage Register
    IQ_REF_ROTOR_ALIGN             = 0x51A,  // Align Current Reference
    SPEED_REF_OPEN_LOOP            = 0x532,  // Open Loop Speed Register
    IQ_REF_OPEN_LOOP               = 0x542,  // Open Loop Current Reference
    SPEED_REF_CLOSED_LOOP          = 0x5D0,  // Speed Reference Register
    ID_REF_CLOSED_LOOP             = 0x60A,  // Reference for d-axis Current Loop
    IQ_REF_CLOSED_LOOP             = 0x60C,  // Reference for q-axis Current Loop
    ISD_STATE                      = 0x6B0,  // ISD State Register
    ISD_SPEED                      = 0x6BA,  // ISD Speed Register
    IPD_STATE                      = 0x6E4,  // IPD State Register
    IPD_ANGLE                      = 0x71A,  // Calculated IPD Angle Register
    ED                             = 0x75C,  // Estimated BEMF EQ Register
    EQ                             = 0x75E,  // Estimated BEMF ED Register
    SPEED_FDBK                     = 0x76E,  // Speed Feedback Register
    THETA_EST                      = 0x774   // Estimated Rotor Position Register
} ALGORITHM_VARIABLES_Register;

typedef struct {
    ALGORITHM_STATE_Register algorithmState; // Enum representing the current algorithm state.

    uint32_t FG_SPEED_FDBK;                  // Absolute value of the estimated rotor speed.
    float   EstimatedSpeedFg;                 // EstimatedSpeed = (FG_SPEED_FDBK / 2^27) * MAXIMUM_SPEED_HZ

    int32_t BUS_CURRENT;                     // DC bus current.
    float     IBus;                          // IBus = (BUS_CURRENT / 2^27) * Base_Current / (2 ^ CSA_GAIN_FEEDBACK)

    int32_t PHASE_CURRENT_A;                 // Measured current on Phase A.
    float     IPhaseA;                       // IPhaseA = (PHASE_CURRENT_A / 2^27) * Base_Current / (2 ^ CSA_GAIN_FEEDBACK)

    int32_t PHASE_CURRENT_B;                 // Measured current on Phase B.
    float     IPhaseB;                       // IPhaseB = (PHASE_CURRENT_B / 2^27) * Base_Current / (2 ^ CSA_GAIN_FEEDBACK)

    int32_t PHASE_CURRENT_C;                 // Measured current on Phase C.
    float     IPhaseC;                       // IPhaseC = (PHASE_CURRENT_C / 2^27) * Base_Current / (2 ^ CSA_GAIN_FEEDBACK)

    uint16_t CSA_GAIN_FEEDBACK;              // Current sense gain.
    float csa_gain_factor;                   // 0h = 40V/V, 1h = 20V/V, 2h = 10V/V, 3h = 5V/V

    uint16_t VOLTAGE_GAIN_FEEDBACK;          // Voltage gain.
    float volt_gain_feedback;                // 0h = 15V, 1h = 30V, 2h = 60V

    uint32_t VM_VOLTAGE;                     // DC bus voltage.
    float     DcBusVoltage;                  // DcBusVoltage = VM_VOLTAGE * 60 / 2^27

    uint32_t PHASE_VOLTAGE_VA;               // Phase Voltage Va during ISD.
    float     PhaseAvoltage;                 // PhaseAvoltage = PHASE_VOLTAGE_VA * 60 / (sqrt(3) * 2^27)

    uint32_t PHASE_VOLTAGE_VB;               // Phase Voltage Vb during ISD.
    float     PhaseBvoltage;                 // PhaseBvoltage = PHASE_VOLTAGE_VB * 60 / (sqrt(3) * 2^27)

    uint32_t PHASE_VOLTAGE_VC;               // Phase Voltage Vc during ISD.
    float     PhaseCvoltage;                 // PhaseCvoltage = PHASE_VOLTAGE_VC * 60 / (sqrt(3) * 2^27)

    int32_t SIN_COMMUTATION_ANGLE;           // Sine of commutation angle.
    float     SinCommutationAngle;           // SinCommutationAngle = (SIN_COMMUTATION_ANGLE / 2^27)

    int32_t COS_COMMUTATION_ANGLE;           // Cosine of commutation angle.
    float     CosCommutationAngle;           // CosCommutationAngle = (COS_COMMUTATION_ANGLE / 2^27)

    int32_t IALPHA;                          // Calculated IALPHA.
    float     IAlpha;                        // IAlpha = (IALPHA / 2^27) * Base_Current/(2*CSA_GAIN_FEEDBACK)

    int32_t IBETA;                           // Calculated IBETA.
    float     IBeta;                         // IBeta = (IBETA / 2^27) * Base_Current/(2*CSA_GAIN_FEEDBACK)

    int32_t VALPHA;                          // Calculated VALPHA.
    float     VAlpha;                        // VAlpha = (VALPHA / 2^27) * 60 / sqrt(3)

    int32_t VBETA;                           // Calculated VBETA.
    float     VBeta;                         // VBeta = (VBETA / 2^27) * 60 / sqrt(3)

    int32_t ID;                              // Estimated Id.
    float     Id;                            // Id = (ID / 2^27) * Base_Current/(2*CSA_GAIN_FEEDBACK)

    int32_t IQ;                              // Estimated Iq.
    float     Iq;                            // Iq = (IQ / 2^27) * Base_Current/(2*CSA_GAIN_FEEDBACK)

    int32_t VD;                              // Applied Vd.
    float     Vd;                            // Vd = (VD / 2^27) * 60 / sqrt(3)

    int32_t VQ;                              // Applied Vq.
    float     Vq;                            // Vq = (VQ / 2^27) * 60 / sqrt(3)

    int32_t IQ_REF_ROTOR_ALIGN;              // Align Current Reference.
    float     IqRefRotorAlign;               // IqRefRotorAlign = (IQ_REF_ROTOR_ALIGN / 2^27) * Base_Current/(2*CSA_GAIN_FEEDBACK)

    int32_t SPEED_REF_OPEN_LOOP;            // Open Loop Speed Reference.
    float     OpenLoopSpeedRef;             // OpenLoopSpeedRef = (SPEED_REF_OPEN_LOOP / 2^27) * max_Speed (Hz)

    int32_t IQ_REF_OPEN_LOOP;                // Open Loop Current Reference.
    float     IqRefOpenLoop;                 // IqRefOpenLoop = (IQ_REF_OPEN_LOOP / 2^27) * Base_Current/(2*CSA_GAIN_FEEDBACK)

    uint32_t SPEED_REF_CLOSED_LOOP;          // Closed Loop Reference.
    float     IQCurrentRef;                  // In Speed Control mode: SpeedRef = (SPEED_REF_CLOSED_LOOP / 2^27) * MAX_SPEED (Hz)
                                             // In Power Control mode: PowerRef = (SPEED_REF_CLOSED_LOOP / 2^27) * MAX_POWER (Watts)
                                             // In Current Control mode: IQCurrentRef = (SPEED_REF_CLOSED_LOOP / 2^27) * Base_Current/(2*CSA_GAIN_FEEDBACK)

    int32_t ID_REF_CLOSED_LOOP;              // Id reference for flux loop.
    float     IdRefClosedLoop;               // IdRefClosedLoop = (ID_REF_CLOSED_LOOP / 2^27) * Base_Current/(2*CSA_GAIN_FEEDBACK)

    int32_t IQ_REF_CLOSED_LOOP;              // Iq reference for torque loop.
     float     IqRefClosedLoop;              // IqRefClosedLoop = (IQ_REF_CLOSED_LOOP / 2^27) * Base_Current/(2*CSA_GAIN_FEEDBACK)

    ISD_STATE_Register ISD_STATE;            // 16-bit value indicating current ISD state
																							//0h = ISD_INIT
																							//1h = ISD_MOTOR_STOP_CHECK
																							//2h = ISD_ESTIM_INIT
																							//3h = ISD_RUN_MOTOR_CHECK
																							//4h = ISD_MOTOR_DIRECTION_CHECK
																							//5h = ISD_COMPLETE
																							//6h = ISD_FAULT

    uint32_t ISD_SPEED;                      // Calculated absolute speed during ISD state.
    float     IsdSpeed;                      // IsdSpeed = (ISD_SPEED / 2^27) * max_Speed (Hz)

    IPD_STATE_t IPD_STATE;                   // 16-bit value indicating current IPD state
																							//0h = IPD_INIT
																							//1h = IPD_VECTOR_CONFIG
																							//2h = IPD_RUN
																							//3h = IPD_SLOW_RISE_CLOCK
																							//4h = IPD_SLOW_FALL_CLOCK
																							//5h = IPD_WAIT_CURRENT_DECAY
																							//6h = IPD_GET_TIMES
																							//7h = IPD_SET_NEXT_VECTOR
																							//8h = IPD_CALC_SECTOR_RISE
																							//9h = IPD_CALC_ROTOR_POSITION
																							//Ah = IPD_CALC_ANGLE
																							//Bh = IPD_COMPLETE
																							//Ch = IPD_FAULT

    int32_t IPD_ANGLE;                       // Measured IPD angle.
    float     IpdAngle;                      // IpdAngle = (IPD_ANGLE / 2^27) * 360 (Degree)

    int32_t ED;                              // Estimated ED.
    float     Ed;                            // Ed = (ED / 2^27) * 60 / sqrt(3)

    int32_t EQ;                              // Estimated EQ.
    float     Eq;                            // Eq = (EQ / 2^27) * 60 / sqrt(3)

    uint32_t SPEED_FDBK;                     // Estimated rotor speed.
    float     EstimatedSpeed;                // EstimatedSpeed = (SPEED_FDBK / 2^27) * MAXIMUM_SPEED_HZ

    int32_t THETA_EST;                       // Estimated rotor angle.
    float     EstimatedAngle;                // EstimatedAngle = (THETA_EST / 2^27) * 360 (Degree)

} ALGORITHM_VARIABLES_Register_Typedef;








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
} ControlWord24;

uint8_t calcMcf8329Crc(uint8_t *data, uint8_t length);
bool runMpet(void);
float readVmVoltage(void);
void readAlgoStatus(void);
void readAlgorithmStatus(void);
void readMcfFault(void);
bool mcfInit(uint8_t moduleIndex);
bool setMcfSpeed(uint16_t speed);
bool clearAllMcfFault(void);
#endif


