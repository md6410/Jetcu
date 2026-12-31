# Board V7: review of the schematic for all conditions

Draft 3 of the schematic, checked for voltage, current, temperature, noise, faults and start-up. **Everything here is calculation and reading of datasheets.
Nothing was simulated in SPICE, measured or built.**

The limits set by resistors are recalculated from the schematic at every test run: `python3 tests/check_margins.py` (resistors 1 % plus temperature, supply,
comparator and amplifier errors, all at their worst together). It finds 0 problems in draft 5. The same script reports the faults 1, 2, 3 and 5 below in draft 1.

## Faults found in draft 1, all corrected

| | Fault | What would have happened | Now |
|---|---|---|---|
| 1 | Trip limit of pump and separator at 3.17 V. The amplifier is only sure to reach 3.10 V | **The overcurrent protection might never have acted** | 3.0 V, 32 to 36 A. Starter also 3.0 V, 64 to 72 A |
| 2 | Gates of the three SI7469DP got half of the supply | Up to 24 V in a fault, 20 V allowed | 32 %: 4.9 V at 16 V, 15.4 V at 47 V |
| 3 | Switch input, RPM output, inlet sensor and 5 V sensor supply without protection | One damaged cable touching 28 V destroys the processor or the 5 V supply | Series resistors, clamps, ESD diodes, a diode and a resettable fuse |
| 4 | CAN protection diode for 24 V networks | Conducts if the CAN cable touches 28 V | ESD2CAN36, 36 V |
| 5 | Fuse check needed up to 25 V to read "good" | False alarm whenever the battery sags during a start | Reads good above 18 V |
| 6 | Regulator of the ESP32 in SOT-23, 0.6 W and more | Too hot in warm air. Also supplied before the processor and fed it through the signal lines | TPS2553: current limit 0.8 to 0.95 A, about 0.03 W, switched on together with the processor |
| 7 | ESP32-S3 module N16R8 | Rated up to 65 °C only | N16R2, 85 °C. 2 MB of extra memory instead of 8 MB. The other one fits on the same pads |
| 8 | No filter between shunt and amplifier | The inductance of a shunt (1 to 3 nH) turns every switching edge into a spike of several volts at the amplifier output | 2 x 10 Ω with 47 nF (converter 10 nF) at every shunt |
| 9 | Long PWM and trip lines without a filter | Switching noise could turn a gate on or trip for nothing | 100 pF at every driver input and trip line |
| 10 | Dead time capacitor 2.2 nF | Datasheet allows 1 nF at most | 1 nF |
| 11 | No place for damping at the motor phases | A ringing phase could not be corrected without a new board | RC places at all 11 switching nodes. Since draft 8 fitted at converter, pump and separator |
| 12 | Reset chip only up to 85 °C | | Version for 125 °C |

## Draft 3: compared with V6.1, function by function

The owner found that the **phase voltages of pump and separator** were missing, so these two could not run as an ESC. The review of draft 2 had only looked at what was drawn, not at
what was left out. So every connected ball of the V6.1 processor and every part of V6.1 was now compared with V7:

| V6.1 | V7 |
|---|---|
| Phase voltages of all three motors, with comparators in the processor | Starter was there. **Pump and separator were missing, added in draft 3.** Since draft 5 resistors choose currents or voltages, without a multiplexer |
| Starter filter 1 nF (V7 draft 2) | Too slow for ESC at small duty (2.2 µs). Now 100 pF, 0.2 µs |
| One supply current per pair of motors, 10 mΩ | Three phase currents per motor |
| Exhaust gas and inlet temperature, both from millivolt amplifiers (gain 83 and 285) | Exhaust gas: MAX31856. **Inlet: a low resistance sensor (owner), so a MAX31865 replaces the NTC input of the earlier drafts** |
| Switch, RPM output, knob with 10 V, CAN | Same pins 1 to 6 of the connector, ground added on pin 7 |
| Fuel valve, igniter, four fuse checks, power good signals | There |
| Power monitor ACS37800, motion sensor, EEPROM, programming connector with serial loader, both crystals | There |
| Converter with two bridges in parallel | Two phases, each with its own current measurement |
| Spare PWM outputs without a connection | Not used. Free |

