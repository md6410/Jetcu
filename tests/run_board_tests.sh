#!/usr/bin/env bash
# Builds the program for a board and runs it on a simulated board: run_board_tests.sh [v7|v61] [tests ...]
# Without a board both of them. Needs gcc-arm-none-eabi and Renode 1.15 (https://renode.io, the portable
# version for Linux): RENODE=/path/renode
# PROGRAM=/path/program: another one than from the Makefile, see run_keil_tests.sh
set -euo pipefail
cd "$(dirname "$0")/.."
renode=${RENODE:-$(command -v renode || true)}
[ -x "$renode" ] || { echo "Renode is needed: RENODE=/path/to/renode $0"; exit 1; }
case ${1:-} in
v7) shift; script=test_board.py; board=v7 ;;
v61) shift; script=test_v61.py; board=v61 ;;
*) "$0" v7 "$@"; exec "$0" v61 "$@" ;;
esac
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
python3 firmware/board/common/make_pins.py $board --check
program=${PROGRAM:-$build/jetcu_$board.elf}
if [ -z "${PROGRAM:-}" ]; then
	make -s -j4 -C firmware/board/$board out="$build" >"$build/log" 2>&1 || { cat "$build/log"; exit 1; }
	grep -E "itcm|dtcm|ocram|flash" "$build/log" || true
fi
tests=${*:-$(sed -n 's/^def test_\([a-z0-9_]*\).*/\1/p' tests/board/$script)}
pids="" bad=0
for t in $tests; do
	python3 tests/board/$script "$renode" "$program" "$t" & pids="$pids $!"
	# three at a time
	while [ "$(jobs -rp | wc -l)" -ge 3 ]; do sleep 0.5; done
done
for p in $pids; do wait "$p" || bad=1; done
[ $bad = 0 ] && echo "== board $board: all passed" || { echo "== board $board: FAILED"; exit 1; }
