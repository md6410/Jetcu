
#include "main.h"


/*
#define WRITE_32_BIT fopI2cWrite32bit
#define WRITE_16_BIT fopI2cWrite16bit

#define READ_32_BIT fopI2cRead32bit
#define READ_16_BIT fopI2cRead16bit
*/

#define WRITE_32_BIT starterI2cWrite32bit
#define WRITE_16_BIT starterI2cWrite16bit

#define READ_32_BIT starterI2cRead32bit
#define READ_16_BIT starterI2cRead16bit



ALGORITHM_VARIABLES_Register_Typedef algoVariableFop={.csa_gain_factor=-20};

//Table 8-1. Recommended EEprom Non Volitile Default Values
uint32_t mcfDataSheetDefaultValues[24][2] = {
    // Address       // Recommended Value    // Address Name
    {0x00000080, 0x64A2D4A1}, // ISD_CONFIG            QC
    {0x00000082, 0x48300000}, // DRIVE_CONFIG     		 QC
    {0x00000084, 0x10A64CC0}, // MOTOR_STARTUP1        QC
    {0x00000086, 0x2D81C007}, // MOTOR_STARTUP2        QC 
    {0x00000088, 0x1D7181B8}, // CLOSED_LOOP1          QC 
    {0x0000008A, 0x0AAD0000}, // CLOSED_LOOP2          QC	
    {0x0000008C, 0x00000000}, // CLOSED_LOOP3          QC
    {0x0000008E, 0x000004B0}, // CLOSED_LOOP4       	 QC
    {0x00000094, 0x00000000}, // REF_PROFILES1         QC
    {0x00000096, 0x00000000}, // REF_PROFILES2         QC  
    {0x00000098, 0x00000004}, // REF_PROFILES3         QC
    {0x0000009A, 0x00000000}, // REF_PROFILES4         QC
    {0x0000009C, 0x00000000}, // REF_PROFILES5         QC
    {0x0000009E, 0x00000000}, // REF_PROFILES6         QC
    {0x000000A0, 0x0946027D}, // INT_ALGO_1         	 QC
    {0x000000A2, 0x020082E3}, // INT_ALGO_2         	 QC
		{0x000000A4, 0x4003230A}, // PIN_CONFIG         	 QC //0x40032309
		{0x000000A6, 0x00100002}, // DEVICE_CONFIG1        QC
    {0x000000A8, 0x03E8C00C}, // DEVICE_CONFIG2        QC
		{0x000000AA, 0x69845CC0}, // PERI_CONFIG1          QC		
		{0x000000AC, 0x0000807B}, // GD_CONFIG1        		 QC
    {0x000000AE, 0x00000400}, // GD_CONFIG2        		 QC	
		{0x00000090, 0x465A31A6}, // FAULT_CONFIG1         QC
    {0x00000092, 0x71422888}, // FAULT_CONFIG2         QC
};
uint32_t mcfDataSheetDefaultValues2[24][2] = {
    // Address       // Recommended Value    // Address Name
    {0x00000080, 0x24AED4A1}, // ISD_CONFIG            QC
    {0x00000082, 0x48300000}, // DRIVE_CONFIG     		 QC
    {0x00000084, 0x110A4CC4}, // MOTOR_STARTUP1        QC
    {0x00000086, 0x2B85C007}, // MOTOR_STARTUP2        QC 
    {0x00000088, 0x177304B0}, // CLOSED_LOOP1          QCT 
    {0x0000008A, 0x0AAD6E09}, // CLOSED_LOOP2          QCT	
    {0x0000008C, 0x48800001}, // CLOSED_LOOP3          QCT
    {0x0000008E, 0x06674708}, // CLOSED_LOOP4       	 QCT
    {0x00000094, 0x00000000}, // REF_PROFILES1         QC1
    {0x00000096, 0x00000000}, // REF_PROFILES2         QC1 
    {0x00000098, 0x00000004}, // REF_PROFILES3         QC1
    {0x0000009A, 0x00000000}, // REF_PROFILES4         QC1
    {0x0000009C, 0x00000000}, // REF_PROFILES5         QC1
    {0x0000009E, 0x00000000}, // REF_PROFILES6         QC1
    {0x000000A0, 0x0946027D}, // INT_ALGO_1         	 QC1
    {0x000000A2, 0x020082E1}, // INT_ALGO_2         	 QC2
		{0x000000A4, 0x4003230A}, // PIN_CONFIG         	 QC1 //0x40032309
		{0x000000A6, 0x00100002}, // DEVICE_CONFIG1        QC1
    {0x000000A8, 0x03E8C00C}, // DEVICE_CONFIG2        QC1
		{0x000000AA, 0x69845CC0}, // PERI_CONFIG1          QC1	
		{0x000000AC, 0x0000807B}, // GD_CONFIG1        		 QC1
    {0x000000AE, 0x00000400}, // GD_CONFIG2        		 QC1	
		{0x00000090, 0x465A31A0}, // FAULT_CONFIG1         QC1
    {0x00000092, 0x41423888}, // FAULT_CONFIG2         QC1
};
//Table 8-1. Recommended EEprom Non Volitile Default Values
  uint32_t mcfDataSheetDefaultValues1[24][2] = {
    // Address       // Recommended Value    // Address Name
    {0x00000080, 0x24AED4A1}, // ISD_CONFIG            QC
    {0x00000082, 0x48300000}, // DRIVE_CONFIG     		 QC
    {0x00000084, 0x110A4CC4}, // MOTOR_STARTUP1        QC
    {0x00000086, 0x2B85C007}, // MOTOR_STARTUP2        QC 
    {0x00000088, 0x177304B0}, // CLOSED_LOOP1          QCT 
    {0x0000008A, 0x0AAD6E09}, // CLOSED_LOOP2          QCT	
    {0x0000008C, 0x48800001}, // CLOSED_LOOP3          QCT
    {0x0000008E, 0x06674708}, // CLOSED_LOOP4       	 QCT
    {0x00000094, 0x00000000}, // REF_PROFILES1         QC1
    {0x00000096, 0x00000000}, // REF_PROFILES2         QC1 
    {0x00000098, 0x00000004}, // REF_PROFILES3         QC1
    {0x0000009A, 0x00000000}, // REF_PROFILES4         QC1
    {0x0000009C, 0x00000000}, // REF_PROFILES5         QC1
    {0x0000009E, 0x00000000}, // REF_PROFILES6         QC1
    {0x000000A0, 0x0946027D}, // INT_ALGO_1         	 QC1
    {0x000000A2, 0x020082E1}, // INT_ALGO_2         	 QC2
		{0x000000A4, 0x40032304}, // PIN_CONFIG         	 QC1 //0x40032309
		{0x000000A6, 0x00100002}, // DEVICE_CONFIG1        QC1
    {0x000000A8, 0x03E8C00C}, // DEVICE_CONFIG2        QC1
		{0x000000AA, 0x69845CC0}, // PERI_CONFIG1          QC1		
		{0x000000AC, 0x0000807B}, // GD_CONFIG1        		 QC1
    {0x000000AE, 0x00000400}, // GD_CONFIG2        		 QC1	
		{0x00000090, 0x465A31A0}, // FAULT_CONFIG1         QC
    {0x00000092, 0x41423888}, // FAULT_CONFIG2         QC1
};
//**********************************************************************SETTINGS**************************************************************************

const ISD_CONFIG_Register foc_ISD_Config = {

    .REV_DRV_OPEN_LOOP_CURRENT = 0x01,  // R/W Reset= 0h Desc= Open loop current limit during reverse drive (% of BASE_CURRENT)
                                        // 0h = 15%
                                        // 1h = 25%
                                        // 2h = 35%
                                        // 3h = 50%

    .REV_DRV_HANDOFF_THR       = 0x8,   // R/W Reset= 0h Desc= Speed threshold used to transition to open loop during reverse drive (% of MAX_SPEED)
                                        // 0h = 2.5%
                                        // 1h = 5%
                                        // 2h = 7.5%
                                        // 3h = 10%
                                        // 4h = 12.5%
                                        // 5h = 15%
                                        // 6h = 20%
                                        // 7h = 25%
                                        // 8h = 30%
                                        // 9h = 40%
                                        // Ah = 50%
                                        // Bh = 60%
                                        // Ch = 70%
                                        // Dh = 80%
                                        // Eh = 90%
                                        // Fh = 100%

    .STAT_DETECT_THR           = 0x2,   // R/W Reset= 0h Desc= BEMF threshold to detect if motor is stationary (mV)
                                        // 0h = 100 mV
                                        // 1h = 150 mV
                                        // 2h = 200 mV
                                        // 3h = 500 mV
                                        // 4h = 1000 mV
                                        // 5h = 1500 mV
                                        // 6h = 2000 mV
                                        // 7h = 3000 mV

    .HIZ_TIME                  = 0xA,   // R/W Reset= 0h Desc= Hi-Z time during MSS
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

    .BRK_TIME                  = 0x6,   // R/W Reset= 0h Desc= Brake time during MSS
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

    .SINGLE_SHUNT_BLANKING_TIME= 0x1,   // R/W Reset= 0h Desc= Blanking time before current is sampled from the PWM Edge
                                        // 0h = 0.25 µs
                                        // 1h = 0.5 µs
                                        // 2h = 0.75 µs
                                        // 3h = 1 µs
                                        // 4h = 1.25 µs
                                        // 5h = 1.5 µs
                                        // 6h = 1.75 µs
                                        // 7h = 2 µs
                                        // 8h = 2.25 µs
                                        // 9h = 2.5 µs
                                        // Ah = 2.75 µs
                                        // Bh = 3 µs
                                        // Ch = 3.5 µs
                                        // Dh = 4 µs
                                        // Eh = 5 µs
                                        // Fh = 6 µs

    .reserved                  = 0x1,   // Reserved bit

    .FW_DRV_RESYN_THR          = 0x02,  // R/W Reset= 0h Desc= Minimum Speed threshold to resynchronize to close loop (% of MAX_SPEED)
                                        // 0h = 5%
                                        // 1h = 10%
                                        // 2h = 15%
                                        // 3h = 20%
                                        // 4h = 25%
                                        // 5h = 30%
                                        // 6h = 35%
                                        // 7h = 40%
                                        // 8h = 45%
                                        // 9h = 50%
                                        // Ah = 55%
                                        // Bh = 60%
                                        // Ch = 70%
                                        // Dh = 80%
                                        // Eh = 90%
                                        // Fh = 100%

    .RESYNC_EN                 = 0x1,   // R/W Reset= 0h Desc= Resynchronization Enable
                                        // 0h = Disable
                                        // 1h = Enable

    .RVS_DR_EN                 = 0,     // R/W Reset= 0h Desc= Reverse Drive Enable
                                        // 0h = Disable
                                        // 1h = Enable

    .HIZ_EN                    = 0,     // R/W Reset= 0h Desc= Hi-Z enable during MSS
                                        // 0h = Disable
                                        // 1h = Enable

    .BRAKE_EN                  = 1,     // R/W Reset= 0h Desc= Brake enable during MSS
                                        // 0h = Disable
                                        // 1h = Enable

    .ISD_EN                    = 1,     // R/W Reset= 0h Desc= ISD Enable
                                        // 0h = Disable
                                        // 1h = Enable

    .PARITY                    = 0x0    // R/W Reset= 0h Desc= Parity bit
};

