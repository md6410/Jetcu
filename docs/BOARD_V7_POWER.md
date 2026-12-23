# Board V7: hardware selection

**A selection on paper, not a tested design.** Losses and currents are calculated, not simulated or measured. MOSFET, inductor,
gate driver and amplifier data was read in the datasheets. The pin assignment of the RT1064 is the next step and can still
change details.

## Requirements from the owner

- Generator: up to 80 V in normal use, 100 V must be allowed at the input.
- Output: 28 V at 30 A, plus the consumption of the pumps. Starting from a 28 V battery.
- One i.MX RT1064 controls everything: starter, pump, separator, converter. No motor or converter controller chips.
- FOC for the pumps and, if possible, the starter. As little heat as possible.
- One MOSFET type everywhere if possible, and few different parts.
- The board must survive losing the battery at any moment. V6.1 burned its low side MOSFETs in that case.
- An ESP32-S3 with a web station, connected by CAN and by serial. On CAN the ECU behaves exactly like the factory one.

## Structure

```
                              100 V bus                        28 V bus
starter/generator <-> bridge <----+----> two-phase converter <----+----> main switch <----> battery, aircraft
                                  |      (works in both           +----> pump bridge
                                  |       directions)             +----> separator bridge
                              capacitors                          +----> 12 V, 5 V, 3.3 V, igniter, valves
```

- **Generating:** the starter bridge rectifies, the converter steps down to 28 V.
- **Starting:** the converter high sides are held on, so the battery feeds the 100 V bus through the two inductors. This replaces a separate
  start path. The high sides need a very short pause every few milliseconds to recharge their gate supply.
- **Main switch:** four MOSFETs, two in parallel in each direction, back to back. If a converter high side fails as a short, this switch keeps 80 V away from the
  aircraft.

What stays outside the processor is only what a processor cannot do: gate drivers, current amplifiers, comparators and power
supplies. None of them holds a program or makes a control decision.

## MOSFET: one type for the whole board

**IPT025N15NM6**, 150 V, 2.5 mΩ, 263 A, TOLL package. 26 pieces:

| Place | Number |
|---|---|
| Starter bridge | 6 |
| Converter | 4 |
| Pump bridge | 6 |
| Separator bridge | 6 |
| Main switch, two in parallel per direction | 4 |

Comparison with every position filled by the same part. Estimated MOSFET loss at 80 V bus and 40 A total output (30 A plus 10 A for
the pumps), both pump motors at 10 A RMS:

| One type everywhere | Converter | Rectifier | Two pump bridges | Main switch | Total | Starter bridge, start at 100 A |
|---|---|---|---|---|---|---|
| **IPT025N15NM6**, 150 V | 17 W | 1 W | 7 W | 3 W | **28 W** | **68 W** |
| IPT034N15NM6, 150 V | 14 W | 2 W | 6 W | 4 W | 27 W | 97 W |
| IPB038N15NM6, 150 V | 15 W | 2 W | 7 W | 5 W | 29 W | 112 W |
| IPB044N15N5, 150 V (V6.1) | 15 W | 2 W | 7 W | 5 W | 29 W | 106 W |
| IPT067N20NM6, 200 V | 19 W | 4 W | 9 W | 8 W | 39 W | 173 W |

- **Why this one:** in continuous use the first four are equal within the accuracy of the estimate. During the start the IPT025N15NM6 stays
  clearly cooler.
- **What one type costs:** about 5 W more than the best part in each place, mainly in the converter and the pumps.
- **What it gains besides purchasing:** the pump bridges also withstand 150 V. If a converter high side fails as a short, the pump
  bridges survive, where 40 V or 60 V parts would burn too.
- **150 V or 200 V:** designed for 100 V continuously. 150 V leaves 50 V for ringing, and the hardware limit is at 110 V. 200 V
  would cost about 11 W more, and 2.5 times the heat during the start. If ringing on the test board exceeds 30 V,
  the IPT067N20NM6 fits the same TOLL footprint.
