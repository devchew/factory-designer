#!/usr/bin/env bash
# Compile the sketch. Usage: build.sh [rev1|rev0]   (default rev1)
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_cli
require_rosetta
require_python

BOARD="${1:-rev1}"
FQBN="$(fqbn_for "$BOARD")"

echo "== Building $SKETCH_NAME for $FQBN =="
"$ARDUINO_CLI" compile --fqbn "$FQBN" --output-dir "$BUILD_DIR" "$SKETCH"
echo "== Output: $BUILD_DIR/$SKETCH_NAME.ino.bin =="

# The program with the levels for its SD card: what the VS Code emulator runs (rom_path in chgame.ini).
if [ "$BOARD" != rev0 ]; then
  "$PYTHON" "$ROOT/scripts/levels.py" cart "$BUILD_DIR/$SKETCH_NAME.chgame" "$BUILD_DIR/$SKETCH_NAME.ino.bin"
fi