const REV_DRIVE_CONFIG_Register revDriveConfig = {
    
    .ACTIVE_BRAKE_KI = 0x00,           // R/W Reset: 0h Desc: 10-bit value for active braking PI loop Ki.
                                       // 10-bit value for active braking PI loop Ki.
                                       // Ki = ACTIVE_BRAKE_KI / 29

    .ACTIVE_BRAKE_KP = 0x00,           // R/W Reset: 0h Desc: 10-bit value for active braking PI loop Kp.
                                       // 10-bit value for active braking PI loop Kp.
                                       // Kp = ACTIVE_BRAKE_KP / 27

    .ACTIVE_BRAKE_CURRENT_LIMIT = 0x3, // R/W Reset: 0h Desc: Bus current limit during active braking (% of BASE_CURRENT)
                                       // Bus current limit during active braking (% of BASE_CURRENT)
                                       // 0h = 10%
                                       // 1h = 20%
                                       // 2h = 30%
                                       // 3h = 40%
                                       // 4h = 50%
                                       // 5h = 60%
                                       // 6h = 70%
                                       // 7h = 80%

    .REV_DRV_OPEN_LOOP_ACCEL_A2 = 0x0, // R/W Reset: 0h Desc: Open loop acceleration coefficient A2 during reverse drive
                                       // Open loop acceleration coefficient A2 during reverse drive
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

    .REV_DRV_OPEN_LOOP_ACCEL_A1 = 0x9, // R/W Reset: 0h Desc: Open loop acceleration coefficient A1 during reverse drive
                                       // Open loop acceleration coefficient A1 during reverse drive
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

    .PARITY = 0x0                      // R/W Reset: 0h Desc: Parity bit
};



const MOTOR_STARTUP1_Register motorStartup1 = {
   
		.REV_DRV_CONFIG        = 0x0,  // Open loop Configuration setting for reverse drive
                                   // 0h = Based on forward drive
                                   // 1h = Based on reverse drive

    .ACTIVE_BRAKE_EN       = 0x0,  // Enable active braking during deceleration
                                   // 0h = Disable active brake
                                   // 1h = Enable active brake

    .IQ_RAMP_DOWN_EN       = 0x0,  // Iq ramp down for transition from open loop to closed loop
                                   // 0h = Disable Iq ramp down
                                   // 1h = Enable Iq ramp down

    .OL_ILIMIT_CONFIG      = 0x0,  // Open loop current limit configuration
                                   // 0h = Current limit defined by OL_ILIMIT
                                   // 1h = Current limit defined by ILIMIT

    .IPD_REPEAT            = 0x0,  // Number of times IPD is executed
                                   // 0h = 1 time
                                   // 1h = Average of 2 times
                                   // 2h = Average of 3 times
                                   // 3h = Average of 4 times

    .IPD_ADV_ANGLE         = 0x3,  // IPD advance angle
                                   // 0h = 0°
                                   // 1h = 30°
                                   // 2h = 60°
                                   // 3h = 90°

    .RESERVED              = 0x0,  // Reserved bit

    .IPD_CURR_THR          = 0x6,  // IPD Current Threshold (% of BASE_CURRENT)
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

    .IPD_CLK_FREQ          = 0x1,  // IPD (Initial Position Detection) Clock Frequency
                                   // 0h = 50 Hz
                                   // 1h = 100 Hz
                                   // 2h = 250 Hz
                                   // 3h = 500 Hz
                                   // 4h = 1000 Hz
                                   // 5h = 2000 Hz
                                   // 6h = 5000 Hz
                                   // 7h = 10000 Hz

    .ALIGN_OR_SLOW_CURRENT_ILIMIT = 0x3,  // Align or slow first cycle current limit (% of BASE_CURRENT)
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

    .ALIGN_TIME            = 0x5,  // Align time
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

    .ALIGN_SLOW_RAMP_RATE  = 0x8,  // Align, slow first cycle, and open loop current ramp rate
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

    .MTR_STARTUP           = 0x0,  // Motor startup option
                                   // 0h = Align
                                   // 1h = Double Align
                                   // 2h = IPD (Initial Position Detection)
                                   // 3h = Slow first cycle

    .PARITY                = 0x0   // Parity bit
                                   // 0h = No parity
                                   // 1h = Parity enabled
};





const MOTOR_STARTUP2_Register motorStartup2 = {
    .THETA_ERROR_RAMP_RATE  = 0x7,  // Ramp rate for reducing difference between estimated angle and open loop angle
                                    // 0h = 0.01 deg/ms
                                    // 1h = 0.05 deg/ms
                                    // 2h = 0.1 deg/ms
                                    // 3h = 0.15 deg/ms
                                    // 4h = 0.2 deg/ms
                                    // 5h = 0.5 deg/ms
                                    // 6h = 1 deg/ms
                                    // 7h = 2 deg/ms

    .FIRST_CYCLE_FREQ_SEL   = 0x0,  // First cycle frequency in open loop for align, double align and IPD startup options
                                    // 0h = 0 Hz
                                    // 1h = Defined by SLOW_FIRST_CYC_FREQ

    .SLOW_FIRST_CYC_FREQ    = 0x0,  // Frequency of first cycle in slow first cycle startup (% of MAX_SPEED)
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

    .ALIGN_ANGLE            = 0x0,  // Align Angle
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

    .OPN_CL_HANDOFF_THR     = 0xE,  // Open to Close loop Handoff Threshold (% of MAX_SPEED)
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

    .AUTO_HANDOFF_EN        = 0x0,  // Auto Handoff Enable
                                    // 0h = Disable Auto Handoff (and use OPN_CL_HANDOFF_THR)
                                    // 1h = Enable Auto Handoff

    .OL_ACC_A2              = 0x0,  // Open loop acceleration coefficient A2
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

    .OL_ACC_A1              = 0xB,  // Open loop acceleration coefficient A1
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

    .OL_ILIMIT              = 0x5,  // Open Loop current limit (% of BASE_CURRENT)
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

    .PARITY                 = 0x0   // Parity bit
                                    // 0h = No parity
                                    // 1h = Parity enabled
};

const CLOSED_LOOP1_Register closedLoop1 = {
    .LOW_SPEED_RECIRC_BRAKE_EN = 0x0,  // Motor stop option applied when MTR_STOP is recirculation Mode and motor is running in align or open loop
                                       // 0h = Hi-z
                                       // 1h = Low Side Brake

    .RESERVED1 = 0x0,                 // Reserved

    .DEADTIME_COMP_EN = 0x0,          // Deadtime compensation enable
                                      // 0h = Disable
                                      // 1h = Enable

    .AVS_EN = 0x1,                    // AVS enable
                                      // 0h = Disable
                                      // 1h = Enable

    .FG_BEMF_THR = 0x3,               // FG output BEMF threshold, calculated as voltage at SHx pin divided by voltage gain
                                      // 0h = +/- 1mV
                                      // 1h = +/- 2mV
                                      // 2h = +/- 5mV
                                      // 3h = +/- 10mV
                                      // 4h = +/- 20mV
                                      // 5h = +/- 30mV
                                      // 6h = Not Applicable
                                      // 7h = Not Applicable

    .FG_CONFIG = 0x1,                 // FG output configuration
                                      // 0h = FG active as long as motor is driven
                                      // 1h = FG active till BEMF drops below BEMF threshold defined by FG_BEMF_THR

    .FG_DIV = 0x1,                    // FG Division factor
                                      // 0h = Divide by 1 (2-pole motor mechanical speed)
                                      // ... 
                                      // Fh = Divide by 15 (30-pole motor mechanical speed)

    .FG_SEL = 0x0,                    // FG select
                                      // 0h = Output FG in ISD, open loop, and closed loop (HW config)
                                      // 1h = Output FG in only closed loop
                                      // 2h = Output FG in open loop for the first try
                                      // 3h = Not Defined

    .RESERVED2 = 0x0,                 // Reserved

    .PWM_FREQ_OUT = 0x3,              // PWM output frequency
                                      // 0h = 10 kHz
                                      // 1h = 15 kHz
                                      // Ah = 60 kHz
                                      // ... 

    .CL_DEC = 0xE,                    // Closed loop deceleration
                                      // 0h = 0.5 Hz/s
                                      // Ah = 100 Hz/s
                                      // ... 

    .CL_DEC_CONFIG = 0x1,             // Closed loop deceleration configuration
                                      // 0h = Closed loop deceleration defined by CL_DEC
                                      // 1h = Closed loop deceleration defined by CL_ACC

    .CL_ACC = 0xE,                    // Closed loop acceleration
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

    .RESERVED3 = 0x0,                 // Reserved

    .PARITY = 0x0                     // Parity bit
                                      // 0h = No parity
                                      // 1h = Parity enabled
};

