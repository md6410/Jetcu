#!/usr/bin/env bash
# Everything about the Keil project that can be tested without Keil. Needs clang, gcc-arm-none-eabi
# and PowerShell: PWSH=/path/pwsh. With RENODE=/path/renode the program from the Keil project also
# runs on the simulated board, all tests or the named ones. BOARDS="v7 v61": which of them.
set -euo pipefail
cd "$(dirname "$0")/.."
pwsh=${PWSH:-$(command -v pwsh || true)}
[ -x "$pwsh" ] || { echo "PowerShell is needed: PWSH=/path/to/pwsh $0"; exit 1; }
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
for board in ${BOARDS:-v7 v61}; do
	mkdir "$build/$board" "$build/$board/keil" "$build/$board/board"
	echo "== $board: project file"
	python3 firmware/board/common/keil/make_project.py $board --check
	echo "== $board: program and loader, with the files and options of the project"
	python3 tests/keil/build.py $board "$build/$board/keil"
	echo "== $board: finish.ps1"
	python3 tests/keil/test_finish.py "$pwsh" "$build/$board/keil" jetcu_$board
	if [ -n "${RENODE:-}" ]; then
		echo "== $board: on the simulated board"
		python3 tests/keil/build.py $board "$build/$board/board" renode
		for f in loader jetcu_$board; do
			DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 "$pwsh" -NoProfile -File firmware/board/common/keil/finish.ps1 "$build/$board/board/$f.axf" >"$build/log" || { cat "$build/log"; exit 1; }
		done
		PROGRAM="$build/$board/board/jetcu_$board.axf" tests/run_board_tests.sh $board "$@"
	fi
done
echo "== keil: all passed"
