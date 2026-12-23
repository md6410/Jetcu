#!/usr/bin/env bash
# Builds and runs the engine logic tests on a PC with gcc and clang.
set -euo pipefail
cd "$(dirname "$0")/.."
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
flags="-std=c99 -O1 -g -Wall -Wextra -Wpedantic -Wshadow -Werror"
sanitize="-fsanitize=address,undefined -fno-sanitize-recover=all"
core="firmware/core/jetcu_engine.c firmware/core/jetcu_profile.c firmware/core/profiles/*.c"
echo "== pin assignment of board V7"
python3 tests/check_pins.py

echo "== schematic of board V7"
python3 tests/check_schematic.py

echo "== worst-case limits of board V7"
python3 tests/check_margins.py | grep -E "^!!|problems"

found=0
for cc in gcc clang; do
	command -v "$cc" >/dev/null || continue
	found=1
	echo "== $cc"
	# The code for the ECU also has to pass the stricter conversion checks.
	for f in $core; do "$cc" -std=c99 -Wall -Wextra -Wconversion -Wdouble-promotion -Werror -c "$f" -o "$build/x.o"; done
	extra=$sanitize
	echo 'int main(void){return 0;}' > "$build/empty.c"
	"$cc" $sanitize "$build/empty.c" -o "$build/empty" 2>/dev/null || { extra=""; echo "   (without sanitizers, not installed for $cc)"; }
	"$cc" $flags $extra -Ifirmware/core tests/host/test_core.c $core -lm -o "$build/test_$cc"
	"$build/test_$cc"
done
[ "$found" = 1 ] || { echo "gcc or clang is needed"; exit 1; }