const CLOSED_LOOP2_Register closedLoop2 = {
    .MOTOR_IND              = 0x15,  // 8-bit values for motor phase inductance 0.032 mh

    .MOTOR_RES              = 0x19,  // 8-bit values for motor phase resistance 0.040R

    .BRAKE_SPEED_THRESHOLD  = 0xD,   // Speed threshold below which brake is applied for BRAKE pin and Motor stop options (Low side Braking)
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

    .ACT_SPIN_THR           = 0xA,   // Speed threshold for active spin down (% of MAX_SPEED)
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

    .MTR_STOP_BRK_TIME      = 0xA,   // Brake time during motor stop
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

    .MTR_STOP               = 0x0,   // Motor stop option
                                     // 0h = Hi-z
                                     // 1h = Recirculation Mode
                                     // 2h = Low side braking
                                     // 3h = Low side braking
                                     // 4h = Active spin down
                                     // 5h = Not Defined
                                     // 6h = Not Defined
                                     // 7h = Not Defined

    .PARITY                 = 0x0    // Parity bit
                                     // 0h = No parity
                                     // 1h = Parity enabled
};
const CLOSED_LOOP3_Register closedLoop3 = {
    .SPD_LOOP_KP            = 0x0,   // 3 MSB bits for speed loop Kp
                                     // SPD_LOOP_KP is divided into 2 sections:
                                     // SCALE (bits 9:8) and VALUE (bits 7:0).
                                     // Kp = 0.01 × VALUE / 10^SCALE

    .CURR_LOOP_KI           = 0x0, // 10-bit Ki value for Iq and Id PI loop
                                     // CURR_LOOP_KI is divided into 2 sections:
                                     // SCALE (bits 9:8) and VALUE (bits 7:0).
                                     // Ki = 1000 × VALUE / 10^SCALE
                                     // Set to 0 for auto calculation of current Kp and Ki

    .CURR_LOOP_KP           = 0x0, // 10-bit Kp value for Iq and Id PI loop
                                     // CURR_LOOP_KP is divided into 2 sections:
                                     // SCALE (bits 9:8) and VALUE (bits 7:0).
                                     // Kp = VALUE / 10^SCALE
                                     // Set to 0 for auto calculation of current Kp and Ki

    .MOTOR_BEMF_CONST       = 0x0,  // 8-bit values for motor BEMF Constant

    .PARITY                 = 0x0    // Parity bit
                                     // 0h = No parity
                                     // 1h = Parity enabled
};

const CLOSED_LOOP4_Register closedLoop4 = {
    .MAX_SPEED              = 0x4B0,  // 14-bit value for setting the maximum speed in electrical Hz
                                      // 14-bit value for setting the maximum speed.
                                      // Value is interpreted as follows:
                                      // 0 - 9600: MAX_SPEED / 6
                                      // 9601 - 16383: (MAX_SPEED / 4) - 800
                                      // Example:
                                      // MAX_SPEED = 0x5DC (1500d) -> Max speed = 1500 / 6 = 250 Hz
                                      // MAX_SPEED = 0x2710 (10000d) -> Max speed = (10000 / 4) - 800 = 1700 Hz

    .SPD_LOOP_KI            = 0x0,  // 10-bit value for speed loop Ki
                                      // 10-bit value for speed loop Ki.
                                      // SPD_LOOP_KI is divided into 2 sections:
                                      // SCALE (bits 9:8) and VALUE (bits 7:0).
                                      // Ki = 0.1 × VALUE / 10^SCALE

    .SPD_LOOP_KP            = 0x0,   // 7 LSB bits for speed loop Kp
                                      // 7 LSB bits for speed loop Kp.
                                      // SPD_LOOP_KP is divided into 2 sections:
                                      // SCALE (bits 10:9) and VALUE (bits 8:0).
                                      // Kp = 0.01 × VALUE / 10^SCALE

    .PARITY                 = 0x0     // Parity bit
                                      // 0h = No parity
                                      // 1h = Parity enabled
};
const REF_PROFILES1_Register refProfiles1 = {
    .DUTY_A                 = 0x0,  // 5 MSB bits for Duty Cycle A
                                     // Represents the duty cycle A value.
                                     // Duty Cycle A is expressed in a percentage.

    .DUTY_CLAMP1            = 0x0,  // 8-bit Duty Cycle for clamping
                                     // Duty Cycle for clamping (%) = {(DUTY_CLAMP1 / 255) × 100}
                                     // 8-bit value representing the duty cycle for clamping as a percentage.

    .DUTY_OFF1              = 0x0,  // 8-bit Turn Off Duty Cycle
                                     // Turn Off Duty Cycle (%) = {(DUTY_OFF1 / 255) × 100}
                                     // 8-bit value representing the duty cycle when turning off, expressed as a percentage.

    .DUTY_ON1               = 0x0,  // 8-bit Turn On Duty Cycle
                                     // Turn On Duty Cycle (%) = {(DUTY_ON1 / 255) × 100}
                                     // 8-bit value representing the duty cycle when turning on, expressed as a percentage.

    .REF_PROFILE_CONFIG     = 0x0,   // 2-bit Configuration for Reference profiles
                                     // Configuration for Reference profiles:
                                     // 0h = Reference Mode
                                     // 1h = Linear Mode
                                     // 2h = Staircase Mode
                                     // 3h = Forward Reverse Mode

    .PARITY                 = 0x0    // Parity bit
                                     // 0h = No parity
                                     // 1h = Parity enabled
};
const REF_PROFILES2_Register refProfiles2 = {
    .DUTY_E                 = 0x0,   // 4 MSB bits for Duty Cycle E
                                     // Represents the duty cycle E value.
                                     // Duty Cycle E is expressed as a percentage.

    .DUTY_D                 = 0x0,  // 8-bit Duty Cycle D
                                     // Duty Cycle D (%) = {(DUTY_D / 255) × 100}
                                     // 8-bit value representing the duty cycle for D, expressed as a percentage.

    .DUTY_C                 = 0x0,  // 8-bit Duty Cycle C
                                     // Duty Cycle C (%) = {(DUTY_C / 255) × 100}
                                     // 8-bit value representing the duty cycle for C, expressed as a percentage.

    .DUTY_B                 = 0x0,  // 8-bit Duty Cycle B
                                     // Duty Cycle B (%) = {(DUTY_B / 255) × 100}
                                     // 8-bit value representing the duty cycle for B, expressed as a percentage.

    .DUTY_A                 = 0x0,   // 3 LSB bits for Duty Cycle A
                                     // 3 LSB bits for Duty Cycle A.
                                     // Duty Cycle A (%) = {(DUTY_A / 255) × 100}
                                     // 3-bit value representing the least significant bits of the duty cycle for A, expressed as a percentage.

    .PARITY                 = 0x0    // Parity bit
                                     // 0h = No parity
                                     // 1h = Parity enabled
};
const REF_PROFILES3_Register refProfiles3 = {
    .RESERVED               = 0x0,   // Reserved
                                     // Reserved bit, always set to 0.

    .DUTY_HYS               = 0x2,   // Duty hysteresis
                                     // Duty hysteresis value.
                                     // 0h = 0%
                                     // 1h = 0.8%
                                     // 2h = 2%
                                     // 3h = 4%

    .DUTY_CLAMP2            = 0x0,  // Duty Cycle for clamping (%)
                                     // Duty Cycle for clamping.
                                     // Duty Cycle for clamping (%) = {(DUTY_CLAMP2 / 255) × 100}
                                     // 8-bit value representing the duty cycle for clamping, expressed as a percentage.

    .DUTY_OFF2              = 0x0,  // Turn Off Duty Cycle (%)
                                     // Turn Off Duty Cycle.
                                     // Turn Off Duty Cycle (%) = {(DUTY_OFF2 / 255) × 100}
                                     // 8-bit value representing the duty cycle for turning off, expressed as a percentage.

    .DUTY_ON2               = 0x0,  // Turn On Duty Cycle (%)
                                     // Turn On Duty Cycle.
                                     // Turn On Duty Cycle (%) = {(DUTY_ON2 / 255) × 100}
                                     // 8-bit value representing the duty cycle for turning on, expressed as a percentage.

    .DUTY_E                 = 0x0,   // 4 LSB bits for Duty Cycle E
                                     // 4 LSB bits for Duty Cycle E.
                                     // Duty Cycle E (%) = {(DUTY_E / 255) × 100}
                                     // 4-bit value representing the least significant bits of the duty cycle for E, expressed as a percentage.

    .PARITY                 = 0x0    // Parity bit
                                     // 0h = No parity
                                     // 1h = Parity enabled
};
const REF_PROFILES4_Register refProfiles4 = {
    .REF_B                  = 0x0,  // 7 MSB of REF_B configuration
                                     // 7 most significant bits of REF_B configuration.
                                     // REF_B (% of Maximum Reference) = {(REF_B / 255) × 100}

    .REF_A                  = 0x0,  // Ref A configuration
                                     // Ref A configuration.
                                     // Ref A (% of Maximum Reference) = {(REF_A / 255) × 100}

    .REF_CLAMP1             = 0x0,  // Clamp Ref (% of Maximum Reference)
                                     // Clamp Ref configuration.
                                     // Clamp Ref (% of Maximum Reference) = {(REF_CLAMP1 / 255) × 100}

    .REF_OFF1               = 0x0,  // Turn off ref Configuration
                                     // Turn off reference configuration.
                                     // Turn off reference (% of Maximum Reference) = {(REF_OFF1 / 255) × 100}

    .PARITY                 = 0x0    // Parity bit
                                     // 0h = No parity
                                     // 1h = Parity enabled
};
const REF_PROFILES5_Register refProfiles5 = {
    .RESERVED               = 0x0,   // Reserved
                                     // Reserved bits, always set to 0.

    .REF_E                  = 0x0,  // Ref E Configuration
                                     // Ref E configuration.
                                     // Ref E (% of Maximum Reference) = {(REF_E / 255) × 100}

    .REF_D                  = 0x0,  // Ref D configuration
                                     // Ref D configuration.
                                     // Ref D (% of Maximum Reference) = {(REF_D / 255) × 100}

    .REF_C                  = 0x0,  // Ref C configuration
                                     // Ref C configuration.
                                     // Ref C (% of Maximum Reference) = {(REF_C / 255) × 100}

    .REF_B                  = 0x0,   // 1 LSB of REF_B configuration
                                     // 1 least significant bit of REF_B configuration.
                                     // Ref B (% of Maximum Reference) = {(REF_B / 255) × 100}

    .PARITY                 = 0x0    // Parity bit
                                     // 0h = No parity
                                     // 1h = Parity enabled
};
const REF_PROFILES6_Register refProfiles6 = {
    .RESERVED               = 0x0,   // Reserved
                                     // Reserved bits, always set to 0.

    .REF_CLAMP2             = 0x0,  // Clamp Ref (% of Maximum Reference)
                                     // Clamp Ref configuration.
                                     // Clamp Ref (% of Maximum Reference) = {(REF_CLAMP2 / 255) × 100}

    .REF_OFF2               = 0x0,  // Turn off Ref Configuration
                                     // Turn off reference configuration.
                                     // Turn off Ref (% of Maximum Reference) = {(REF_OFF2 / 255) × 100}

    .PARITY                 = 0x0    // Parity bit
                                     // 0h = No parity
                                     // 1h = Parity enabled
};


