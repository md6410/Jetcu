# Bench test of board V7

From the empty board to the engine, in steps. Each step only adds one new risk, and each ends with a clear **go** or **stop**.
A MOSFET that burns in step 6 costs one MOSFET. The same mistake in step 11 costs the board.

> Nothing in this plan has been done on a real board yet. The expected numbers come from the schematic, the data sheets and the
> simulations. If a measurement does not fit, do not go on and do not "try once more": find out why first.

## Rules for the whole plan

- **Supply with current limit, never the battery,** until step 9. A battery delivers hundreds of amps into a mistake.
- **100 V side:** after switching off, wait 2 minutes and measure at `TP705` before touching anything.
- Goggles, fire extinguisher, a switch that cuts the supply within reach. Never alone from step 9 on.
- Probe at a high side gate or at a shunt: only a differential probe. The ground clip of a normal probe is connected to earth and shorts the board.
- Change one thing at a time and write down the measured number. The empty column is for that.
- Damaged or repaired board: start again at step 1.

**Needed:** supply 0 to 30 V / 5 A, second supply up to 80 V (two in series are fine if both are floating) / 5 A, multimeter, oscilloscope with two
channels, better four, current probe or a clean 1 mΩ shunt, load resistor 10 Ω and 1 Ω for 28 V (780 W at full load, wire heater in a bucket of water works),
SWD programmer, 28 V lead-acid battery with a 40 A fuse, a small brushless motor (about 100 to 500 KV), a drill, a thermal camera or thermometer.

**In the station:** page Set-up, last step "A new board on the bench". It has the seven trip lamps, both voltages, the converter current, and the buttons for
the gates and the converter. A test ends with a second press, with STOP, when the page is closed, and by its time.

| Button | Does | At most |
|---|---|---|
| Gates: starter, pump, separator | All three phases of one bridge half high, half low. No voltage between the phases, so no current in a motor | 60 s |
| 100 V to 28 V | Converter down, with `power.out_i_max` as current limit. Works between `power.gen_min_v` and `power.gen_trip_v` | 1 hour |
| Battery to the 100 V side | Converter passes the battery on to the starter side, without the starter | 60 s |

## Step 0: What can be done today, without the board

| Measure | How | Value |
|---|---|---|
| Starter, pump, separator: resistance between two wires | 1 A from a supply, measure the voltage at the motor | |
| The same motors: voltage and frequency at a known speed | Turn with a drill, oscilloscope between two wires. Gives KV and pole pairs | |
| Pump and separator: current at working pressure | With their old controller | |
| Generator: voltage without load at top speed | **Must stay below 160 V**, the rating of the capacitors | |
| Generator: current with all three wires shorted | At several speeds, up to where it no longer rises | |
| Igniter and valves: voltage and current | Supply 28 V | |
| ESP32-S3 development board with 16 MB flash (N16) | Load `station/esp32`: Wi-Fi appears, page opens, change the password, range, update over Wi-Fi, GPIO0 to ground for 5 s. The LED needs a normal LED at GPIO48, the coloured one of the board stays dark | |

## Step 1: Without voltage

Inspect with a microscope: MOSFETs, drivers, polarity of the electrolytic capacitors and TVS. Then the multimeter, black on `TP701`:

| Point | Expected | Stop if | Value |
|---|---|---|---|
| `TP706` +12V, `TP707` +5V, `TP708` +3V3, `TP709` +3V3A, `TP710` +1V1 | Rises while the capacitors charge | Below 20 Ω and staying there | |
| `TP704` V28, `TP705` VBUS, `J101`, `TP703` VAUX | Rises to several kΩ | Below 1 kΩ | |
| Each motor terminal to ground and to its supply | A diode one way, kΩ the other | A short | |
| Gate to source of every power MOSFET | Several kΩ | Below 1 kΩ | |

**Fuses F401–F403 and F501–F503 stay out until step 6.**

## Step 2: Only the small supplies

Supply at `J101` (+) and `J102` (−): **13 V, limit 0.3 A**. At 13 V the small supplies work, but the program does not close the main switch or switch the 12 V of the gates on.
Do not feed 3.3 V into the board from outside: the always-on part of the processor gets its supply out of the 5 V, and would be missing.

| Do | Expected | Stop if | Value |
|---|---|---|---|
| Current, processor still empty | Below 0.1 A | At the limit | |
| `TP703` VAUX | About 0.5 V below the supply | | |
| `TP707` +5V | 4.83 to 5.21 V | Outside | |
| `TP711`, `TP708` | 3.21 to 3.44 V at `TP708`, about 3.3 V at `TP711` | Outside | |
| `TP710` | About 1.1 V | | |
| `TP706` +12V | 0 V | Anything else | |
| Load `firmware/board/v7/build/jetcu_v7.hex` at `J801` (loader and program). With Keil: target `Loader`, then `Jetcu V7` | The programmer finds the RT1064 | | |
| LED RUN `D704` | A short flash once a second: alive, start not possible | Dark | |

