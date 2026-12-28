# Board V6.1 first

**Decision of the owner:** the present board first. FOC on pump and separator, then communication, then the starter. When that works, the
hardware of these parts is proven, and the design of [board V7](BOARD_V7_SCHEMATIC.md) goes on with what was learned.

Everything here is read from the PCB and netlist files or calculated. **Nothing is measured.**

## Do the parts of V7 fit?

| Part of V7 | Place on V6.1 | Fits |
|---|---|---|
| TPH1R306PL, 60 V (pumps) | Q6, Q7, now TPHR8504PL, 40 V | **Yes**, same package SOP Advance. Compare the pins with the drawing before soldering |
| FD6288Q, TCAN1462, ACS37800, ICM-42688-P, EEPROM, TPSM63603, BC846, igniter and valve MOSFETs | the same parts | **Already there** |
| Overvoltage diode with 30 V stand-off | D3, SMB | Yes, but only the SMB size (SMBJ30A), not SMDJ30A |
| IPT067N20NM6, 200 V, TOLL | Q1 to Q4, Q8, Q9: D2PAK 7 pin | No. The present IPB044N15N5 (150 V) is good enough as long as no generator turns |
| IPF067N20NM6, 200 V, D2PAK 7 pin | the same places | **Yes**, same pins as IPB044N15N5 (gate 1, drain 4 and tab, source 2, 3, 5, 6, 7). Electrically the same as the IPT version. Not needed before a generator turns: 6.7 mΩ in place of 4.4 mΩ, so more heat at the starter |
| UCC21540 (converter) | IC7, QFN-24 | No |
| INA241A2, three shunts per motor | IC1, SOT-23-5, one shunt per motor | No. Not needed: see below |
| Two-phase converter, main switch, precharge | nothing | No. This is why the converter stays off on V6.1 |
| ESP32-S3, MAX31856, MAX31865, ADC128S102, comparators | nothing | No. The ESP32-S3 as a separate module, on wires |

So V6.1 can prove pump, separator, CAN, serial and starter. It cannot prove the converter and running with a generator.

## What the board has for FOC

| | Pump | Separator | Starter |
|---|---|---|---|
| PWM | FlexPWM2, submodules 0 to 2 | FlexPWM1 | FlexPWM3 |
| Current | One shunt 10 mΩ for all three phases, `G12`, ADC2_IN3 | The same, `K12`, ADC1/2_IN10 | **None** (H2) |
| Voltage of two phases | V `K10` IN12, W `L11` IN7 | U `H12` ADC2_IN1, V `H13` IN13 | U `L13` IN15, W `J11` IN5 |
| Star point of the three dividers | `J12` IN11 | `H14` ADC1_IN3 | `K11` IN6 |
| Third phase, on a pin without ADC | U `M14` | W `H10` | V `G11` |