//*********************************************************************************************
//********************Internal_Algorithm_Configuration Registers SETTINGS**********************
//*********************************************************************************************
const INT_ALGO_1_Register intAlgo1 = {
    .REV_DRV_OPEN_LOOP_DEC       = 0x5,   // % of open loop acceleration to be applied during open loop deceleration in reverse drive
                                          // 0h = 50%
                                          // 1h = 60%
                                          // 2h = 70%
                                          // 3h = 80%
                                          // 4h = 90%
                                          // 5h = 100%
                                          // 6h = 125%
                                          // 7h = 150%

    .MPET_OPEN_LOOP_SLEW_RATE    = 0x7,   // Open loop acceleration for MPET
                                          // 0h = 0.1 Hz/s
                                          // 1h = 0.5 Hz/s
                                          // 2h = 1 Hz/s
                                          // 3h = 2 Hz/s
                                          // 4h = 3 Hz/s
                                          // 5h = 5 Hz/s
                                          // 6h = 10 Hz/s
                                          // 7h = 20 Hz/s

    .MPET_OPEN_LOOP_SPEED_REF    = 0x3,   // Open Loop Speed Reference for MPET (% of MAXIMUM_SPEED)
                                          // 0h = 15%
                                          // 1h = 25%
                                          // 2h = 35%
                                          // 3h = 50%

    .MPET_OPEN_LOOP_CURR_REF     = 0x3,   // Open Loop Current Reference for MPET (% of BASE_CURRENT)
                                          // 0h = 10%
                                          // 1h = 20%
                                          // 2h = 30%
                                          // 3h = 40%
                                          // 4h = 50%
                                          // 5h = 60%
                                          // 6h = 70%
                                          // 7h = 80%

    .RESERVED1                   = 0x0,   // Reserved
                                          // Reserved bits, always set to 0.

    .RESERVED2                   = 0x0,   // Reserved
                                          // Reserved bits, always set to 0.

    .RESERVED3                   = 0x0,   // Reserved
                                          // Reserved bits, always set to 0.

    .AUTO_HANDOFF_MIN_BEMF       = 0x3,   // Minimum BEMF for auto handoff
                                          // 0h = 0 mV
                                          // 1h = 100 mV
                                          // 2h = 200 mV
                                          // 3h = 500 mV
                                          // 4h = 1000 mV
                                          // 5h = 2000 mV
                                          // 6h = 2500 mV
                                          // 7h = 3000 mV

    .ISD_TIMEOUT                 = 0x0,   // Timeout in case ISD is unable to reliably detect speed or direction
                                          // 0h = 500 ms
                                          // 1h = 750 ms
                                          // 2h = 1000 ms
                                          // 3h = 2000 ms

    .ISD_RUN_TIME                = 0x1,   // Persistence time for declaring motor is running
                                          // 0h = 1 ms
                                          // 1h = 5 ms
                                          // 2h = 50 ms
                                          // 3h = 100 ms

    .ISD_STOP_TIME               = 0x1,   // Persistence time for declaring motor has stopped
                                          // 0h = 1 ms
                                          // 1h = 5 ms
                                          // 2h = 50 ms
                                          // 3h = 100 ms

    .FAST_ISD_EN                 = 0x0,   // Enable fast speed detection during ISD
                                          // 0h = Disable Fast ISD
                                          // 1h = Enable Fast ISD

    .SPEED_PIN_GLITCH_FILTER     = 0x1,   // Glitch filter applied on SPEED/WAKE pin in PWM and Frequency input mode
                                          // 0h = No Glitch Filter
                                          // 1h = 0.2 µs
                                          // 2h = 0.5 µs
                                          // 3h = 1.0 µs

    .ACTIVE_BRAKE_SPEED_DELTA_LIMIT_EXIT = 0x0,   // Speed Reference difference (% of MAX_SPEED) to come out of Active Brake state
                                                  // 0h = 2.5%
                                                  // 1h = 5%
                                                  // 2h = 7.5%
                                                  // 3h = 10%

    .PARITY                      = 0x0    // Parity bit
                                          // 0h = No parity
                                          // 1h = Parity enabled
};
const INT_ALGO_2_Register intAlgo2 = {
    .IPD_HIGH_RESOLUTION_EN      = 0x1,   // IPD high resolution enable
                                          // 0h = Disable
                                          // 1h = Enable

    .MPET_KE_MEAS_PARAMETER_SELECT = 0x1, // MPET parameters selection
                                          // 0h = Configured parameters for normal motor operation
                                          // (e.g., OL_ACC_A1, OL_ACC_A2 for slew rate, OL_ILIMIT for current reference, OPN_CL_HANDOFF_THR for speed reference).
                                          // 1h = MPET specific parameters
                                          // (e.g., MPET_OPEN_LOOP_SLEW_RATE for slew rate, MPET_OPEN_LOOP_CURR_REF for current reference, MPET_OPEN_LOOP_SPEED_REF for speed reference).

    .RESERVED1                   = 0x0,   // Reserved
                                          // Reserved bit, always set to 0.

    .ACTIVE_BRAKE_BUS_CURRENT_SLEW_RATE = 0x4,   // Bus Current slew rate during active braking (A/s)
                                                 // 0h = 10 A/s
                                                 // 1h = 50 A/s
                                                 // 2h = 100 A/s
                                                 // 3h = 250 A/s
                                                 // 4h = 500 A/s
                                                 // 5h = 1000 A/s
                                                 // 6h = 5000 A/s
                                                 // 7h = No Limit

    .CL_SLOW_ACC                 = 0xB,   // Closed loop acceleration when estimator is not yet fully aligned after transition to closed loop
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

    .FLUX_WEAKENING_EN           = 0x0,   // Flux Weakening Enable
                                          // 0h = Flux Weakening Disabled
                                          // 1h = Flux Weakening Enabled

    .FLUX_WEAKENING_KI           = 0x10, // 10-bit value for flux weakening Ki
                                          // FLUX_WEAKENING_KI is divided into two sections:
                                          // SCALE(9:8) and VALUE(7:0)
                                          // Ki = 10.0 × VALUE / 10^SCALE

    .FLUX_WEAKENING_KP           = 0x10, // 10-bit value for flux weakening Kp
                                          // FLUX_WEAKENING_KP is divided into two sections:
                                          // SCALE(9:8) and VALUE(7:0)
                                          // Kp = 0.1 × VALUE / 10^SCALE

    .PARITY                      = 0x0    // Parity bit
                                          // 0h = No parity
                                          // 1h = Parity enabled
};

//*********************************************************************************************
//******************************Hardware_Configuration Registers*******************************
//*********************************************************************************************
const PIN_CONFIG_Register pinConfig = {
    .SPEED_MODE                 = 0x2,   // Configure Reference Command mode from Speed pin
                                         // 0h = Analog Mode
                                         // 1h = Controlled by Duty Cycle of SPEED Input Pin
                                         // 2h = Register Override mode
                                         // 3h = Controlled by Frequency of SPEED Input Pin

    .BRAKE_INPUT                = 0x2,   // Brake pin override
                                         // 0h = Hardware Pin BRAKE
                                         // 1h = Override pin and brake according to BRAKE_PIN_MODE
                                         // 2h = Override pin and do not brake / align
                                         // 3h = Hardware Pin BRAKE

    .RESERVED_4                 = 0x0,   // Reserved

    .BRAKE_PIN_MODE             = 0x0,   // Brake Pin Mode
                                         // 0h = Low side Brake
                                         // 1h = Reserved

    .RESERVED_6                 = 0x0,   // Reserved

    .FG_FAULT_CONFIG            = 0x2,   // FG signal behavior during fault
                                         // 0h = FG is Hi-Z (Externally Pulled up)
                                         // 1h = FG is Hi-Z (Externally Pulled up)
                                         // 2h = FG is pulled to Low
                                         // 3h = FG active till BEMF drops below BEMF threshold defined by FG_BEMF_THR if FG_CONFIG is 1

    .FG_IDLE_CONFIG             = 0x1,   // FG Configuration During Stop
                                         // 0h = FG continues and end state not defined
                                         // 1h = FG is Hi-Z (Externally Pulled up)
                                         // 2h = FG is pulled to Low
                                         // 3h = FG is Hi-Z (Externally Pulled up)

    .MAX_POWER                  = 0x64, // Maximum power (Watts)
                                         // 0-1023 = 1 × Bit Value
                                         // 1024-2047 = 2 × (Bit Value - 1024) + 1024

    .LEAD_ANGLE                 = 0x0,  // Lead Angle (deg)
                                         // 0-15 = 1 × Bit Value
                                         // 15-31 = 2 × (Bit Value - 15) + 15

    .VDC_FILTER_DISABLE           = 0x0,   // Vdc filter disable
                                         // 0h = Vdc filter Enable
                                         // 1h = Vdc filter Disable

    .FLUX_WEAKENING_CURRENT_RATIO = 0x4, // Max value of Flux Weakening Current Reference as % of ILIMIT
                                         // 0h = Only circular limit in place
                                         // 1h = 80%
                                         // 2h = 70%
                                         // 3h = 60%
                                         // 4h = 50%
                                         // 5h = 40%
                                         // 6h = 30%
                                         // 7h = 20%

    .PARITY                     = 0x0    // Parity bit
};

const DEVICE_CONFIG1_Register deviceConfig1 = {
    .BUS_VOLT                  = 0x1,   // Maximum DC Bus Voltage Configuration (V)
                                        // 0h = 15 V
                                        // 1h = 30 V
                                        // 2h = 60 V
                                        // 3h = Not defined

    .PULLUP_ENABLE             = 0x0,   // Internal Pull up Enable for nFault and FG Pins
                                        // 0h = Disable
                                        // 1h = Enable

    .SLEW_RATE_I2C_PINS        = 0x0,   // Slew Rate Control for I2C Pins
                                        // 0h = 4.8 mA
                                        // 1h = 3.9 mA
                                        // 2h = 1.86 mA
                                        // 3h = 30.8 mA

    .RESERVED_5_19             = 0x0,   // Reserved (bits 5-19)

    .I2C_SLAVE_ADDR            = 0x1,   // I2C slave address

    .RESERVED_27               = 0x0,   // Reserved (bit 27)

    .DAC_SOX_ANA_CONFIG        = 0x0,   // Pin 33 configuration
                                        // 0h = DACOUT
                                        // 1h = CSA_OUT
                                        // 2h = ANA_ON_PIN
                                        // 3h = CSA_OUT

    .MTPA_EN                   = 0x0,   // Enable Maximum Torque Per Ampere Operation
                                        // 0h = MTPA disabled
                                        // 1h = MTPA enabled

    .PARITY                    = 0x0    // Parity bit
};