## Step 3: Processor and ESP32

Same supply and limit. Without the engine sensors bridge `TC_P` and `TC_N` (`J1001` 1 and 2) with a piece of wire: the board then shows its own temperature
as exhaust temperature. A 100 Ω resistor in place of the PT100 (between `RTD_P` and `RTD_N`, `JP1001` closed) shows 0 °C.

| Do | Expected | Value |
|---|---|---|
| Phone to Wi-Fi `Jetcu-xxxx`, password `jetcu-setup`, page `http://192.168.4.1` | Page opens, ECU connected | |
| Change the password on the Station page | Buttons are unlocked | |
| Station page, "Update of the ECU": send `jetcu_v7.ecu`, built again so that it has another version | "Being installed", then the new version, after 10 s "Done". The page stays connected | |
| Send it once more and take the supply away while it is being installed | It comes up again after the supply is back, with one of the two versions | |
| "Back to the program before" | The version before | |
| Set-up, "Check the sensors" | Exhaust and inlet temperature, air pressure and vibration plausible | |
| Pull the wire bridge out | "Exhaust temperature" becomes a fault, no wrong number | |

At 13 V the station also reports "battery voltage too low", missing supplies, and the lamp "12 V gate supply". That is right.

**Go** if all sensors work and only these texts are left.

## Step 4: 28 V, small current

Now 16 V, limit **0.3 A**. The program charges the capacitors through resistors, closes the main switch
and then switches the 12 V on. It needs more than about 14.6 V. Below 18 V the texts about fuses and missing voltage appear wrongly.

| Measure | Expected | Stop if | Value |
|---|---|---|---|
| `TP704` V28 while switching on, oscilloscope | Rises in less than 2 s, then a small step when the main switch closes | Large step | |
| `TP706` +12V | 11.5 to 12.5 V, only after V28 is there | Outside, or before | |
| `TP705` VBUS | About 0.5 V below V28, through the diodes of the MOSFETs | 0 V | |
| Current when everything has settled | Below 0.3 A | Higher, or something gets warm | |
| Trip lamps in the station | All good | | |

Then the same with 28 V, limit 1 A. Now measure the supply with a good multimeter and correct `sensor.battery_gain` and `sensor.generator_gain`: before
that the reading may be up to 6 % wrong.

Last: turn the supply up slowly from 28 V to 30 V, not higher (the protection may work from 30.7 V on). Nothing may switch off.
Turn it down slowly: the main switch opens between 14.4 and 10 V, and the 12 V go off.

## Step 5: Every protection, before there is energy

This is the most important step. If one line does not work, every later step is a gamble. Supply 28 V, limit 0.3 A.

**a) From trip line to lamp.** Pull each point to ground for a moment through 100 Ω:

| Point | Lamp | OK |
|---|---|---|
| `TP713` | Starter current | |
| `TP714` | Pump current | |
| `TP715` | Separator current | |
| `TP716` | Converter current | |
| `TP717` | Converter reverse current | |
| `TP718` | 100 V or 28 V too high | |
| `TP719` | 12 V gate supply | |

**b) From comparator to lamp.** Move the limit instead of the current. Hold the resistor over the part named:

| Resistor | Over | Lamp | OK |
|---|---|---|---|
| 100 Ω | `R609` | Starter current | |
| 100 Ω | `R611` | Pump and separator current together | |
| 100 Ω | `R613` | Converter current | |
| 1 kΩ | `R614` | Converter reverse current | |
| 10 kΩ | `R617` | Voltage too high: limit is then about 25.6 V, so the lamp is on at 28 V and off at 24 V | |

**Supply sensors (motor wire to ground).** Measure the limit at pin 9 of the sensor: starter 1.24 to 1.39 V, pump and separator 0.55 to 0.63 V. Pin 7 is high (3.3 V) without current.
The real test needs a current pulse of 70 A or more. Do it only after step 8, with one spare bridge, 28 V and 1 m of cable to ground.

**c) From trip to gate.** During the gate test of step 6 repeat one pull per bridge and look at the gate: all off within microseconds, and it stays off.
The station says for example "pump off: hardware trip".

**For the first turns of real motors leave the limits low.** Solder these on top, and remove them at the step named:

| Resistor | Over | Limit is then about | Remove in |
|---|---|---|---|
| 2.0 kΩ | `R611` | 10 A pump, separator | Step 8 |
| 2.0 kΩ | `R609` | 20 A starter | Step 11 |
| 15 kΩ | `R613` | 10 A per converter phase | Step 9, after the first loads |

