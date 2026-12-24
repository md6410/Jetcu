#!/usr/bin/env bash
# Everything about the Keil project that can be tested without Keil. Needs clang, gcc-arm-none-eabi
# and PowerShell: PWSH=/path/pwsh. With RENODE=/path/renode the program from the Keil project also
# runs on the simulated board, all tests or the named ones.
set -euo pipefail
cd "$(dirname "$0")/.."
pwsh=${PWSH:-$(command -v pwsh || true)}
[ -x "$pwsh" ] || { echo "PowerShell is needed: PWSH=/path/to/pwsh $0"; exit 1; }
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT
mkdir "$build/keil" "$build/board"
echo "== project file"
python3 firmware/board/v7/keil/make_project.py --check
echo "== program and loader, with the files and options of the project"
python3 tests/keil/build.py "$build/keil"
echo "== finish.ps1"
python3 tests/keil/test_finish.py "$pwsh" "$build/keil"
if [ -n "${RENODE:-}" ]; then
	echo "== on the simulated board"
	python3 tests/keil/build.py "$build/board" renode
	for f in loader jetcu_v7; do
		DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1 "$pwsh" -NoProfile -File firmware/board/v7/keil/finish.ps1 "$build/board/$f.axf" >"$build/log" || { cat "$build/log"; exit 1; }
	done
	PROGRAM="$build/board/jetcu_v7.axf" tests/run_board_tests.sh "$@"
fi
echo "== keil: all passed"