const DEVICE_CONFIG2_Register deviceConfig2 = {
    .EXT_WD_FAULT_MODE          = 0x0,   // External Watchdog Fault Mode
                                         // 0h = Report Only
                                         // 1h = Latch with Hi-z

    .RESERVED_1                 = 0x0,   // Reserved

    .EXT_WD_CONFIG              = 0x3,   // External Watchdog Configuration in I2C mode
                                         // 0h = 1s
                                         // 1h = 2s
                                         // 2h = 5s
                                         // 3h = 10s

    .EXT_WD_EN                  = 0x0,   // Enable external Watch Dog
                                         // 0h = Disable
                                         // 1h = Enable

    .EXT_CLK_CONFIG             = 0x0,   // External Clock Configuration
                                         // 0h = 8KHz
                                         // 1h = 16KHz
                                         // 2h = 32KHz
                                         // 3h = 64KHz
                                         // 4h = 128 KHz
                                         // 5h = 256 KHz
                                         // 6h = 512KHz
                                         // 7h = 1024 KHz

    .EXT_CLK_EN                 = 0x0,   // Enable External Clock mode
                                         // 0h = Disable
                                         // 1h = Enable

    .CLK_SEL                    = 0x0,   // Clock Source
                                         // 0h = Internal Oscillator
                                         // 1h = N/A
                                         // 2h = N/A
                                         // 3h = External Clock input

    .DEV_MODE                   = 0x0,   // Device mode select
                                         // 0h = Standby Mode
                                         // 1h = Sleep Mode

    .DYNAMIC_VOLTAGE_GAIN_EN    = 0x0,   // Adjust voltage gain for optimal resolution
                                         // 0h = Disabled
                                         // 1h = Enabled

    .RESERVED_13                = 0x0,   // Reserved

    .SLEEP_ENTRY_TIME           = 0x3,   // Sleep entry time threshold
                                         // 0h = 50µs
                                         // 1h = 200µs
                                         // 2h = 20ms
                                         // 3h = 200ms

    .INPUT_MAXIMUM_FREQ         = 0x3E8,// Max frequency input for speed pin control mode

    .PARITY                     = 0x0    // Parity bit
};
const PERI_CONFIG1_Register periConfig1 = {
    .SALIENCY_PERCENTAGE        = 0x0,   // Saliency Percentage ((Lq-Ld) × 100)/(4 × (Lq+Ld))

    .CTRL_MODE                  = 0x0,   // Control mode
                                         // 0h = Speed Control
                                         // 1h = Power Control
                                         // 2h = Current Control
                                         // 3h = Modulation index Control

    .FLUX_WEAKENING_REFERENCE   = 0x3,   // Modulation Index Reference in Flux Weakening mode
                                         // 0h = 70%
                                         // 1h = 80%
                                         // 2h = 90%
                                         // 3h = 95%

    .RESERVED_8                 = 0x0,   // Reserved

    .SPD_RANGE_SELECT           = 0x0,   // SPEED/WAKE pin PWM input frequency selection
                                         // 0h = 325Hz to 100KHz speed PWM input
                                         // 1h = 10Hz to 325Hz speed PWM input

    .ACTIVE_BRAKE_MOD_INDEX_LIMIT = 0x7, // Modulation Index limit for active braking
                                         // 0h = 0%
                                         // 1h = 40%
                                         // 2h = 50%
                                         // 3h = 60%
                                         // 4h = 70%
                                         // 5h = 80%
                                         // 6h = 90%
                                         // 7h = 100%

    .ACTIVE_BRAKE_SPEED_DELTA_LIMIT_ENTRY = 0x2, // Speed Reference difference to enter Active Brake state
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
		.RESERVED_9=0x0,										// Reserved
    .DIR_CHANGE_MODE            = 0x1,   // Response to change of DIR pin status
                                         // 0h = Follow motor stop options and ISD routine on detecting DIR change
                                         // 1h = Change direction via Reverse Drive while continuously driving the motor

    .DIR_INPUT                  = 0x1,   // DIR pin override
                                         // 0h = Hardware Pin DIR
                                         // 1h = Override DIR pin with clockwise rotation OUTA-OUTB-OUTC
                                         // 2h = Override DIR pin with counterclockwise rotation OUTA-OUTC-OUTB
                                         // 3h = Hardware Pin DIR

    .BUS_CURRENT_LIMIT_ENABLE   = 0x1,   // Bus Current Limit Enable
                                         // 0h = Disable
                                         // 1h = Enable

    .BUS_CURRENT_LIMIT          = 0x8,   // Bus Current Limit (% of BASE_CURRENT)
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

    .DIG_DEAD_TIME              = 0xA,   // Dead time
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

    .SPREAD_SPECTRUM_MODULATION_DIS = 0x1, // Spread Spectrum Modulation Disable
                                           // 0h = Enabled
                                           // 1h = Disabled

    .PARITY                     = 0x0    // Parity bit
};
const GD_CONFIG1_Register gdConfig1 = {
	
    .CSA_GAIN          = 0x1,  // R/W Reset: 0h - Current Sense Amplifier (CSA) Gain
                               // 00b = 5 V/V
                               // 01b = 10 V/V
                               // 10b = 20 V/V
                               // 11b = 40 V/V

    .RESERVED_1        = 0x0,  // Reserved

    .SEL_VDS_LVL       = 0xC,  // R/W Reset: 0h - Select the VDS_OCP Levels
                               // 00000b = 0.06 V
                               // 00001b = 0.12 V
                               // 00010b = 0.18 V
                               // 00011b = 0.24 V
                               // 00100b = 0.3 V
                               // 00101b = 0.36 V
                               // 00110b = 0.42 V
                               // 00111b = 0.48 V
                               // 01000b = 0.6 V
                               // 01001b = 0.72 V
                               // 01010b = 0.84 V
                               // 01011b = 1.0 V
                               // 01100b = 1.2 V
                               // 01101b = 1.4 V
                               // 01110b = 1.6 V
                               // 01111b = 1.8 V
                               // 10000b = 2.0 V

    .RESERVED_2        = 0x0,  // Reserved
 
    .DIS_VDS_FLT       = 0x0,  // R/W Reset: 0h - Disable VDS Fault 
                               // 0b = Enable VDS Fault
                               // 1b = Disable VDS Fault

    .DIS_SNS_FLT       = 0x0,  // R/W Reset: 0h - Disable Sense Fault
                               // 0b = Enable SNS OCP Fault
                               // 1b = Disable SNS OCP Fault
		.RESERVED_4        = 0x0,  // Reserved 
    .OTS_AUTO_RECOVERY = 0x1,  // R/W Reset: 0h - OTS Auto Recovery
                               // 0b = OTS Latched Fault
                               // 1b = OTS Auto Recovery

    .DIS_BST_FLT       = 0x0,  // R/W Reset: 0h - Disable BST Fault
                               // 0b = Enable BST Fault
                               // 1b = Disable BST Fault

    .RESERVED_3        = 0x0,  // Reserved

    .GVDD_UV_MODE      = 0x0,  // R/W Reset: 0h - GVDD Under Voltage Fault Mode
                               // 0b = Latch Mode
                               // 1b = Retry after tLCK_RETRY

    .BST_UV_MODE       = 0x0,  // R/W Reset: 0h - BST Under Voltage Fault Mode
                               // 0b = Latch Mode
                               // 1b = Retry after tLCK_RETRY

    .VDS_FLT_MODE      = 0x0,  // R/W Reset: 0h - VDS Over Current Fault Mode
                               // 0b = Latch Mode
                               // 1b = Retry after tLCK_RETRY

    .SNS_FLT_MODE      = 0x0,  // R/W Reset: 0h - Sense Over Current Fault Mode
                               // 0b = Latch Mode
                               // 1b = Retry after tLCK_RETRY

    .BST_CHRG_TIME     = 0x0,  // R/W Reset: 0h - Bootstrap Capacitor Charging Time
                               // 00b = 0 ms
                               // 01b = 3 ms
                               // 10b = 6 ms
                               // 11b = 12 ms

    .RESERVED_6        = 0x0,  // Reserved

    .PARITY            = 0x0   // R/W Reset: 0h - Parity bit
};

const GD_CONFIG2_Register gdConfig2 = {
 
		.BASE_CURRENT=0X333,	// R/W Reset: 0h - Base current (15 bit value) calculated based on gain settings
													//Base Current in Ampere = 1.5/(RSENSE × CSA_GAIN)
													//BASE_CURRENT = Base Current in Ampere × 32768/1200
													//Example: for 15A, enter 15 × 32768 / 1200
    .RESERVED_2                 = 0x0,   // Reserved

    .PARITY                     = 0x0    // Parity bit
};

//*********************************************************************************************
//******************************Fault_ConfigurationRegisters***********************************
//*********************************************************************************************
const FAULT_CONFIG1_t faultConfig1 = {
    .SATURATION_FLAGS_EN        = 0x0,   // Enable indication of current loop and speed loop saturation
                                         // 0h = Disable
                                         // 1h = Enable

    .IPD_FREQ_FAULT_EN          = 0x1,   // IPD frequency fault Enable
                                         // 0h = Disable
                                         // 1h = Enable

    .IPD_TIMEOUT_FAULT_EN       = 0x1,   // IPD timeout fault Enable
                                         // 0h = Disable
                                         // 1h = Enable

    .MTR_LCK_MODE               = 0x4,   // Motor lock mode
                                         // 0h = Latched fault
                                         // 1h = Low side brake
                                         // 2h = Auto retry
                                         // 3h = Low side brake with auto retry

    .LCK_RETRY                  = 0x3,   // Lock detection retry time
                                         // 0h = 300 ms
                                         // 1h = 500 ms
                                         // 2h = 700 ms
                                         // ...
                                         // Fh = 14 s

    .LOCK_ILIMIT_DEG            = 0x6,   // Lock detection current limit deglitch time
                                         // 0h = No deglitch
                                         // 1h = 100 ms
                                         // 2h = 200 ms
                                         // ...
                                         // Fh = 1000 ms

    .LOCK_ILIMIT_MODE           = 0x4,   // Lock current limit mode
                                         // 0h = Latched fault
                                         // Fh = Disabled

    .LOCK_ILIMIT                = 0xB,   // ADC based lock detection current threshold
                                         // 0h = 5% of BASE_CURRENT
                                         // 1h = 10% of BASE_CURRENT
                                         // ...
                                         // Fh = 95% of BASE_CURRENT

    .HW_LOCK_ILIMIT             = 0xC,   // Comparator based lock detection current limit
                                         // 0h = 5% of BASE_CURRENT
                                         // 1h = 10% of BASE_CURRENT
                                         // ...
                                         // Fh = 95% of BASE_CURRENT

    .ILIMIT                     = 0x8,   // Current limit setting
                                         // 0h = 5% of BASE_CURRENT
                                         // 1h = 10% of BASE_CURRENT
                                         // ...
                                         // Fh = 95% of BASE_CURRENT

    .PARITY                     = 0x0    // Parity bit
                                         // 0h = Even parity
                                         // 1h = Odd parity
};

