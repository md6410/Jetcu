#!/usr/bin/env bash
# Builds the program for board V7 and runs it on a simulated board. Needs gcc-arm-none-eabi
# and Renode 1.15 (https://renode.io, the portable version for Linux): RENODE=/path/renode
# PROGRAM=/path/program: another one than from the Makefile, see run_keil_tests.sh
set -euo pipefail
cd "$(dirname "$0")/.."
renode=${RENODE:-$(command -v renode || true)}
[ -x "$renode" ] || { echo "Renode is needed: RENODE=/path/to/renode $0"; exit 1; }
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
python3 firmware/board/v7/make_pins.py --check
program=${PROGRAM:-$build/jetcu_v7.elf}
if [ -z "${PROGRAM:-}" ]; then
	make -s -j4 -C firmware/board/v7 out="$build" >"$build/log" 2>&1 || { cat "$build/log"; exit 1; }
	grep -E "itcm|dtcm|ocram|flash" "$build/log" || true
fi
tests=${*:-start pump_foc pump_esc speed crank generator can crash_hang crash_motor crash_fault watchdog power bench_gates bench_pass bench_converter update update_back update_hang update_silent}
pids="" bad=0
for t in $tests; do
	python3 tests/board/test_board.py "$renode" "$program" "$t" & pids="$pids $!"
	# three at a time
	while [ "$(jobs -rp | wc -l)" -ge 3 ]; do sleep 0.5; done
done
for p in $pids; do wait "$p" || bad=1; done
[ $bad = 0 ] && echo "== board: all passed" || { echo "== board: FAILED"; exit 1; }