Also checked in draft 5: 0 errors and 0 warnings in the electrical rules check of KiCad, 24 of 24 damaged copies found.

**A useful extra:** with the bridge off, a motor wire must read 0 V. If it reads the supply, a high side MOSFET is shorted. The firmware can check this before every start.

## Voltages

| Net | Normal | Worst case considered | Weakest part on it |
|---|---|---|---|
| VBUS | up to 80 V, 100 V allowed | Converter off at 101 to 119 V. Open generator up to 160 V | 160 V capacitors, then 200 V MOSFETs. TVS starts at 133 V |
| V28 | 24 to 29.4 V | 47 V: converter MOSFET shorted at 109 V, battery disconnected | 50 V capacitors, 60 V MOSFETs |
| VAUX | 0.5 V below | 37.5 V in the same fault | Supply modules: 36 V, for a moment 40 V |
| Battery during a start | about 18 to 20 V | 13 V | 12 V supply needs about 13 V. Main switch opens between 10 and 14.4 V |
| 3.3 V, 5 V, 12 V | | 3.21 to 3.44, 4.83 to 5.21, 11.5 to 12.5 V | All parts inside their ranges |

- **28 V limits in the right order:** charging 29.4 V, converter off 30.7 to 35.9 V, main switch opens 30.9 to 37 V.
  Keep the regulated voltage at or below 28.8 V. In frost (-40 °C) the TVS starts to conduct at about 31 V.
- **Voltage reading:** up to 6 % wrong before calibration in the worst case, which is 1.7 V on a lead acid battery, far too much for charging. **Calibrate once** with a good meter and store the factor in the memory.
- **Reversed battery:** the TVS conducts and the external fuse (60 A) blows. The TVS probably dies with it and must be replaced. Different terminals or connectors for + and - prevent it.

## Power up, power down, stopped processor

1. Battery on: VAUX, 5 V, always-on 3.3 V, then 3.3 V. All gates are held low by resistors, the 12 V gate supply is off, the 28 V bus is empty.
2. Firmware runs: gate supply on, zero of the current sensors, precharge, main switch.
3. Processor stops or resets: all outputs go low through resistors, the fuel valve closes.
4. 5 V missing: always-on 3.3 V disappears, the processor switches its own 3.3 V off, everything is off. So the comparators can never be dead while the bridges run.
5. 28 V bus falls below 10 to 14.4 V: main switch opens. The firmware must precharge again.

## Shorts and broken cables

| Event | What protects | Result |
|---|---|---|
| Motor phase to phase | Shunt, comparator, about 2 µs | Current rises to 90 A (pump) or 270 A (starter, 1 µH of cable). MOSFETs allow this pulse. Bridge off |
| **Motor phase to ground** | Since draft 9: current sensor in the plus supply of each bridge, below 1 µs | Bridge off. About 230 A at the starter and 85 A at the pump with 1 µH of cable (estimate). See below |
| Fuel valve or igniter cable to ground | 7 A fuse | The SI7469DP probably fails too, the output stays off or the fuse is open |
| Any wire of the aircraft or sensor connector to ground or 28 V | Resistors, clamps, diodes | Nothing damaged |
| CAN wires to 28 V | 36 V diodes, transceiver | CAN stops, nothing damaged |
| Battery cable breaks while generating | Capacitors, trip limits | See [`BOARD_V7_POWER.md`](BOARD_V7_POWER.md) |
| Converter MOSFET shorted | Main switch opens, generator is shorted by the low sides | Aircraft protected |

