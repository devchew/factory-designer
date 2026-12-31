#!/usr/bin/env bash
# Tests that run on the PC: the levels' files, and the SD card reader on card images.
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_cli
require_python

"$PYTHON" "$ROOT/scripts/levels.py" check

CHSD="$(ls -d "$("$ARDUINO_CLI" config get directories.data)"/packages/CHGame/hardware/ch32v/*/libraries/CHSd 2>/dev/null | tail -1)"
[ -n "$CHSD" ] || { echo "error: the CHSd library not found. Run scripts/setup.sh first." >&2; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -I "$ROOT/tests/card" -I "$CHSD/src" \
  "$ROOT/tests/card/card_test.cpp" "$ROOT/FactoryDesigner/src/level/Card.cpp" "$CHSD/src/Fat.cpp" -o "$WORK/card_test"
"$PYTHON" "$ROOT/tests/card/run.py" "$WORK/card_test" "$CHSD" "$WORK"
echo "== All tests passed =="
