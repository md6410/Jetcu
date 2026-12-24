# Board V7: pin assignment of the RT1064

Same processor and package as V6.1 (MIMXRT1064CVJ5B). The master list is [`hardware/v7/pins.csv`](../hardware/v7/pins.csv).

**What was checked.** `python3 tests/check_pins.py` compares the list with the pads in the V6.1 schematic symbol and the pin functions in
NXP's `fsl_iomuxc.h`: no ball or function used twice, every function exists on its pad, no boot pin used, each half bridge on one PWM
submodule, and any two phases of a motor on different converters.

**Checked against NXP.** All ADC channels and the 50 other pin functions agree with the i.MX RT1060 reference manual, rev. 3 (the RT1064 has the same pins and mux tables).
Routing for the hardware trip: TRIP_ST, TRIP_FP, TRIP_SP, TRIP_BK go to FAULT0 of their own PWM unit, TRIP_REV to FAULT1 of unit 4, TRIP_12V to FAULT2 and TRIP_OV to FAULT3, which are shared by all four units.

| Group | Signal and ball | Note |
|---|---|---|
| Starter PWM | ST_HU `E1`, ST_LU `C6`, ST_HV `C5`, ST_LV `D5`, ST_HW `C4`, ST_LW `D4` | As on V6.1 |
| Fuel and oil pump PWM | FP_HU `H5`, FP_LU `H4`, FP_HV `H3`, FP_LV `C2`, FP_HW `G1`, FP_LW `G3` | As on V6.1 |
| Separator PWM | SP_HU `G2`, SP_LU `D3`, SP_HV `D2`, SP_LV `B3`, SP_HW `A2`, SP_LW `D1` | As on V6.1 |
| Converter PWM | BK_H1 `E3`, BK_L1 `F3`, BK_H2 `F4`, BK_L2 `G4` | Phase 2 is new. `F4` was the interrupt of the IMU |
| Hardware trip | TRIP_ST `H2`, TRIP_FP `F2`, TRIP_SP `G5`, TRIP_BK `J2`, TRIP_REV `E5`, TRIP_OV `A11`, TRIP_12V `B11` | New. They reach the PWM fault inputs through the crossbar, so no code is involved |
| Motor current | ST_IU `H13`, ST_IV `J11`, ST_IW `H12`, FP_ADC_U `M13`, FP_ADC_V `K11`, FP_ADC_W `H11`, SP_ADC_U `H14`, SP_ADC_V `L11`, SP_ADC_W `G12` | New, see below. For pump and separator, resistors choose the currents (FOC) or the phase voltages (ESC) |
| Converter current | BK_I1 `L10`, BK_I2 `J14` | New |
| Voltage | V_BUS `M12`, V_28 `L12`, ST_VU `K12`, ST_VV `J12`, ST_VW `K10` | Starter phase voltages: ESC mode, and to catch the turning generator |
| Current in ESC mode | FP_ISUM `J13`, SP_ISUM `L13` | Mean of the three phase currents, see below |
| CAN | CAN_TX `M3`, CAN_RX `M4`, CAN_STB `M5` | As on V6.1 |
| ESP32-S3 | ESP_RX `A6`, ESP_TX `B6`, ESP_EN `C12`, ESP_BOOT `D12` | Serial line of V6.1. Names as seen from the ESP32 |
| Debug | DBG_TX `K14`, DBG_RX `L14`, SWDIO `E14`, SWDCLK `F12` | As on V6.1, so the serial loader in the boot ROM keeps working |
| Outputs | FUEL_VALVE `A7`, IGNITION `C7`, MAIN_SW_EN `C13`, GATE_12V_EN `B12`, PRECHARGE `M11`, RPM_OUT `D11`, WDOG_B `D14` | `A7` and `C7` were swapped at the pads on V6.1 (H6) |
| Inputs | SW_IN `L5`, FUSE_FP `B14`, FUSE_SP `B13`, FUSE_VALVE `A13`, FUSE_IGN `F1`, PG_3V3 `H1`, PG_5V `B1`, PG_12V `C14` | As on V6.1 |
| SPI2 | SPI2_SCK `L4`, SPI2_MOSI `P3`, SPI2_MISO `N4`, SPI2_CS `L3`, ADC_CS `D7`, TC_CS `E12`, RTD_CS `D13` | Thermocouple converter with fault detection (H15, H16), converter for the resistance sensor in the inlet, ADC for the slow signals |
| IMU | ICM_SCK `J4`, ICM_CS `J3`, ICM_MOSI `J1`, ICM_MISO `K1`, ICM_INT `C11` | Only the interrupt moves |
| I2C | I2C2_SDA `P4`, I2C2_SCL `P5`, EE_SDA `N3`, EE_SCL `P2` | Power monitor, pressure sensor, EEPROM |
| LED | LED `A5` | As on V6.1 |