- **Second source:** onsemi NTBLS4D0N15MC (150 V, 4.4 mΩ) and MCC MCTL4D0N15YH (150 V, 4 mΩ) are also TOLL parts, with more heat. Their
  datasheets and pinout have not been checked yet. The IPB044N15N5 works electrically too, but needs another footprint.
- Beware of copies. Measure the on-resistance of a few pieces of every delivery.

## The body diode as three-phase rectifier

| | IPB044N15N5 (V6.1) | IPT025N15NM6 (V7) | Needed at 1.2 kW |
|---|---|---|---|
| Continuous diode current, case at 25 °C | 174 A | 263 A | 15 A at 80 V, 24 A at 50 V |
| Forward voltage, typical / maximum | 0.86 V / 1.1 V | 0.86 V / 1.0 V | |

Both diodes can do the job. The problem is heat, not strength, so the MOSFET is switched on in parallel while its diode conducts:

| Bus | Diodes only | MOSFETs switched on |
|---|---|---|
| 50 V | 35 W | 4 W |
| 80 V | 22 W | 1 W |

The bridge starts on the diodes and switches the MOSFETs on only above a minimum current, and off again before the current
reverses. If the processor stops, the diodes carry on.

## Gate driver: FD6288Q for all bridges

One FD6288Q each for starter, pump, separator and converter (which uses two of its three channels). Its ratings fit: 250 V, 1.5 A / 1.8 A, and
its own loss stays below 0.5 W. An earlier version of this page rejected it because it only blocks below 4.3 V. A supply
monitor solves that, and saves eleven larger chips. Four conditions:

| Condition | Why |
|---|---|
| A 12 V monitor switches all bridges off below 10 V | The driver itself lets the MOSFETs run half on between about 4.3 V and 8 V |
| Dead time from the PWM unit: start at 500 ns, reduce to about 300 ns after measuring | The driver only guarantees 100 ns. A MOSFET needs about 100 ns to switch off |
| Small gate resistor, with a diode for switching off | The 16 Ω of V6.1 made switching off slower than the dead time |
| Bootstrap diodes for 200 V (V6.1: 100 V), and short, wide connections to the MOSFETs | The switch node must not go below -4 V |

## Frequencies

All are multiples of 20 kHz, so that current is measured at quiet moments.

| Stage | PWM | Why |
|---|---|---|
| Converter | 80 kHz per phase, shifted by half a period | MOSFET loss at 80 V: 13 W at 60 kHz, 17 W at 80 kHz, 21 W at 100 kHz. At 60 kHz the peak current comes close to the limit of the inductor. It is a software setting, so 60 kHz can be tried on the test board |
| Pump, separator | 40 kHz | The old settings imply up to 2.33 kHz electrical (20000 RPM, 7 pole pairs). 20 kHz would be too coarse |
| Starter, starting | 20 kHz | Lowest switching loss at high current |
| Starter, generating | no PWM, once per electrical turn | Lowest loss |

V6.1 ran its motors at 96 kHz, which only produced heat.

## Inductors, capacitors and measurement

| Item | Choice |
|---|---|
| Inductors | 2 x Coilcraft AGP4233-223ME, 22 µH, 2.95 mΩ, 32.8 A. At 100 V and 40 A: ripple 12 A, peak 26 A. Current limit 30 A per phase |
| 100 V bus | At least 30 µF ceramic or film (effective at 100 V, rated 200 V) next to the MOSFETs, plus 2 x 220 µF, 160 V. Ripple current 10 A RMS |
| 28 V bus | At least 2000 µF low-ESR plus 100 µF ceramic, 50 V. V6.1 had about 50 µF |
| Each pump bridge | At least 20 µF ceramic plus 470 µF, 50 V, after the fuse |
| Converter current | 0.5 mΩ per phase on the 28 V side, INA241A |
| Motor currents | Low side shunts, two or three phases per motor |
| Bus divider | 100 kΩ / 2.2 kΩ, which reaches 153 V |
| Auxiliary supplies | Input rating at least 60 V. The TPSM63603 of V6.1 takes 36 V |