**Go** only if all 12 lines work.

## Step 6: Gates

Supply 16 V, limit 0.3 A. Fuses of pump and separator still out. Nothing at the motor terminals. Press the gate buttons one after the other.

| Measure, for each of the nine half bridges | Expected | Stop if | Value |
|---|---|---|---|
| Low side gate to its source | 11 to 12.5 V, half of the time. 20 kHz starter, 40 kHz pump and separator | Below 10 V | |
| High side gate to phase, differential probe. At pump and separator the phases stay at ground while the fuses are out, there a normal probe is enough | 10 to 12 V, half of the time | Below 9 V | |
| Between one off and the other on, measured at the gates at 2 V | 0.2 to 0.6 µs, never both on | Below 0.1 µs | |
| Reset (`TP712`) held to ground | All gates 0 V | Any gate high | |
| Current of the supply | Hardly more than before | Rises by more than 0.1 A | |

Then fit the fuses, 16 V, repeat. The phase terminals now show clean rectangles.

- **Ringing:** measure at the low side MOSFET with a very short ground spring, not the ground clip. Accept up to 40 V at pump and separator (28 V supply), up to 150 V at starter and converter
  (at 100 V). More: a larger gate resistor for switching on (10 Ω to 15 Ω), then more damping (4.7 Ω, 2.2 nF are fitted).
- Repeat at 28 V, limit 1 A.

**Go** if dead time is there in all nine half bridges and no MOSFET gets warm.

## Step 7: A small motor

At the pump terminals `J401`–`J403`, without anything on its shaft. Supply 28 V, limit 2 A. Limits of step 5 still low.
Set `pump.pole_pairs`, `pump.i_max` 3 A, `pump.i_start` 2 A, `pump.i_brake` 0, `pump.ident_i` 2 A, `pump.i_trip` 8 A.

1. "Identify the motors", pump. Resistance and inductance have to agree with your own measurement of step 0 within 20 %.
2. "Test every part", pump at 10 %, then 30, 60, 100 %. The current has to look like a sine. Listen: a rough sound is a wrong value.
3. Hold the shaft with a cloth: the current stays below `pump.i_max`, then it stops with a text and tries again.
4. Pull one motor wire while it is off, start again: "pump off: phase open".
5. The hardware limit with real current: `pump.i_max` and `pump.i_start` 15 A, `pump.i_trip` 25 A, supply limit 5 A, start once. At about 10 A the comparator has to switch off: "pump off: hardware trip". Then the old values again.
6. The same motor at the separator terminals, and once at the starter terminals.
7. **ESC:** change the 0 Ω resistors of one bridge, set `mode` to ESC, repeat 1 to 3. Pump: `R454`, `R459`, `R464` in place of `R453`, `R458`, `R463`. Separator: `R554`, `R559`, `R564` in place of `R553`, `R558`, `R563`.

## Step 8: Pump, separator, valve, igniter

Remove the 2.0 kΩ from `R611`. Supply 28 V, limit first 3 A, then 5 A. The buttons need the thermocouple or the wire bridge. **No fuel near the igniter:** pump with fuel from can to can, outdoors, igniter on another day or far away.

| Do | Expected | Value |
|---|---|---|
| Enter pole pairs and currents, identify the real pump and separator | Fits to step 0 | |
| Pump from 10 to 100 %, 10 s each, from can to can | Quantity rises evenly. Write it down for `pump.curve_…` | |
| Pump against its working pressure | Current below `pump.i_max`, no trip | |
| Fuel valve | Clicks, holds 3 s. Closes when the supply is pulled | |
| Igniter | Spark or glow for 3 s. Radio and page keep working | |

## Step 9: Converter

The place where V6.1 burned. Supply A at `J101`: 28 V, 2 A. Supply B is the "generator": at the VBUS terminal, or soldered to the 220 µF capacitors `C243`/`C244` (`TP705` is only for measuring).
Put a diode (200 V, 10 A) in the + line of supply B, so nothing flows back into it.

**9.1 Battery to the 100 V side.** Supply A only, B disconnected. Button "Battery to the 100 V side": VBUS follows V28 within a few tenths of a volt. High side gates of the converter: 10 to 12 V.

**9.2 First current.** `power.rectifier` 0, `power.out_i_max` 2 A, the 15 kΩ over `R613` in place. The battery with a 10 A fuse in place of supply A. Supply B 45 V, limit 2 A. Button "100 V to 28 V".

