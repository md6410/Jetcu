#!/usr/bin/env bash
# Builds and runs all tests that need no hardware, with gcc and with clang.
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
sanitize="-fsanitize=address,undefined -fno-sanitize-recover=all"
strict="-std=c99 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Werror"
test_flags="-std=gnu11 -Wall -Wextra -Wshadow -Werror"
app="firmware/app/*.c firmware/app/sim/*.c"
include="-Ifirmware/lib -Ifirmware/core -Ifirmware/app"
core="firmware/core/jetcu_engine.c firmware/core/jetcu_profile.c firmware/core/profiles/*.c"

echo "== pin assignment and Keil projects of the boards"
python3 tests/check_pins.py
for board in v7 v61; do
	python3 firmware/board/common/make_pins.py $board --check
	python3 firmware/board/common/keil/make_project.py $board --check
done
echo "== schematic of board V7"
python3 tests/check_schematic.py
python3 tests/check_altium.py
echo "== worst-case limits of board V7"
python3 tests/check_margins.py | grep -E "^!!|problems"

# Runs the commands of stdin side by side; shows the last line of each, or all of it if it fails.
together() {
	local line pids="" bad=0 n=0 out
	while read -r line; do
		n=$((n + 1)); out="$1.$n"
		( if $line > "$out" 2>&1; then echo "$(basename "${line%% *}"): $(tail -1 "$out")"
		  else cat "$out"; exit 1; fi ) &
		pids="$pids $!"
	done
	for line in $pids; do wait "$line" || bad=1; done
	return $bad
}

with_compiler() {
	local cc=$1 extra=$sanitize f b="$build/$1"
	mkdir "$b"
	# The code for the ECU has to pass stricter checks than the tests.
	for f in $core $app firmware/board/v7/power.c station/esp32/main/bridge.c \
		$(find firmware/lib -name '*.c' -not -name jl_rt_start.c -not -path '*/update/port/*'); do      # these are for the Cortex-M7 only
		"$cc" $strict $include -DJL_RT_FAKE -c "$f" -o "$b/x.o"
	done
	echo 'int main(void){return 0;}' > "$b/empty.c"
	"$cc" $sanitize "$b/empty.c" -o "$b/empty" 2>/dev/null || { extra=""; echo "($cc: without sanitizers, not installed)"; }
	"$cc" $test_flags -O1 -g $extra $include tests/host/test_core.c $core -lm -o "$b/core"
	"$cc" $test_flags -O2 -Ifirmware/lib tests/host/test_motor.c firmware/lib/motor/jl_*.c -lm -o "$b/motor"
	"$cc" $test_flags -O1 -g $extra -Ifirmware/lib tests/host/test_motor.c firmware/lib/motor/jl_*.c -lm -o "$b/motor_safe"
	"$cc" $test_flags -O2 -DJL_RT_FAKE -Ifirmware/lib tests/host/test_port.c firmware/lib/motor/jl_*.c \
		firmware/lib/motor/port/rt1064/*.c -lm -o "$b/port"
	"$cc" $test_flags -O2 -DJL_RT_FAKE -Ifirmware/lib tests/host/test_buck_port.c firmware/lib/motor/jl_*.c \
		firmware/lib/motor/port/rt1064/*.c firmware/lib/power/jl_buck.c -lm -o "$b/buck_port"
	"$cc" $test_flags -O2 -Ifirmware/lib tests/host/test_rectifier.c firmware/lib/power/jl_rectifier.c -lm -o "$b/rectifier"
	"$cc" $test_flags -O1 -g $extra -Ifirmware/lib tests/host/test_rectifier.c firmware/lib/power/jl_rectifier.c -lm -o "$b/rectifier_safe"
	"$cc" $test_flags -O2 -DJL_RT_FAKE -Ifirmware/lib tests/host/test_rectifier_port.c firmware/lib/motor/jl_*.c \
		firmware/lib/motor/port/rt1064/*.c firmware/lib/power/jl_rectifier.c firmware/lib/power/port/rt1064/jl_rectifier_rt1064.c -lm -o "$b/rectifier_port"
	"$cc" $test_flags -O2 -Ifirmware/lib tests/host/test_buck.c firmware/lib/power/jl_buck.c -lm -o "$b/buck"
	"$cc" $test_flags -O1 -g $extra -Ifirmware/lib tests/host/test_buck.c firmware/lib/power/jl_buck.c -lm -o "$b/buck_safe"
	"$cc" $test_flags -O1 -g -DJL_RT_FAKE $extra -Ifirmware/lib tests/host/test_mcu.c \
		firmware/lib/mcu/rt1064/jl_rt_{system,uart,can,flash}.c -lm -o "$b/mcu"
	"$cc" $test_flags -O2 $extra -Ifirmware/lib tests/host/test_update.c firmware/lib/update/jl_update.c -lm -o "$b/update"
	"$cc" $test_flags -O1 -g $extra $include tests/host/test_board.c firmware/board/v7/power.c -lm -o "$b/board"
	"$cc" $test_flags -O1 -g $extra $include tests/host/test_comm.c firmware/lib/comm/*.c -lm -o "$b/comm"
	"$cc" $test_flags -O1 -g $extra $include tests/host/test_sense.c firmware/lib/sense/*.c firmware/lib/param/*.c -lm -o "$b/sense"
	"$cc" $test_flags -O2 $extra $include tests/host/test_app.c $app $core firmware/lib/{comm,param,sense,motor}/*.c -lm -o "$b/ecu"
	"$cc" $test_flags -O1 -g $extra $include -Istation/esp32/main tests/host/test_bridge.c station/esp32/main/bridge.c firmware/lib/comm/jl_*.c -lm -o "$b/bridge"
	{
		echo "$b/core"
		echo "$b/bridge"
		echo "$b/comm"
		echo "$b/sense"
		echo "$b/mcu"
		echo "$b/board"
		echo "python3 tests/check_mavlink.py $b/comm"
		for f in table run board bad_settings survey governor others bench update fuzz; do echo "$b/ecu $f"; done
		for f in 0 1 2; do echo "$b/update $f"; done
		echo "$b/port"
		echo "$b/buck_port"
		echo "$b/rectifier_port"
		for f in steady rules "survey 1 60" "survey 4 60" "changes 4 96" "changes 5 64"; do echo "$b/rectifier $f"; done
		echo "$b/rectifier_safe rules"
		for f in config steady "battery 1" "battery 2" "battery 3" load weak pass faults commands; do echo "$b/buck $f"; done
		for f in config load weak faults; do echo "$b/buck_safe $f"; done
		for f in math config servo foc angle salient weak catch limits faults ident wrong sixstep auto coast oneshunt; do echo "$b/motor $f"; done
		for f in config foc angle salient weak catch limits faults ident wrong sixstep auto coast; do echo "$b/motor one $f"; done
		for f in catch faults coast oneshunt; do echo "$b/motor_safe one $f"; done
		for f in math config servo faults wrong catch coast; do echo "$b/motor_safe $f"; done
	} | together "$b/out"
	echo "== $cc: all passed"
}

compilers=""
for cc in gcc clang; do command -v "$cc" >/dev/null && compilers="$compilers $cc"; done
[ -n "$compilers" ] || { echo "gcc or clang is needed"; exit 1; }
pids=""
for cc in $compilers; do with_compiler "$cc" & pids="$pids $!"; done
bad=0
for p in $pids; do wait "$p" || bad=1; done
[ $bad = 0 ] && echo "== all tests passed" || { echo "== FAILED"; exit 1; }