## Protection without software

Comparators act on the PWM fault inputs of the RT1064, which switch the outputs off without the processor. The four built-in
comparators are not enough for all of these, so two simple comparator chips are added.

| Event | Reaction |
|---|---|
| Overcurrent in a motor or converter phase | That stage off within about 1 µs |
| Reverse current in the converter while generating | Low side off, so the battery is never pumped into the 100 V bus |
| 100 V bus above 110 V | Converter off, generator shorted by the three low sides |
| 28 V bus above 36 V | Same, and main switch open |
| 12 V gate supply below 10 V | All bridges off, before the gate voltage gets too low |
| Processor stops | Watchdog reset. Pull-down resistors hold every gate off |

Shorting the generator only works if the MOSFETs can carry its short-circuit current. That must be measured first.

### Losing the battery

The converter then supplies the board alone:

1. The 2000 µF absorb the energy of the inductors. The calculated rise is about 1 V.
2. Current is only allowed towards the output, so the low side cannot discharge the bus or pump energy back.
3. The auxiliary supplies run from the 28 V bus, so gate supply and processor stay alive.
4. If the generator is not running, the 28 V bus falls and all bridges switch off cleanly.

**Acceptance test:** disconnect the battery 100 times at full load, at no load and during a start, without damage.

## ESP32-S3

- Module ESP32-S3-WROOM-1 (N16R8) with its own CAN transceiver on the ECU's CAN bus, and a serial line to the RT1064.
- It uses the same CAN messages as any other controller, so it can also be connected to a factory ECU.
- The engine never depends on it. If the ESP32 stops, the RT1064 continues or shuts down by its own rules.
- The present firmware contains a CANaerospace-style register and message table. Whether it matches the factory ECU is not confirmed.
  Its bit rate, 50 kbit/s in the code, also needs to be checked.

## Expected heat

About 35 W at 80 V and 40 A: MOSFETs 28 W, inductors 3 W plus core loss, the rest supplies and shunts. During a start at 100 A,
the starter bridge takes about 68 W for a few seconds. The MOSFETs need a heat path through the board to the aluminium housing.

## Limits to keep in mind

- **Generator power.** The board is designed for 30 A at 28 V plus pumps, about 1.2 kW from the generator. If the generator
  cannot deliver that, its voltage falls, and the converter must then reduce the current by itself.
- **Starting.** At 80 V for 60000 RPM, the starter produces 19 V at 14000 RPM. That is within reach of a 28 V battery.
- **One processor for everything** means that a firmware fault stops the pumps too. The protection above keeps it from burning the
  board, not the engine from stopping.

## Still to be measured on the parts at hand

| Part | Measure |
|---|---|
| Starter | Resistance between two wires, voltage and frequency between two wires at a known speed, inductance |
| Pump, separator | The same, plus current at working pressure |
| Igniter, valves | Voltage and current |

## Sources

- MOSFETs: [IPT025N15NM6](https://www.infineon.com/ja/part/IPT025N15NM6), [IPT034N15NM6](https://www.infineon.com/assets/row/public/documents/24/49/infineon-ipt034n15nm6-datasheet-cn.pdf),
  [IPB038N15NM6](https://www.infineon.com/assets/row/public/documents/24/49/infineon-ipb038n15nm6-datasheet-cn.pdf), [NTBLS4D0N15MC](https://www.onsemi.com/products/discrete-power-modules/mosfets/low-medium-voltage-mosfets/ntbls4d0n15mc),
  [MCTL4D0N15YH](https://www.digikey.ca/en/products/detail/mcc-micro-commercial-components/MCTL4D0N15YH-TP/25994244)
- [AGP4233](https://www.coilcraft.com/pdfs/agp4233.pdf), [INA241A](https://www.ti.com/lit/gpn/ina241a), [FD6288](https://shop.mev-elektronik.com/wp-content/uploads/FD6288.pdf)
