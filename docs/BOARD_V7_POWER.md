# Board V7: hardware selection

**A selection on paper, not a tested design.** Losses and currents are calculated, not simulated or measured. MOSFET, inductor,
gate driver and amplifier data was read in the datasheets. The pin assignment of the RT1064 is the next step and can still
change details.

## Requirements from the owner

- Generator: up to 80 V in normal use, 100 V must be allowed at the input.
- Output: 28 V at 30 A, plus the consumption of the pumps. Starting from a 28 V battery.
- One i.MX RT1064 controls everything: starter, pump, separator, converter. No motor or converter controller chips.
- FOC for the pumps and, if possible, the starter. As little heat as possible.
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
  start path. The high sides need a very short pause about every 0.5 ms to recharge their gate supply.
- **Main switch:** two MOSFETs back to back. If a converter high side fails as a short, this switch keeps 80 V away from the
  aircraft.

What stays outside the processor is only what a processor cannot do: gate drivers, current amplifiers, comparators and power
supplies. None of them holds a program or makes a control decision.

## MOSFETs

| Place | Part | Number | Why |
|---|---|---|---|
| Starter bridge | IPT025N15NM6, 150 V, 2.5 mΩ | 6 | Lowest conduction loss, which counts during the start |
| Converter | IPT034N15NM6, 150 V, 3.4 mΩ | 4 | Lowest total loss, because its charges are smaller |
| Pump, separator | BSC016N06NS, 60 V, 1.6 mΩ | 12 | 60 V instead of 40 V at about the same heat |
| Main switch | ISC007N06NM6, 60 V, 0.75 mΩ | 2 | About 2 W at 35 A |

**150 V or 200 V?** An earlier version of this page chose 200 V for a permanent 100 V. With 80 V in normal use, 150 V parts
are the better choice and stay cooler. The condition is that the bus is limited to 110 V in hardware and the layout keeps
ringing below about 30 V. This has to be measured on the converter test board.

Estimated converter loss, MOSFETs of both phases, 35 A output, 80 kHz:

| Part | 50 V bus | 80 V bus | 100 V bus |
|---|---|---|---|
| **IPT034N15NM6** | 8 W | **11 W** | 13 W |
| IPT025N15NM6 | 9 W | 13 W | 16 W |
| IPB044N15N5 (V6.1) | 8 W | 12 W | 14 W |
| IPT067N20NM6, 200 V | 11 W | 14 W | 17 W |

The old IPB044N15N5 was not a bad part. It failed because of the circuit and the firmware.

## The body diode as three-phase rectifier

| | IPB044N15N5 (V6.1) | IPT025N15NM6 (V7) | Needed at 1 kW |
|---|---|---|---|
| Continuous diode current, case at 25 °C | 174 A | 263 A | 13 A at 80 V, 21 A at 50 V |
| Forward voltage, typical / maximum | 0.86 V / 1.1 V | 0.86 V / 1.0 V | |

Both diodes can do the job. The problem is heat, not strength, so the MOSFET is switched on in parallel while its diode conducts:

| Bus | Diodes only | MOSFETs switched on |
|---|---|---|
| 50 V | 31 W | 3 W |
| 80 V | 19 W | 1 W |

The bridge starts on the diodes and switches the MOSFETs on only above a minimum current, and off again before the current
reverses. If the processor stops, the diodes carry on.

## Frequencies

All are multiples of 20 kHz, so that current is measured at quiet moments.

| Stage | PWM | Why |
|---|---|---|
| Converter | 80 kHz per phase, shifted by half a period | MOSFET loss at 80 V: 9 W at 60 kHz, 11 W at 80 kHz, 13 W at 100 kHz, 18 W at 150 kHz. Below 80 kHz the ripple current gets too large for the inductor |
| Pump, separator | 40 kHz | The old settings imply up to 2.33 kHz electrical (20000 RPM, 7 pole pairs). 20 kHz would be too coarse |
| Starter, starting | 20 kHz | Lowest switching loss at high current |
| Starter, generating | no PWM, once per electrical turn | Lowest loss |

V6.1 ran its motors at 96 kHz, which only produced heat.

## Inductors, capacitors and measurement

| Item | Choice |
|---|---|
| Inductors | 2 x Coilcraft AGP4233-223ME, 22 µH, 2.95 mΩ, 32.8 A. At 80 V and 35 A: ripple 10 A, peak 23 A. Current limit 30 A per phase |
| 100 V bus | At least 30 µF ceramic or film (effective at 100 V, rated 200 V) next to the MOSFETs, plus 2 x 220 µF, 160 V. Ripple current 8 A RMS |
| 28 V bus | At least 2000 µF low-ESR plus 100 µF ceramic, 50 V. V6.1 had about 50 µF |
| Each pump bridge | At least 20 µF ceramic plus 470 µF, 50 V, after the fuse |
| Converter current | 0.5 mΩ per phase on the 28 V side, INA241A |
| Motor currents | Low side shunts, two or three phases per motor |
| Bus divider | 100 kΩ / 2.2 kΩ, which reaches 153 V |
| Gate driver | UCC21540 for all 11 half bridges. It blocks below about 8 V gate supply and sets the dead time with a resistor |
| Auxiliary supplies | Input rating at least 60 V. The TPSM63603 of V6.1 takes 36 V |

The FD6288Q is dropped. It only blocks below 4.3 V, while the MOSFETs need more than 6 V to be fully on. In
between they conduct halfway and burn.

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

About 25 W at 80 V and 35 A: converter MOSFETs 11 W, inductors 2 W plus core loss, rectifier 1 W, both pump bridges about 5 W at
10 A, main switch 2 W, the rest supplies and shunts. During a start at 100 A, the starter bridge alone takes about 65 W
for a few seconds. The MOSFETs need a heat path through the board to the aluminium housing.

## Limits to keep in mind

- **Generator power.** 30 A at 28 V plus pumps is about 1 kW. PBS lists 650 W for the TJ100. The hardware can deliver 30 A,
  but the firmware has to limit the current to what the generator gives.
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
  [BSC016N06NS](https://www.infineon.com/assets/row/public/documents/24/49/infineon-bsc016n06ns-datasheet-cn.pdf), [ISC007N06NM6](https://www.infineon.com/assets/row/public/documents/24/49/infineon-isc007n06nm6-datasheet-en.pdf)
- [AGP4233](https://www.coilcraft.com/pdfs/agp4233.pdf), [UCC21540](https://www.ti.com/lit/gpn/ucc21540), [INA241A](https://www.ti.com/lit/gpn/ina241a), [FD6288](https://shop.mev-elektronik.com/wp-content/uploads/FD6288.pdf)
- [TJ100, PBS](https://pbs.cz:443/getmedia/3bf0621d-4146-4c90-b8d0-08a875fe6380/PBS_Turbojet-engine_TJ100_EN.pdf.aspx?ext=.pdf)