const FAULT_CONFIG2_t faultConfig2 = {
    .AUTO_RETRY_TIMES           = 0x0,   // Automatic retry attempts for faults
                                         // 0h = No Limit
                                         // 1h = 2 retries
                                         // ...
                                         // 7h = 20 retries

    .MAX_VM_MODE                = 0x1,   // DC Bus Overvoltage Fault Recovery Mode
                                         // 0h = Latch on Overvoltage
                                         // 1h = Automatic clear if voltage in bounds

    .MAX_VM_MOTOR               = 0x0,   // DC Bus Overvoltage for running motor
                                         // 0h = No Limit
                                         // 1h = 10.0 V
                                         // ...
                                         // 7h = 60.0 V

    .MIN_VM_MODE                = 0x1,   // DC Bus Undervoltage Fault Recovery Mode
                                         // 0h = Latch on Undervoltage
                                         // 1h = Automatic clear if voltage in bounds

    .MIN_VM_MOTOR               = 0x0,   // DC Bus Undervoltage for running motor
                                         // 0h = No Limit
                                         // 1h = 10.0 V
                                         // ...
                                         // 7h = 15.0 V

    .VM_UV_OV_HYS               = 0x1,   // Hysteresis for DC Bus Undervoltage/Overvoltage Auto Recovery
                                         // 0h = 0.5V for UV, 1V for OV
                                         // 1h = 1V for UV, 2V for OV

    .HW_LOCK_ILIMIT_DEG         = 0x2,   // Hardware Lock Detection Current Limit Deglitch Time
                                         // 0h = No Deglitch
                                         // 1h = 1 us
                                         // ...
                                         // 7h = 7 us

    .HW_LOCK_ILIMIT_MODE        = 0x4,   // Hardware Lock Detection Current Mode
                                         // 0h = Latched fault
                                         // 1h = Auto retry
                                         // ...
                                         // Fh = Disabled

    .NO_MTR_THR                 = 0x0,   // No motor lock threshold (% of BASE_CURRENT)
                                         // 0h = 1%
                                         // ...
                                         // 7h = 20%

    .ABNORMAL_BEMF_THR          = 0x5,   // Abnormal BEMF lock threshold (% of expected BEMF)
                                         // 0h = 40%
                                         // ...
                                         // 7h = 70%

    .LOCK_ABN_SPEED             = 0x0,   // Abnormal speed lock threshold (% of MAX_SPEED)
                                         // 0h = 130%
                                         // ...
                                         // 7h = 200%

    .LOCK3_EN                   = 0x1,   // Lock 3 (No Motor) Enable
                                         // 0h = Disable
                                         // 1h = Enable

    .LOCK2_EN                   = 0x1,   // Lock 2 (Abnormal BEMF) Enable
                                         // 0h = Disable
                                         // 1h = Enable

    .LOCK1_EN                   = 0x1,   // Lock 1 (Abnormal Speed) Enable
                                         // 0h = Disable
                                         // 1h = Enable

    .PARITY                     = 0x0    // Parity bit
                                         // 0h = Even parity
                                         // 1h = Odd parity
};






//**********************************************************************SETTINGS**************************************************************************

// User Configure Settings
uint32_t eeprom_config[24][2] = {
    {0x00000080, (uint32_t)&foc_ISD_Config.raw_data}, // ISD_CONFIG 
    {0x00000082, (uint32_t)&revDriveConfig.raw_data}, // REV_DRIVE_CONFIG     
    {0x00000084, (uint32_t)&motorStartup1.raw_data},  // MOTOR_STARTUP1        
    {0x00000086, (uint32_t)&motorStartup2.raw_data},  // MOTOR_STARTUP2       
    {0x00000088, (uint32_t)&closedLoop1.raw_data},    // CLOSED_LOOP1           
    {0x0000008A, (uint32_t)&closedLoop2.raw_data},    // CLOSED_LOOP2          	
    {0x0000008C, (uint32_t)&closedLoop3.raw_data},    // CLOSED_LOOP3          
    {0x0000008E, (uint32_t)&closedLoop4.raw_data},    // CLOSED_LOOP4       	 
    {0x00000094, (uint32_t)&refProfiles1.raw_data},   // REF_PROFILES1         
    {0x00000096, (uint32_t)&refProfiles2.raw_data},   // REF_PROFILES2         
    {0x00000098, (uint32_t)&refProfiles3.raw_data},   // REF_PROFILES3         
    {0x0000009A, (uint32_t)&refProfiles4.raw_data},   // REF_PROFILES4         
    {0x0000009C, (uint32_t)&refProfiles5.raw_data},   // REF_PROFILES5         
    {0x0000009E, (uint32_t)&refProfiles6.raw_data},	  // REF_PROFILES6         
    {0x000000A0, (uint32_t)&intAlgo1.raw_data}, 			// INT_ALGO_1         	 
    {0x000000A2, (uint32_t)&intAlgo2.raw_data}, 			// INT_ALGO_2         	 
		{0x000000A4, (uint32_t)&pinConfig.raw_data}, 			// PIN_CONFIG         	  
		{0x000000A6, (uint32_t)&deviceConfig1.raw_data},  // DEVICE_CONFIG1        
    {0x000000A8, (uint32_t)&deviceConfig2.raw_data},  // DEVICE_CONFIG2        
		{0x000000AA, (uint32_t)&periConfig1.raw_data}, 		// PERI_CONFIG1          		
		{0x000000AC, (uint32_t)&gdConfig1.raw_data},		  // GD_CONFIG1        		 
    {0x000000AE, (uint32_t)&gdConfig2.raw_data}, 			// GD_CONFIG2        		 	
		{0x00000090, (uint32_t)&faultConfig1.raw_data}, 	// FAULT_CONFIG1         
    {0x00000092, (uint32_t)&faultConfig2.raw_data}, 	// FAULT_CONFIG2         
};
 
 
//#define mcfDefaultValues mcfDataSheetDefaultValues
uint8_t calcMcf8329Crc(uint8_t *data, uint8_t length) {
    uint8_t crc = 0xFF; // Initial value

    while (length--) {
        crc ^= *data++;
        for (uint8_t i = 0; i < 8; i++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x07; // Polynomial x^8 + x^2 + x + 1
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}



void setMcfDriveStatus(bool status){
	
	
	 
}
bool clearAllMcfFault(void){
	
		ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	.mem_addr=0xEA
	};
		
	uint32_t temp=0; 
	
	controlAddress.op_rw=1;//Read
	READ_32_BIT(controlAddress.raw_data8,&temp);

	temp|=0x30000000;//28 29
	controlAddress.op_rw=0;//write
	WRITE_32_BIT(controlAddress.raw_data8,temp);	
	delay(500);	
	
		ddebug("\r\nClear All Error Done",temp);
	
	return true;
}
uint32_t getMcfRpm(void){
	return 0; 
}
bool setMcfSpeed(uint16_t speed){
		ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	.mem_addr=0x196, //algorithm status
	//.mem_addr=0x45c, //voltage
	//.mem_addr=0xec, 
	};
	
	
		uint32_t temp=0; 
	

	
	controlAddress.op_rw=1;//Read
	controlAddress.mem_addr=0xEC;
	READ_32_BIT(controlAddress.raw_data8,&temp);
	ddebug("\r\nPre Algo_debug1 Reg Is:0x%X",temp);
	temp|=(1U<<31)|(1U<<15);
	ddebug("\r\n Algo_debug1 Reg Is:0x%X",temp);
	controlAddress.op_rw=0;//write
	controlAddress.mem_addr=0xEC;
	WRITE_32_BIT(controlAddress.raw_data8,temp);
	
	
	temp&=0x8000FFFF;//clear Pre Speed
	temp|=(((uint32_t)(speed&0x7FFF)<<16)&0x7FFF0000);
	
	ddebug("\r\n Final : Algo_debug1 Reg Is:0x%X",temp);
		
	controlAddress.op_rw=0;//write
	controlAddress.mem_addr=0xEC;
	WRITE_32_BIT(controlAddress.raw_data8,temp);
	
	
	
	return true;
	
}
void readMcfFault(void){
			ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	.mem_addr=0x196, //algorithm status
	//.mem_addr=0x45c, //voltage
	//.mem_addr=0xec, 
	};
	
	
		uint32_t temp=0; 
	
	
	
		controlAddress.op_rw=1;//Read
	controlAddress.mem_addr=0xE0;
	READ_32_BIT(controlAddress.raw_data8,&temp);
	ddebug("\r\nGate Driver Fault Reg Is:0x%X",temp);
	
			controlAddress.op_rw=1;//Read
	controlAddress.mem_addr=0xE2;
	READ_32_BIT(controlAddress.raw_data8,&temp);
	ddebug("\r\nController Fault Reg Is:0x%X",temp);
	
}

float readVmVoltage(void){
	ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	.mem_addr=0x45c, //voltage

	};
	
		uint32_t temp=0; 

	READ_32_BIT(controlAddress.raw_data8,&temp);
	float VM=(float)(temp*60)/134217728.0f;
	ddebug("\r\nVM Voltage : %f",VM);
	return VM;
}
void readAlgoStatus(void){
				ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	.mem_addr=0xE4, 
 
	};
	
	
	uint32_t temp=0;  
	READ_32_BIT(controlAddress.raw_data8,&temp);
	float Mag=(float)(((temp>>16)&0xffff)*100)/32768.0f;
	float Duty=(float)(((temp>>4)&0xFFF)*100)/4096.0f;
	bool sysEn=(temp>>2)&0x1;
	ddebug("\r\nAlgoStatus:Reg Is:0x%X VoltMag: %f Duty:%f Sys_en:%d",temp,Mag,Duty,sysEn);
 
}
 
void readAlgorithmStatus(void){
	ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=0,//16bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	.mem_addr=0x196, 
 
	};
	
	
	uint16_t temp=0;  
	READ_16_BIT(controlAddress.raw_data8,&temp);
 
	ddebug("\r\nAlgorithm State 0x%X",temp);
		 
}
 