**Phase to ground** is not seen by the shunts, because they are on the low side (chosen for FOC). A cable rubbing on the engine is a realistic case, so draft 9 adds a TMCS1123 in the supply of each bridge
([`RINGING_AND_PROTECTION.md`](RINGING_AND_PROTECTION.md)). It does not see a weak contact below its limit, and a short directly at the terminal can still be too fast. The firmware must therefore also
start every motor with very short pulses and check that the three currents add up to zero. If they do not, stop within one period. The cables need a protective sleeve.

**RPM wire:** goes to the autopilot (owner). 3.3 V pulses with 4.7 kΩ in series suit a normal logic input. Switch off a strong pull-up or pull-down there (below about 47 kΩ), and connect the ground pin 7 as well.

## Noise

- **Current measurement:** 2 x 10 Ω and 47 nF give 0.94 µs, which matches a 1 mΩ shunt with 1 nH and a 2 mΩ shunt with 2 nH. A smaller value lets spikes through. Together with the comparator the trip takes about 2 µs. Tune the 47 nF on the first board.
- **Fault inputs of the PWM units:** set their digital filter to about 1 µs. The comparators have no hysteresis, the filter and the latch of the PWM unit replace it.
- **Measuring moment:** converter, pumps and starter run at multiples of 20 kHz from one clock, so the currents can be sampled when nothing switches.
- **Common reference:** limits, amplifiers and ADC use the same 3.3 V, so its error cancels in every current.
- **Radio:** the ESP32 draws pulses of about 0.35 A. It must get its 3.3 V directly from the output of the module, not through the processor area.
- **Igniter:** the strongest source of noise on the aircraft. Its cable must be twisted, away from sensor cables, and its ground must not pass through the sensor ground.

## Temperature

| Limit | Parts |
|---|---|
| **85 °C air inside the housing** | ESP32, ICM-42688-P, BMP390L, AP2112K, connectors |
| 105 °C at the chip | RT1064 |
| 105 °C | Electrolytic capacitors: use 105 °C types with 5000 h. Every 10 °C less doubles their life |
| 125 °C and more | Gate drivers, amplifiers, comparators, supply modules, CAN, inductors |

- **Permitted air around the housing** is much lower, because the board heats the inside. See the cooling table in [`BOARD_V7_POWER.md`](BOARD_V7_POWER.md): 50 °C at 40 A needs a finned aluminium housing or moving air.
- Shunts: 1.6 W at 40 A RMS (starter), 0.4 W at 20 A (converter), 0.8 W at 20 A (pump). Rated 3 W.
- Fuses lose about 25 % at 85 °C: 3 x 7 A then carry about 16 A.
- Ripple current: 100 V bus 9 to 10 A at 40 A output, which the 26 ceramics carry. A pump at 10 A RMS puts about 5 to 6 A on the 28 V side, shared by its own and the common capacitors. **If a pump really needs more than 10 A RMS, add a second 470 µF at its bridge.**
- Limits of the firmware stay as decided: reduce the current from 95 °C, stop at 110 °C.

## What this review cannot settle

| | Needed |
|---|---|
| Generator: voltage without load, short circuit current | Measurement. Voltage must stay below 160 V |
| Pumps, starter: real current, resistance, inductance | Measurement |
| Inlet temperature sensor | PT100 with two wires (owner). Compare with a thermometer once, 0.4 Ω of cable are 1 °C |
| Fuel pressure sensor | Type. 0 to 5 V is assumed |
| Thermocouple | Its junction must be insulated from the sheath. The MAX31856 only works between 0.5 and 1.4 V above ground |
| Knob for starting by hand | Its resistance. Pin 4 only feeds this knob, nothing else (owner). With 5 to 10 kΩ it gets 10 to 10.6 V at full, like on V6.1. The input measures up to 18 V, so 12 V behind the 560 Ω is fine, and the throttle calibration takes the rest |
| Gate resistors, damping, 47 nF | First board, with an oscilloscope |
