#!/bin/sh
# Builds the demo ECU for the browser: demo.sh <output file>. Needs clang and wasm-ld.
set -e
cd "$(dirname "$0")/../.."
clang --target=wasm32 -std=c99 -Os -ffreestanding -nostdlib -Wall -Wextra -Werror -mbulk-memory \
	-Wl,--no-entry -Wl,--strip-all -Wl,-z,stack-size=65536 -Ifirmware/lib -Ifirmware/core -Ifirmware/app \
	station/demo/demo.c firmware/app/*.c firmware/app/sim/*.c firmware/core/*.c firmware/core/profiles/*.c \
	firmware/lib/comm/*.c firmware/lib/param/*.c firmware/lib/sense/*.c firmware/lib/motor/*.c -o "$1"