ALGORITHM_VARIABLES_Register_Typedef readAlgorithmVariableRegister(ALGORITHM_VARIABLES_Register registerAddress) {
    ControlWord24 controlAddress = {
        .op_rw = 1, // Read
        .crc_en = 0,
        .mem_sec = 0x0,
        .mem_page = 0x0,
        .mem_addr = registerAddress,
    };
		
		
	//check algoVariableFop.csa_gain_factor  valid value 	we need it for most of calculation . it should be valid if not it get it first!
		if(algoVariableFop.csa_gain_factor==-20){
			
			controlAddress.mem_addr = CSA_GAIN_FEEDBACK;
		}
		
    #define ALGO_STATE_DEBUG 1
		
		
    #define BASE_CURRENT 1.0f //Table 7-41. GD_CONFIG2 Register Field Descriptions
															//Base current (15 bit value) calculated based on gain settings
															//Base Current in Ampere = 1.5/(RSENSE × CSA_GAIN)
															//BASE_CURRENT = Base Current in Ampere × 32768/1200
															//Example: for 15A, enter 15 × 32768 / 1200

		#define MAXIMUM_SPEED_HZ 1.0f //Table 7-20. CONST_PWR Register Field Descriptions :30-15 MAX_SPEED R/W 0h Maximum Speed. (Maximum Speed (Hz) = MAX_SPEED / 16)
   
		#define MAX_POWER 1.0f // Table 7-20. CONST_PWR Register Field Descriptions: 14-4 MAX_POWER R/W 0h Maximum power. Maximum power (W) = MAX_POWER*10 mOhm /
														//RSENSE : {For MAX_POWER between 0 to 1023}. Maximum
														//power (W) = (2*MAX_POWER - 1024)*10 mOhm / RSENSE : {For
														//MAX_POWER between 1024 to 2047}.
 
    uint32_t temp32 = 0;
    uint16_t temp16 = 0;
 

    switch (registerAddress) {

        case ALGORITHM_STATE:
            controlAddress.dlen = 0; // 16Bit
            if (READ_16_BIT(controlAddress.raw_data8, &temp16)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nAlgorithm State 0x%X", temp16);
                #endif
                algoVariableFop.algorithmState = temp16;
            }
            break;

        case FG_SPEED_FDBK:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nFG_SPEED_FDBK 0x%X", temp32);
                #endif
                algoVariableFop.FG_SPEED_FDBK = temp32;
                algoVariableFop.EstimatedSpeedFg = ((float)temp32 / 134217728.0f) * MAXIMUM_SPEED_HZ;
            }
            break;

        case BUS_CURRENT:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nBUS_CURRENT 0x%X", temp32);
                #endif
                algoVariableFop.BUS_CURRENT = temp32;
                algoVariableFop.IBus = ((float)temp32 / 134217728.0f) * BASE_CURRENT / algoVariableFop.csa_gain_factor ;
            }
            break;

        case PHASE_CURRENT_A:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nPHASE_CURRENT_A 0x%X", temp32);
                #endif
                algoVariableFop.PHASE_CURRENT_A = temp32;
                algoVariableFop.IPhaseA = ((float)temp32 / 134217728.0f) * BASE_CURRENT / algoVariableFop.csa_gain_factor ;
            }
            break;

        case PHASE_CURRENT_B:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nPHASE_CURRENT_B 0x%X", temp32);
                #endif
                algoVariableFop.PHASE_CURRENT_B = temp32;
                algoVariableFop.IPhaseB = ((float)temp32 / 134217728.0f) * BASE_CURRENT / algoVariableFop.csa_gain_factor ;
            }
            break;

        case PHASE_CURRENT_C:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nPHASE_CURRENT_C 0x%X", temp32);
                #endif
                algoVariableFop.PHASE_CURRENT_C = temp32;
                algoVariableFop.IPhaseC = ((float)temp32 / 134217728.0f) * BASE_CURRENT / algoVariableFop.csa_gain_factor ;
            }
            break;

						
						
				case CSA_GAIN_FEEDBACK :
					 controlAddress.dlen = 0; // 16Bit
            if (READ_16_BIT(controlAddress.raw_data8, &temp16)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nCSA_GAIN_FEEDBACK 0x%X", temp16);
                #endif
                algoVariableFop.CSA_GAIN_FEEDBACK = temp16;
							  // Determine the CSA gain factor based on the CSA_GAIN_FEEDBACK value
								switch (algoVariableFop.CSA_GAIN_FEEDBACK) {
										case 0x0:
												algoVariableFop.csa_gain_factor = 40.0f;
												break;
										case 0x1:
												algoVariableFop.csa_gain_factor = 20.0f;
												break;
										case 0x2:
												algoVariableFop.csa_gain_factor = 10.0f;
												break;
										case 0x3:
												algoVariableFop.csa_gain_factor = 5.0f;
												break;
										default:
										break;
								}
		
            }
				break;
						
						
				case VOLTAGE_GAIN_FEEDBACK :
					 	controlAddress.dlen = 0; // 16Bit
            if (READ_16_BIT(controlAddress.raw_data8, &temp16)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nVOLTAGE_GAIN_FEEDBACK 0x%X", temp16);
                #endif
                algoVariableFop.VOLTAGE_GAIN_FEEDBACK = temp16;
								switch (algoVariableFop.VOLTAGE_GAIN_FEEDBACK) {
											case 0x0:
													algoVariableFop.volt_gain_feedback = 15.0f;
													break;
											case 0x1:
													algoVariableFop.volt_gain_feedback = 30.0f;
													break;
											case 0x2:
													algoVariableFop.volt_gain_feedback = 60.0f;
													break;
											default:
											break;
								}
            }
				break;	
				
				
        case VM_VOLTAGE:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nVM_VOLTAGE 0x%X", temp32);
                #endif
                algoVariableFop.VM_VOLTAGE = temp32;
                algoVariableFop.DcBusVoltage = ((float)temp32 * 60.0f) / 134217728.0f;
            }
            break;

        case PHASE_VOLTAGE_VA:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nPHASE_VOLTAGE_VA 0x%X", temp32);
                #endif
                algoVariableFop.PHASE_VOLTAGE_VA = temp32;
                algoVariableFop.PhaseAvoltage = ((float)temp32 * 60.0f) / (134217728.0f * 1.732f); // 1.732 is sqrt(3)
            }
            break;

        case PHASE_VOLTAGE_VB:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nPHASE_VOLTAGE_VB 0x%X", temp32);
                #endif
                algoVariableFop.PHASE_VOLTAGE_VB = temp32;
                algoVariableFop.PhaseBvoltage = ((float)temp32 * 60.0f) / (134217728.0f * 1.732f);
            }
            break;

        case PHASE_VOLTAGE_VC:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nPHASE_VOLTAGE_VC 0x%X", temp32);
                #endif
                algoVariableFop.PHASE_VOLTAGE_VC = temp32;
                algoVariableFop.PhaseCvoltage = ((float)temp32 * 60.0f) / (134217728.0f * 1.732f);
            }
            break;

        case SIN_COMMUTATION_ANGLE:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nSIN_COMMUTATION_ANGLE 0x%X", temp32);
                #endif
                algoVariableFop.SIN_COMMUTATION_ANGLE = temp32;
                algoVariableFop.SinCommutationAngle = (float)temp32 / 134217728.0f;
            }
            break;

        case COS_COMMUTATION_ANGLE:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nCOS_COMMUTATION_ANGLE 0x%X", temp32);
                #endif
                algoVariableFop.COS_COMMUTATION_ANGLE = temp32;
                algoVariableFop.CosCommutationAngle = (float)temp32 / 134217728.0f;
            }
            break;

        case IALPHA:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nIALPHA 0x%X", temp32);
                #endif
                algoVariableFop.IALPHA = temp32;
                algoVariableFop.IAlpha = ((float)temp32 / 134217728.0f) * BASE_CURRENT / (2 * algoVariableFop.csa_gain_factor );
            }
            break;

        case IBETA:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nIBETA 0x%X", temp32);
                #endif
                algoVariableFop.IBETA = temp32;
                algoVariableFop.IBeta = ((float)temp32 / 134217728.0f) * BASE_CURRENT / (2 * algoVariableFop.csa_gain_factor );
            }
            break;

        case VALPHA:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nVALPHA 0x%X", temp32);
                #endif
                algoVariableFop.VALPHA = temp32;
                algoVariableFop.VAlpha = ((float)temp32 / 134217728.0f) * 60.0f / 1.732f;
            }
            break;

        case VBETA:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nVBETA 0x%X", temp32);
                #endif
                algoVariableFop.VBETA = temp32;
                algoVariableFop.VBeta = ((float)temp32 / 134217728.0f) * 60.0f / 1.732f;
            }
            break;

        case ID:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nID 0x%X", temp32);
                #endif
                algoVariableFop.ID = temp32;
                algoVariableFop.Id = ((float)temp32 / 134217728.0f) * BASE_CURRENT / (2 * algoVariableFop.csa_gain_factor );
            }
            break;

        case IQ:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nIQ 0x%X", temp32);
                #endif
                algoVariableFop.IQ = temp32;
                algoVariableFop.Iq = ((float)temp32 / 134217728.0f) * BASE_CURRENT / (2 * algoVariableFop.csa_gain_factor );
            }
            break;

        case VD:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nVD 0x%X", temp32);
                #endif
                algoVariableFop.VD = temp32;
                algoVariableFop.Vd = ((float)temp32 / 134217728.0f) * 60.0f / 1.732f;
            }
            break;

        case VQ:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nVQ 0x%X", temp32);
                #endif
                algoVariableFop.VQ = temp32;
                algoVariableFop.Vq = ((float)temp32 / 134217728.0f) * 60.0f / 1.732f;
            }
            break;

        case IQ_REF_ROTOR_ALIGN:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nIQ_REF_ROTOR_ALIGN 0x%X", temp32);
                #endif
                algoVariableFop.IQ_REF_ROTOR_ALIGN = temp32;
                algoVariableFop.IqRefRotorAlign = ((float)temp32 / 134217728.0f) * BASE_CURRENT / (2 * algoVariableFop.csa_gain_factor );
            }
            break;

        case SPEED_REF_OPEN_LOOP:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nSPEED_REF_OPEN_LOOP 0x%X", temp32);
                #endif
                algoVariableFop.SPEED_REF_OPEN_LOOP = temp32;
                algoVariableFop.OpenLoopSpeedRef = ((float)temp32 / 134217728.0f) * MAXIMUM_SPEED_HZ;
            }
            break;

        case IQ_REF_OPEN_LOOP:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nIQ_REF_OPEN_LOOP 0x%X", temp32);
                #endif
                algoVariableFop.IQ_REF_OPEN_LOOP = temp32;
                algoVariableFop.IqRefOpenLoop = ((float)temp32 / 134217728.0f) * BASE_CURRENT / (2 * algoVariableFop.csa_gain_factor );
            }
            break;

        case SPEED_REF_CLOSED_LOOP:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nSPEED_REF_CLOSED_LOOP 0x%X", temp32);
                #endif
                algoVariableFop.SPEED_REF_CLOSED_LOOP = temp32;
                algoVariableFop.IQCurrentRef = ((float)temp32 / 134217728.0f) * BASE_CURRENT / (2 * algoVariableFop.csa_gain_factor ); // Adjust based on control mode
            }
            break;

        case ID_REF_CLOSED_LOOP:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nID_REF_CLOSED_LOOP 0x%X", temp32);
                #endif
                algoVariableFop.ID_REF_CLOSED_LOOP = temp32;
                algoVariableFop.IdRefClosedLoop = ((float)temp32 / 134217728.0f) * BASE_CURRENT / (2 * algoVariableFop.csa_gain_factor );
            }
            break;

        case IQ_REF_CLOSED_LOOP:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nIQ_REF_CLOSED_LOOP 0x%X", temp32);
                #endif
                algoVariableFop.IQ_REF_CLOSED_LOOP = temp32;
                algoVariableFop.IqRefClosedLoop = ((float)temp32 / 134217728.0f) * BASE_CURRENT / (2 * algoVariableFop.csa_gain_factor );
            }
            break;

						
				case ISD_STATE :
					 controlAddress.dlen = 0; // 16Bit
            if (READ_16_BIT(controlAddress.raw_data8, &temp16)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nISD State 0x%X", temp16);
                #endif
                algoVariableFop.ISD_STATE = temp16;
            }
				break;		
						
        case ISD_SPEED:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nISD_SPEED 0x%X", temp32);
                #endif
                algoVariableFop.ISD_SPEED = temp32;
                algoVariableFop.IsdSpeed = ((float)temp32 / 134217728.0f) * MAXIMUM_SPEED_HZ;
            }
            break;

				case IPD_STATE :
					  controlAddress.dlen = 0; // 16Bit
            if (READ_16_BIT(controlAddress.raw_data8, &temp16)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nIPD State 0x%X", temp16);
                #endif
                algoVariableFop.IPD_STATE = temp16;
            }
				break;
				
        case IPD_ANGLE:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nIPD_ANGLE 0x%X", temp32);
                #endif
                algoVariableFop.IPD_ANGLE = temp32;
                algoVariableFop.IpdAngle = ((float)temp32 / 134217728.0f) * 360.0f;
            }
            break;

        case ED:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nED 0x%X", temp32);
                #endif
                algoVariableFop.ED = temp32;
                algoVariableFop.Ed = ((float)temp32 / 134217728.0f) * 60.0f / 1.732f;
            }
            break;

        case EQ:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nEQ 0x%X", temp32);
                #endif
                algoVariableFop.EQ = temp32;
                algoVariableFop.Eq = ((float)temp32 / 134217728.0f) * 60.0f / 1.732f;
            }
            break;

        case SPEED_FDBK:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nSPEED_FDBK 0x%X", temp32);
                #endif
                algoVariableFop.SPEED_FDBK = temp32;
                algoVariableFop.EstimatedSpeed = ((float)temp32 / 134217728.0f) * MAXIMUM_SPEED_HZ;
            }
            break;

        case THETA_EST:
            controlAddress.dlen = 1; // 32Bit
            if (READ_32_BIT(controlAddress.raw_data8, &temp32)) {
                #if ALGO_STATE_DEBUG
                ddebug("\r\nTHETA_EST 0x%X", temp32);
                #endif
                algoVariableFop.THETA_EST = temp32;
                algoVariableFop.EstimatedAngle = ((float)temp32 / 134217728.0f) * 360.0f;
            }
            break;

        default:
            // Handle unexpected registers if needed
            break;
    }

    return algoVariableFop;
}
bool runMpet(void){
			
	ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	.mem_addr=0xEE, //ALGO_DEBUG2 Register (Offset = EEh) [Reset = 00000000h]
 
	};
	
	
		uint32_t temp=0; 
	

	
	controlAddress.op_rw=1;//Read
	READ_32_BIT(controlAddress.raw_data8,&temp);
	ddebug("\r\nPre Algo_debug2 Reg Is:0x%X",temp);
	temp|=(1U<<5);//MPET_CMD

	controlAddress.op_rw=0;//write
	WRITE_32_BIT(controlAddress.raw_data8,temp);
 
	ddebug("\r\n Final : Algo_debug1 Reg Is:0x%X",temp);
		
	return true;
	
	
}
bool setEEpromSettingsPtr(uint32_t settings[24][2]){
    unsigned int i;
 
	ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	};
 #define DEBUG_SET_EEPROM 1
	uint32_t temp=80; 
	/*
	#if DEBUG_SET_EEPROM 
	ddebug("\r\nRead MCF EEprom Value to Shadow Register");
	controlAddress.op_rw=0;//write
	controlAddress.mem_addr=0xEA;
	WRITE_32_BIT(controlAddress.raw_data8,0x40000000);

	#if DEBUG_SET_EEPROM 
	ddebug("\r\nRead MCF Shadow Register");
	controlAddress.op_rw=1;//Read
	// Read the initial EEPROM registers into pre_eeprom_write_regs array 
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=mcfDefaultValues[i][0];
		READ_32_BIT(controlAddress.raw_data8,&temp);
		#if DEBUG_SET_EEPROM \ddebug("\r\n i:%d regAddr:0x%X  Readvalue :0x%X",i,mcfDefaultValues[i][0],temp);
	}*/ 
	
	#if DEBUG_SET_EEPROM 
	ddebug("\r\nWrite Default Value To MCF Shadow Register");
	#endif
	controlAddress.op_rw=0;//write
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=settings[i][0];
		WRITE_32_BIT(controlAddress.raw_data8,*(uint32_t*)settings[i][1]);
		#if DEBUG_SET_EEPROM 
		ddebug("\r\n i:%d regAddr:0x%X  WriteValue :0x%X",i,settings[i][0],*(uint32_t*)settings[i][1]);
		#endif
	}
	delay(500);	

	#if DEBUG_SET_EEPROM 
	ddebug("\r\nRead MCF Shadow Register");
	#endif
	controlAddress.op_rw=1;//Read 
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=settings[i][0];
		READ_32_BIT(controlAddress.raw_data8,&temp);
		if(temp!=*(uint32_t*)settings[i][1]){
			#if DEBUG_SET_EEPROM 
			ddebug("\r\nMCF Write EEprom Not Verified At: 0x%X Register",settings[i][0]);
			#endif
			return false;
		}
		#if DEBUG_SET_EEPROM 
		ddebug("\r\n i:%d regAddr:0x%X  Readvalue :0x%X",i,settings[i][0],temp);
		#endif
	}
	#if DEBUG_SET_EEPROM 
	ddebug("\r\nMCF Verfied Shadow Register");
 #endif
	#if DEBUG_SET_EEPROM 
	ddebug("\r\nWrite Shadow To EEprom Register");
	#endif
	controlAddress.op_rw=0;//write
	controlAddress.mem_addr=0xEA;
	WRITE_32_BIT(controlAddress.raw_data8,0x8A500000);	
	delay(500);	
	//#if DEBUG_SET_EEPROM 
	ddebug("\r\nMCF ImporT EEprom Setting Compelete Successfully");
	//#endif
