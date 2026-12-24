#!/usr/bin/env bash
# Builds the station program for the ESP32-S3, and tries it in Espressif's emulator together with
# the ECU program and the simulated engine, over the serial line, the CAN bus and the network.
# Needs ESP-IDF 5.3 (run its export.sh first), Espressif's QEMU 9.2 for xtensa, a C compiler and
# what run_station_tests.sh needs: QEMU=/path/qemu-system-xtensa tests/run_esp32_tests.sh [folder for pictures]
set -euo pipefail
cd "$(dirname "$0")/.."
top=$PWD out=${1:-}
[ -n "${IDF_PATH:-}" ] || { echo "ESP-IDF is needed: . /path/esp-idf/export.sh"; exit 1; }
qemu=${QEMU:-$(command -v qemu-system-xtensa || true)}
[ -x "$qemu" ] || { echo "Espressif's QEMU is needed: QEMU=/path/qemu-system-xtensa $0"; exit 1; }
build=${ESP_BUILD:-$top/station/esp32/build} src=$top/station/esp32 py=${PYTHON:-python}
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$build"

(cd station && npm run build >"$work/page" 2>&1) || { cat "$work/page"; exit 1; }
sh station/demo/build.sh "$work/ecu.wasm" -DCAN_FOR_TESTS

make_one() {     # name, settings
	# new settings only count in a new folder
	for f in ${2//;/ }; do [ ! -f "$build/$1/sdkconfig" ] || [ ! "$f" -nt "$build/$1/sdkconfig" ] || rm -rf "${build:?}/$1"; done
	[ -f "$build/$1/build.ninja" ] || cmake -G Ninja -S "$src" -B "$build/$1" -DIDF_TARGET=esp32s3 -DSDKCONFIG="$build/$1/sdkconfig" \
		-DSDKCONFIG_DEFAULTS="$2" -DPYTHON="$(command -v "$py")" >"$build/$1.log" 2>&1 || { tail -30 "$build/$1.log"; return 1; }
	ninja -C "$build/$1" >"$build/$1.log" 2>&1 || { grep -E "error|Error" "$build/$1.log" | head -20; return 1; }
	grep "binary size" "$build/$1.log" | sed "s/^/$1: /" || true
}
make_one board "$src/sdkconfig.defaults"
make_one emulator "$src/sdkconfig.defaults;$src/sdkconfig.emulator"
(cd "$build/emulator" && "$py" -m esptool --chip esp32s3 merge_bin --fill-flash-size 16MB -o "$work/flash.bin" @flash_args >"$work/merge" 2>&1) || { cat "$work/merge"; exit 1; }

bad=0
set -- "$qemu" "$work/ecu.wasm" "$work/flash.bin" "$build/emulator/jetcu_station.bin"
node station/test/esp32/hard.mjs "$work/hard" "$@" & a=$!
node station/test/esp32/browser.mjs "$work/browser" "$@" $out & b=$!
wait $a || bad=1
wait $b || bad=1
[ $bad = 0 ] && echo "== esp32: all passed" || { echo "== esp32: FAILED"; exit 1; }
