# Web station

One page that shows the engine in 3D, controls it, and sets up everything, in Persian and English. It is served by the
ESP32-S3 of board V7 and needs no internet. The page is about 300 KB.

| Page | What it does |
|---|---|
| Engine | 3D cutaway with turning blades, flame, air and temperatures; start, throttle, stop, all values |
| Charts | Up to 10 minutes of any value, recording to a file |
| Vibration | Map over speed, speeds to avoid, comparison with the healthy engine, spectrum |
| Set-up | Ten steps from the preset to the healthy map, with the automatic runs, and one for the [bench test](../docs/BENCH_TEST.md) of a new board |
| Settings | All 272 settings with explanations, curves to drag, import and export |
| Protocols | Choice for CAN and serial, editor for own protocols, what is on the wires now |
| Events, Station | Faults and changes with time; Wi-Fi name, password and channel, update and state of the ESP32 |

In the picture only exhaust and air temperature are measured, the temperatures of the parts are estimates. The blades turn
slower than in reality, shaking is exaggerated, thrust is calculated from the speed.

## Build

```bash
npm ci
npm run build
npm test
```

Needs Node 22, clang with `wasm-ld`, and Playwright with Chromium for the tests. `dist/demo.html` opens in any browser: it contains the ECU
program with a simulated engine. `dist/station.html.gz` goes into the ESP32.

## ESP32-S3

In `esp32/`, for ESP-IDF 5.3, after the page is built:

```bash
idf.py set-target esp32s3
idf.py build flash
```

The first time over the USB socket of the board. Later the file `esp32/build/jetcu_station.bin` can be sent from the Station page, with the
engine off. The new program goes to the other half of the flash. If it does not start, the old one comes back by itself.

It opens a Wi-Fi network `Jetcu-xxxx` with the password `jetcu-setup`; the page is at `http://192.168.4.1`. If the phone asks
because there is no internet: stay connected. Commands and settings stay locked until the password is changed on the Station page.

**The program of the ECU itself** goes the same way: file `firmware/board/v7/build/jetcu_v7.ecu`, on the Station page under "Update of the ECU". See
[`firmware/board/v7/README.md`](../firmware/board/v7/README.md#new-program-over-wi-fi).

**Password forgotten:** connect the USB socket to a computer, open the serial port in any terminal program and type `forget`. Or connect
`ESP_BOOT` to ground for five seconds while the board is on, not during power-up.

| LED of the ESP32 | Meaning |
|---|---|
| Short flash every 2 s | The ECU does not answer |
| 1 s on, 1 s off | The ECU answers, no page is open |
| Nearly always on | Pages are open, none has control |
| On | A page has control |
| Fast | Update or restart |

| File in `esp32/main/` | What it does |
|---|---|
| `bridge.c` | The rules: who may do what. No ESP32 code, tested on the PC |
| `lines.c` | Serial line to the ECU, CAN if that one fails |
| `web.c` | Web server and WebSocket |
| `update.c` | New program over the network |
| `store.c`, `network.c` | Settings in the flash, Wi-Fi |
| `main.c` | Start, LED, console, restart if something hangs |

The rules and addresses are described in [`docs/STATION_LINK.md`](../docs/STATION_LINK.md).

**The program has not run on a real ESP32 yet.** It runs in Espressif's emulator, wired to the real ECU program with the simulated engine:

```bash
QEMU=/path/qemu-system-xtensa ../tests/run_esp32_tests.sh
```

Tried there: the page in a browser, new password, start, two phones, a phone that disappears with the control, slow and dead phones,
a broken serial line with the change to CAN and back, damaged and wrong updates, power off, and a new program that does not start. Not tried, because
the emulator does not have it: Wi-Fi itself, the thermometer, the LED, the BOOT pin and the USB socket.

## Third-party parts in the page

[three.js](https://threejs.org) (MIT) and the font [Vazirmatn](https://github.com/rastikerdar/vazirmatn) (SIL Open Font License 1.1).
