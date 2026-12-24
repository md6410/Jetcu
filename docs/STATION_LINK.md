# Messages between ECU and web station

Version 1. Used on the serial line between RT1064 and ESP32-S3 (921600 bit/s, 8N1), in the WebSocket of the page, and in the
browser demo. Written in `firmware/app/ecu_link.c`, read in `station/src/link.js`.

**Frame:** `A5 5A`, type u8, sequence u8, length u16, data (up to 512 bytes), CRC-16-CCITT over type to data. Least significant
byte first everywhere. Texts end with 0. Damaged frames are dropped; the page asks again.

**If the serial line fails,** the same bytes travel in CAN messages of up to 8 bytes with extended identifiers: `1FFFFFF1` to the
ECU, `1FFFFFF0` to the station. These are the least important ones on the bus. The ESP32 joins the bus only in this case, and
only with the speed that the ECU told it before (50, 100, 125, 250, 500, 800 or 1000 kbit/s). At the 50 kbit/s of the TJ100 this
is slow: two pictures per second, and about ten seconds until the page has read all settings.

## ECU to station

| Type | Name | Data |
|---|---|---|
| 1 | HELLO | version u8, settings u16, signals u16, name |
| 2 | PARAM | index u16, type u8, flags u8, value, standard, min, max f32, key, unit, choices with `\|` |
| 3 | VALUE | index u16, result u8 (0 taken, 1 unknown, 2 out of range, 3 locked), value now f32 |
| 4 | SIGNAL | index u16, decimals u8, key, unit |
| 5 | TELEMETRY | time ms u32, faults u64, every signal f32 |
| 6 | TEXT | level u8, text |
| 7 | MAP | vibration: top rpm f32, columns u8, bands u8, map u16 each, healthy map u16 each (0: none, else 1 + mm/s x 100), bands low, high, peak f32 |
| 8 | TUNE | kind, state, which, progress % u8, text, 5 results f32, points u8 {rpm f32, fuel u16 / 60000, EGT u16, vibration u16 / 100}, bands u8 {low, high f32} |
| 9 | PROTOCOL | offset u16, total u16, part of a [description](../firmware/lib/comm/proto.md) |
| 10 | ACK | what u8, result u8 (0 good, 1 refused, 2 next part), text |
| 11 | SCOPE | rpm f32, 80 x 3 acceleration i16, g x 2047, 8 kHz |
| 12 | EVENTS | number of the first u32, {second u32, code i16: fault, -10 - phase, or -1 power on} |
| 13 | STATE | flags u8 (1 not saved, 2 healthy map stored, 4 own protocol, 8 learning, bits 4-5 motor with an error, 64 engine is not off), error text, speed of the CAN bus kbit/s u16 (0: off) |
| 14 | MONITOR | time ms u32, {bus u8 (1 serial, 2 sent, 4 extended), identifier u32, length u8, data} |
| 15 | UPDATE | state u8 (0 nothing, 1 file is coming, 2 complete and good, 3 being installed), flags u8 (1 possible, 2 this program is on trial, 4 there is a program before), result of the last update u8 (0 none, 1 done, 2 the old one came back, 3 failed), bytes received u32, size u32; after a change also version, version before, error text |

## Station to ECU

| Type | Name | Data |
|---|---|---|
| 81 | HELLO | - |
| 82 | PARAMS | from u16, count u16 |
| 83 | SET | index u16, value f32 |
| 84 | SIGNALS | - |
| 85 | RATE | ms between telemetry u16 |
| 86 | CONTROL | command u8 (0 none, 1 stop, 2 start, 3 cool, 4 crank), throttle 0..1 f32 |
| 87 | SAVE | - |
| 88 | ACTION | action u8, value f32, extra f32: 1 defaults, 2 preset, 3 tune, 4 end of tuning, 5 accept, 6 test one part (see below), 7 store as healthy, 8 clear map, 9 learn, 10 clear fuel counter |
| 89 | GET | 1 map, 2 scope, 3 own protocol, 4 Swiwin, 5 Jetcu CAN, 6 monitor for 10 s, 7 state of the update (type 15) |
| 8A | PROTOCOL | offset u16, total u16, part |
| 8B | UPDATE | what u8: 1 begin {size u32}, 2 data {offset u32, up to 507 bytes}, 3 install, 4 cancel, 5 back to the program before |

Types are hexadecimal here. CONTROL is sent five times per second. Without it for `command.timeout_s` the engine goes to idle.

ACTION 6, value: 0 end, 1 igniter, 2 fuel valve (3 s each), 3 pump, 4 separator (10 s, extra = speed 0..1), 5 converter 100 V to 28 V (one hour), 6 battery to
the 100 V side, 7, 8, 9 gates of starter, pump, separator (60 s each). Only with the engine off; it ends one second after the last message of the station. 5 to 9 are
for a new board, see [`BENCH_TEST.md`](BENCH_TEST.md).

The signal `IO_TRIP` shows which hardware limits are active, held for one second: 1 starter, 2 pump, 4 separator, 8 converter, 16 converter reverse current,
32 gate supply 12 V, 64 voltage of the 100 V or 28 V side.

## A new program for the ECU

The page sends the file `jetcu_v7.ecu` in pieces of 480 bytes, four at a time. The ECU answers every piece with the number of bytes that it has in a row, and
ignores a piece that does not fit there. The page then goes on from that number; without any answer for 2.5 s it asks again. When all is there, the ECU checks the
file: right kind, right board, right place, check value. After "install" it writes the program into its flash and restarts. The time in TELEMETRY then begins
again, and every page reads the settings again, because a new program may have other ones.

Only with the engine off and still and no test running. A start of the engine ends the transfer. While the new program is on trial there is no start and
no other update. How the program is changed and how the old one comes back: [`firmware/lib/README.md`](../firmware/lib/README.md#updates).

## Rules of the ESP32

- STOP passes from every page, always.
- One page has control. Only its START, throttle and settings pass. Another page can take control with the button, which
  does not move the throttle. If the page with control disappears, nobody takes over by itself and the engine goes to idle.
- With the factory Wi-Fi password only looking and STOP work.
- Pages from other addresses are refused.
- Up to four pages. A fifth one is told so.
- Over CAN the ECU sends whole messages only, values at most twice per second. Long lists wait until three quarters of its queue are free.
- The station does not restart while the engine runs: no update and no new Wi-Fi settings then. The ECU says in STATE
  whether the engine is off. If the ECU is silent, a restart is allowed.
- Nothing may hold up CONTROL. Several messages go out in one piece. A page that takes nothing is left out after 0.3 s and
  closed after 3 s; the page itself and updates are sent by tasks of their own. A request that stops in the middle
  is given up after 0.25 s, with the engine off after 1.5 s.

Text messages in the WebSocket: `take` from a page asks for control. `{"control":true,"locked":false}` to a page: whether it has
control, and whether the factory password is still in use. `{"full":true}`: four pages are open already.

Besides the page (`/`) and the WebSocket (`/ws`):

| Address | What |
|---|---|
| `GET /api/info` | Name and channel, version, way to the ECU, open pages, temperature of the chip, time since the start and its reason |
| `POST /api/wifi` | `{"ssid", "pass", "channel", "off_min"}`, then a restart. Empty `pass`: as before |
| `POST /api/update` | The file `jetcu_station.bin` as it is, then a restart. Refused with the factory password |

Errors come as status 400, 403, 409 or 503 with one sentence.