| Measure | Expected | Stop if | Value |
|---|---|---|---|
| Current into the battery | 2 A | More than 3 A | |
| Current of both inductors | The same in both phases, triangle | One phase carries everything | |
| Switching node, short ground spring | Clean, at most 1.5 times VBUS | More: damping | |
| Heat after 5 minutes | Below 40 °C | One part much hotter than its twin | |

**9.3 More voltage.** 45, 60, 80 V. Stay at 2 A, look at the switching node at every voltage.

**9.4 More current.** Remove the 15 kΩ. 5, 10, 15, 20, 25 A output at 60 V or more, ten minutes each. Supply B needs about a third to a half of the output current. Heat of the whole board:
about 13 W at 15 A, 21 W at 25 A output. Reduce or cool above 95 °C at the MOSFETs.
If your supply cannot do that much, go as far as it can and do the rest in step 10.

**9.5 The battery is disconnected.** This is what killed the low side of V6.1. Load resistor at 28 V in parallel to the battery, oscilloscope on V28 and VBUS, single shot.

| Load | Expected | Times | OK |
|---|---|---|---|
| 1 A | V28 stays between 24 and 33 V | 10 | |
| 10 A | The same | 10 | |
| 25 A | The same | 10 | |
| Nothing | The same | 10 | |
| Load removed at 25 A, battery already gone | V28 below 36 V, converter pauses and comes back | 10 | |

**Go** after all 50 without one failure. Then repeat later, together with step 11, until there are 100.

**9.6 Endurance.** One hour at the highest current that you need, in the housing.

## Step 10: Generator, turned by a motor

The generator at `J301`–`J303`, turned by a drill or another motor. Battery with 40 A fuse. Supply B gone.

1. Slowly, up to 40 V, converter off. Reading and multimeter agree.
2. Button "100 V to 28 V", `power.out_i_max` 2 A, then more. If the generator cannot deliver it, the current gets less by itself. It must not stall and start again and again.
3. `power.rectifier` 1. From about 6 A generator current on, the starter bridge gets cooler. Phase current and voltage without spikes.
4. Battery disconnected at every current.
5. **Too much voltage:** set `power.gen_idle_max_v` 42 V and `power.gen_trip_v` 45 V for this test and turn faster: above 45 V the converter has to switch off, and come back below. Back to the old values afterwards.
   The last protection (above 105 V the starter's low sides short the generator) can only be tried if your drive reaches this speed. The drive then gets a hard brake: leave it loose enough to slip.

## Step 11: Starter

On the engine or a flywheel. **No fuel in the line, valve plug pulled.** Battery with 40 A fuse. `engine.confirmed` stays off.
The engine needs its thermocouple, or the wire bridge.

1. `starter.i_max` 10 A, `stop.crank_rpm` 2000, `stop.crank_s` 5. "Identify the motors", starter: the rotor turns.
2. "Crank without fuel". Does it turn the right way? If not: `starter.reverse`.
3. Speed in the station against an optical tachometer. Correct `starter.pole_pairs`, not the speed.
4. Remove the 2.0 kΩ from `R609`. 20, 30, 40 A, `stop.crank_rpm` in steps up to your start speed. 5 s each, one minute pause. V28 must stay above 18 V.
5. STOP during the crank. Battery disconnected during the crank: everything stops, nothing burns.
6. Ten cranks in a row, then the temperature of the starter MOSFETs.

## Step 12: Engine

Only with everything above passed. On a stand, outdoors, nobody in the plane of the turbine, manual fuel shut-off in one hand, extinguisher in the other person's.

1. Enter every limit from the engine manual. The values of the preset are examples. Then `engine.confirmed`.
2. Simulated errors with the engine cold and no fuel: thermocouple pulled, page closed, RC signal gone. Each must end in a stop.
3. Start with the manual valve closed: ignition, crank, and then the ECU has to give up by itself because there is no flame.
4. First start. Stop after one minute at idle. Look at the record of speed, temperature, both voltages.
5. Idle for five minutes, then the converter, then the automatic survey in the station.
6. Battery disconnected at idle, once, with the hand on the manual valve.

## If something does not fit

| What you see | Look at |
|---|---|
| Lamp "12 V gate supply" stays on | `TP706`, then `GATE_12V_EN` |
| "the 28 V bus does not charge" | Short on V28, or something draws current from it |
| "start refused: the power is not on yet" | Supply below about 14.6 V |
| Trip at the first PWM pulse, without load | Ringing at the shunt: four-wire lines, 1 nF at the processor. Do not raise the limit |
| Motor shakes but does not turn | Pole pairs, one phase open, `i_start` too small |
| FOC does not start, text about fitted resistors | 0 Ω resistors and `mode` do not agree |
| One MOSFET hot without load | Dead time, gate voltage, damaged gate |

Write down every number and put the filled plan into the repository. The next board is then compared with this one, not with a calculation.