## Current sensors

Decided with the owner: three low side shunts for every motor.

| Place | Shunt | Amplifier | Range | Hardware trip |
|---|---|---|---|---|
| Starter, 3 phases | 1 mΩ | INA241A2, gain 20 | ±82 A | 67 A |
| Pump and separator, 3 phases each | 2 mΩ | INA241A2 | ±41 A | about 33 A |
| Converter, 2 phases, after the inductor | 1 mΩ | INA241A2 | ±82 A | 29 A, and reverse current |
| Battery line | ACS37800 of V6.1 | built in | | Display of voltage, current and power only |

- Amplifiers run from 3.3 V with the zero at 1.65 V. The zero is measured at every start with all bridges off.
- The V6.1 circuit (10 mΩ, AD8605, 10 kΩ with 150 pF) is dropped. It needs about 7 µs to settle and ends at ±16.5 A.
- Phase W of each motor is on ADC2, V on both, U on ADC1 or on both. So the two phases with the longest low side time can always be sampled together.
- The three currents of a motor must add up to zero. If they do not, a sensor has failed.

## FOC or ESC

The processor has 20 analog inputs. FOC needs three currents per motor, an ESC (six-step) three voltages and one current. The owner's decision: **no multiplexers**;
pump and separator are built either for FOC or for ESC, chosen by resistors.

| Motor | Inputs | FOC and ESC |
|---|---|---|
| Starter | 3 currents, 3 voltages (2 x 49.9 kΩ, 2.2 kΩ, 100 pF, 153 V) | Both at any time. The setting chooses, and FOC can change to ESC by itself when it fails |
| Pump, separator | 3 inputs for currents **or** voltages (33 kΩ, 2.2 kΩ, 100 pF, 53 V), 1 for the ESC current | Chosen by resistors, separately for each motor. No change while running |

For each phase there are two places for a 0 Ω resistor at the input:

| | Pump | Separator |
|---|---|---|
| FOC, fitted as standard | R453, R458, R463 | R553, R558, R563 |
| ESC | R454, R459, R464 | R554, R559, R564 |

- **Fit only one group per motor**, and set `pump.mode` or `separator.mode` to match. If they do not match, the motor does not start and shows a sensor fault: the firmware
  sees half the measuring range where 0 V is expected, or the other way round. Both groups by mistake: nothing breaks.
- **Current in ESC mode:** three 1 kΩ resistors give the mean of the three amplifiers (`FP_ISUM`, `SP_ISUM`). In six-step only one shunt carries current when the sample is
  taken, so this is a third of the motor current. It is connected in both cases.
- The hardware trip sees the three currents before the 0 Ω resistors, so it protects in both cases.
- In ESC mode the speed limit is 80000 / pole pairs rpm: 20000 rpm with 4 pole pairs. The motor data cannot be measured by the ECU.

## Hardware trip

Sixteen comparators, four chips of one quad type with open-drain outputs and a response well below 1 µs:

| Line | Comparators | Effect |
|---|---|---|
| TRIP_ST, TRIP_FP, TRIP_SP | 3 each, one per phase | That motor bridge off |
| TRIP_BK | 2 | Converter off for the rest of the cycle |
| TRIP_REV | 2 | Converter low sides off. Ignored during the start, when the current is meant to flow backwards |
| TRIP_OV | 100 V bus above 110 V, 28 V bus above 33 V | Converter off |
| TRIP_12V | Gate supply below 10 V | All bridges off |

The comparators inside the RT1064 are not used, because each one can only watch one signal at a time.

**Shorting the generator** after TRIP_OV is done by the control interrupt of the converter within 50 µs, not by hardware alone. Without a running processor
the bus rises to the open-circuit voltage of the generator. That is safe only while this voltage stays below the 160 V of the capacitors, which must
be measured.

## Slow analog inputs

Temperature of starter bridge, converter and pump bridges, throttle, fuel pressure, 12 V and 5 V go to an ADC128S102 (8 inputs, 12 bit) at SPI2. This frees the input for the ESC current
of the separator. Its clock must be 8 to 16 MHz, the two temperature converters on the same lines allow only 5 MHz: set the clock per chip select. The first result after CS goes low belongs
to the channel that was asked for before.

## Measuring times

| Every | Measured |
|---|---|
| 25 µs | Converter currents, each in the middle of its pulse, and both bus voltages |
| 25 µs | Pump, and half a period later the separator |
| 50 µs | Starter, between the two |

That occupies each converter for roughly a third of the time. Estimated, to be measured on the processor.