- **One shunt is enough for FOC.** The DC current is sampled twice per PWM period, each time while another pair of phases carries it, and the
  three phase currents follow from that. When two duties are nearly equal, their pulses are moved apart a little. The price: more current ripple
  at low speed and slightly less voltage at the top. Written and simulated: [library](../firmware/lib/README.md#motor).
- **The third voltage is calculated:** the star point is the mean of the three phases, so third phase = 3 x star point - the other two.
  So on V6.1 pump and separator can do **both FOC and ESC, by a setting, without moving any resistor**.
- **Nothing switches off in hardware** when the current is too high. Only the program does it, within one PWM period. So for every first try: laboratory
  supply with a current limit.

## Changes on the board

For pump and separator, before the first motor:

| # | What | Why |
|---|---|---|
| 1 | Remove **D21**. Replace **D3** by SMBJ30A | Both conduct at a 28 V battery (H4, H5). Until then: not above 20 V |
| 2 | Behind the fuses of each bridge, from the drains of Q6 to the ground side of the shunt R6: 470 µF 50 V low ESR, and at least 3 x 10 µF 50 V ceramic with short wires | There is no capacitor at all (H1) |
| 3 | Remove the 2 nF at the gates: **C71, C72** (12 pieces) | They slow down switching off (H18). The program adds about 700 ns of dead time as well |
| 4 | **C24, C106** (4 pieces) from 150 pF to 15 pF | The current signal needs about 7 µs now, FOC with one shunt needs about 1 µs |
| 5 | Q6, Q7 to TPH1R306PL | Needed for 28 V. Up to 20 V the present ones can stay |
| 6 | **R144** from 284 kΩ to 20 kΩ | Without it the inlet temperature cannot be read. Not needed for the motors |

Range of the current: ±16.5 A. If the pump needs more: R18 and R163 from 10 kΩ to 4.7 kΩ give ±35 A.

For the starter, later: two Hall current sensors with 3.3 V output on the wires of phases U and W. The converter MOSFETs Q1 and Q2 have to be switched
on for it, because the battery reaches the starter only through them (H9). Without a generator that turns: the voltage inputs end at 36 V (H3).

## Communication

- **Serial:** `UART3_TX` and `UART3_RX` of the schematic end at the processor, there is no track. But pads 5 and 6 of the programming port go to `K14` and
  `L14`, which are also LPUART1 TX and RX, the same as on V7. The ESP32-S3 is connected there, with 3.3 V levels.
  Wires: pad 5 of `ProgramPort1` (TX of the ECU) to `RXD0` (`GPIO44`) of the ESP32-S3, pad 6 (RX) to `TXD0` (`GPIO43`), and ground.
- **CAN:** at `P4`, pins 5 and 6, with 120 Ω on the board.

## Order

| Step | What | Passed when |
|---|---|---|
| 1 | New program [`firmware/board/v61/`](../firmware/board/v61/README.md), with the libraries of V7. The old Keil project is not touched. Converter and starter always off | **Done:** runs on the simulated board |
| 2 | FOC with one shunt in `firmware/lib/motor/` | **Done:** simulated motor, all the tests of three shunts |
| 3 | Board without motor, 18 V, limit 0.5 A: supplies, LED, serial, CAN, EEPROM | Station page shows the ECU |
| 4 | Gates of one bridge with the oscilloscope, then all six pairs | No overlap, dead time as calculated |
| 5 | Thermocouple input bridged with a short wire, see below. Small motor at the pump output, limit 2 A: current signal, measuring the motor, FOC | Turns without jerks, warm at most |
| 6 | The real pump, then the separator, then both at 28 V | One hour with cool MOSFETs |
| 7 | CAN and ESP32-S3 with everything running | No lost messages |
| 8 | Starter: sensors, converter switched through, FOC, then ESC | Cranks the engine without fuel |

Then the converter and board V7.

## On the bench

Steps 3 to 5 in detail. Laboratory supply at 28 V terminal, 18 V at first.

1. **Load** the target `Loader` once, then `Jetcu V6.1` (Keil), or `jetcu_v61.hex` with any SWD programmer. Limit 0.5 A.
2. **Wire bridge at the thermocouple input.** Without a cold exhaust temperature the program refuses to turn the pump. With the bridge it reads
   the temperature of the board. Remove it before a real sensor is connected.
3. **Page:** voltage as on the meter, current of the board, board temperature. Write down every text that the page shows.
4. **Gates:** on the page "Set up an engine", near the end under "A new board on the bench": Gates, "Pump", then "Separator". Half high, half low, nothing turns. With two probes: never both gates of a
   pair above 1 V.
5. **Valve and igniter** with a meter at the outputs, no fuel, no igniter connected: the button "Fuel valve" has to switch the output of the valve.
6. **Motor:** set the number of pole pairs, limit 2 A, then "Identify the motors", accept, save. Then "Pump" under "Test every part", with the lowest speed.
7. Only if it runs smoothly: 24 V, then 28 V with D21 removed and D3 replaced, and more current.
