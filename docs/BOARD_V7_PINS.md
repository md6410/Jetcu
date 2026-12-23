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
| Motor current | ST_IU `H13`, ST_IV `J11`, ST_IW `H12`, FP_IU `M13`, FP_IV `K11`, FP_IW `H11`, SP_IU `H14`, SP_IV `L11`, SP_IW `G12` | New, see below |
| Converter current | BK_I1 `L10`, BK_I2 `J14` | New |
| Voltage | V_BUS `M12`, V_28 `L12`, ST_VU `K12`, ST_VV `J12`, ST_VW `K10` | Starter phase voltages: ESC mode, and to catch the turning generator |
| Phase voltage multiplexer | V_MUX `J13`, VMUX_S0 `A4`, VMUX_S1 `B2`, VMUX_S2 `B4` | Phase voltages of pump and separator for ESC mode, see below |
| Slow analog | AN_MUX `L13`, MUX_S0 `D7`, MUX_S1 `E7`, MUX_S2 `E8` | New. One 8 to 1 multiplexer |
| CAN | CAN_TX `M3`, CAN_RX `M4`, CAN_STB `M5` | As on V6.1 |
| ESP32-S3 | ESP_RX `A6`, ESP_TX `B6`, ESP_EN `C12`, ESP_BOOT `D12` | Serial line of V6.1. Names as seen from the ESP32 |
| Debug | DBG_TX `K14`, DBG_RX `L14`, SWDIO `E14`, SWDCLK `F12` | As on V6.1, so the serial loader in the boot ROM keeps working |
| Outputs | FUEL_VALVE `A7`, IGNITION `C7`, MAIN_SW_EN `C13`, GATE_12V_EN `B12`, PRECHARGE `M11`, RPM_OUT `D11`, WDOG_B `D14` | `A7` and `C7` were swapped at the pads on V6.1 (H6) |
| Inputs | SW_IN `L5`, FUSE_FP `B14`, FUSE_SP `B13`, FUSE_VALVE `A13`, FUSE_IGN `F1`, PG_3V3 `H1`, PG_5V `B1`, PG_12V `C14` | As on V6.1 |
| SPI2 | SPI2_SCK `L4`, SPI2_MOSI `P3`, SPI2_MISO `N4`, SPI2_CS `L3`, TC_CS `E12`, RTD_CS `D13` | Thermocouple converter with fault detection (H15, H16), converter for the resistance sensor in the inlet |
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

## Phase voltages: FOC or ESC for every motor

V6.1 measures the voltage of all nine motor wires. Drafts 1 and 2 of V7 kept only the three of the starter, because the inputs were needed for the current
sensors of FOC. **That was a mistake, found by the owner.** Draft 3 has all nine again, so each motor can run with FOC, as an ESC (six-step), or with FOC
and change to ESC by itself when FOC fails.

| Motor | Divider | Range | Way to the processor |
|---|---|---|---|
| Starter | 2 x 49.9 kΩ, 2.2 kΩ, 100 pF | 153 V | Three inputs of its own |
| Pump, separator | 33 kΩ, 2.2 kΩ, 100 pF | 53 V | One more 74HC4051 to `V_MUX`, the last free analog input |

One input is enough, because an ESC needs only the voltage of the wire that is not driven at the moment. The code sets the multiplexer.

| VMUX_S2, S1, S0 | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
|---|---|---|---|---|---|---|---|---|
| Shows | FP_U | FP_V | FP_W | ground | SP_U | SP_V | SP_W | ground |

Pump and separator are sampled half a period (12.5 µs) apart. The voltage has settled 1.8 µs after a change. In the table of the motor library the starter stands
between the two. The currents do not pass the multiplexer: if it fails, FOC and the hardware trips still work.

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

**Shorting the generator** after TRIP_OV is done by the highest priority interrupt within about 10 µs, not by hardware alone. Without a running processor
the bus rises to the open-circuit voltage of the generator. That is safe only while this voltage stays below the 160 V of the capacitors, which must
be measured.

## Slow analog inputs (AN_MUX)

Temperature of starter bridge, converter and pump bridges, throttle, fuel pressure, ground, 12 V and 5 V.

## Measuring times

| Every | Measured |
|---|---|
| 12.5 µs | Converter currents, bus voltages |
| 25 µs | Pump, and half a period later the separator |
| 50 µs | Starter, between the two |

That occupies each converter for roughly a third of the time. Estimated, to be measured on the processor.
