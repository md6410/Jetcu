#!/usr/bin/env bash
# Compiles the libraries for the Cortex-M7 and counts the instructions of the motor
# control in QEMU. Needs gcc-arm-none-eabi and qemu-system-arm.
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
cpu="-mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard"
echo "== strict build for the Cortex-M7"
for f in $(find firmware/lib firmware/core firmware/app -name '*.c' -not -path '*/esp32/*' 2>/dev/null); do
	arm-none-eabi-gcc -std=c99 -O2 $cpu -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Werror \
		-Ifirmware/lib -Ifirmware/core -Ifirmware/app -c "$f" -o "$build/x.o"
done
for board in v7 v61; do
	echo "== complete program for board $board"
	make -s -j4 -C firmware/board/$board out="$build/$board" | grep -E "itcm|dtcm|ocram|flash"
done
echo "== instructions per control step"
arm-none-eabi-gcc -std=gnu99 -O2 -fno-tree-loop-distribute-patterns $cpu -Ifirmware/lib -nostdlib \
	-T tests/target/count_instructions.ld tests/target/count_instructions.c firmware/lib/motor/jl_*.c firmware/lib/power/jl_*.c -lgcc -o "$build/a.elf"
timeout 50 qemu-system-arm -M mps2-an500 -nographic -semihosting -icount shift=0 -kernel "$build/a.elf" </dev/null