return true;	
	
}
bool setEEpromSettings(uint32_t settings[24][2]){
    unsigned int i;
 
	ControlWord24 controlAddress={
	.op_rw=1,//Read
	.crc_en=0,
	.dlen=1,//32bit
	.mem_sec=0x0,
	.mem_page=0x0,	
	};
	
 #define DEBUG_SET_EEPROM 1
	uint32_t temp=80; 
	/*
	#if DEBUG_SET_EEPROM 
	ddebug("\r\nRead MCF EEprom Value to Shadow Register");
	controlAddress.op_rw=0;//write
	controlAddress.mem_addr=0xEA;
	WRITE_32_BIT(controlAddress.raw_data8,0x40000000);

	#if DEBUG_SET_EEPROM 
	ddebug("\r\nRead MCF Shadow Register");
	controlAddress.op_rw=1;//Read
	// Read the initial EEPROM registers into pre_eeprom_write_regs array 
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=mcfDefaultValues[i][0];
		READ_32_BIT(controlAddress.raw_data8,&temp);
		#if DEBUG_SET_EEPROM \ddebug("\r\n i:%d regAddr:0x%X  Readvalue :0x%X",i,mcfDefaultValues[i][0],temp);
	}*/ 
	
	#if DEBUG_SET_EEPROM 
	ddebug("\r\nWrite Default Value To MCF Shadow Register");
	#endif
	controlAddress.op_rw=0;//write
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=settings[i][0];
		WRITE_32_BIT(controlAddress.raw_data8,settings[i][1]);
		#if DEBUG_SET_EEPROM 
		ddebug("\r\n i:%d regAddr:0x%X  WriteValue :0x%X",i,settings[i][0],settings[i][1]);
		#endif
	}
	delay(500);	

	#if DEBUG_SET_EEPROM 
	ddebug("\r\nRead MCF Shadow Register");
	#endif
	controlAddress.op_rw=1;//Read 
	for (i = 0; i < 24; i++){
		controlAddress.mem_addr=settings[i][0];
		READ_32_BIT(controlAddress.raw_data8,&temp);
		if(temp!=settings[i][1]){
			#if DEBUG_SET_EEPROM 
			ddebug("\r\nMCF Write EEprom Not Verified At: 0x%X Register",settings[i][0]);
			#endif
			return false;
		}
		#if DEBUG_SET_EEPROM 
		ddebug("\r\n i:%d regAddr:0x%X  Readvalue :0x%X",i,settings[i][0],temp);
		#endif
	}
	#if DEBUG_SET_EEPROM 
	ddebug("\r\nMCF Verfied Shadow Register");
 #endif
	#if DEBUG_SET_EEPROM 
	ddebug("\r\nWrite Shadow To EEprom Register");
	#endif
	controlAddress.op_rw=0;//write
	controlAddress.mem_addr=0xEA;
	WRITE_32_BIT(controlAddress.raw_data8,0x8A500000);	
	delay(500);	
	//#if DEBUG_SET_EEPROM 
	ddebug("\r\nMCF ImporT EEprom Setting Compelete Successfully");
	//#endif
return true;	
	
}
bool mcfInit(uint8_t moduleIndex){
 
	setEEpromSettingsPtr(eeprom_config);    
	//setEEpromSettings(mcfDataSheetDefaultValues);  
	
	
	setStarterDriveOff(false);
	setFopDriveOff(false);
	
	delay(500);
	setMcfSpeed(2000);
	

	return true;
}