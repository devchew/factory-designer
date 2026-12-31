#!/usr/bin/env bash
# Tests that run on the PC: the level files and their reader, the web editor's, the SD card reader on card images, the recipes, the time a factory takes,
# the levels won by the factories of tests/factories, and the saves.
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"
require_cli
require_python
command -v node >/dev/null || { echo "error: Node.js not found. The web editor is tested with it (nodejs.org)." >&2; exit 1; }

"$PYTHON" "$ROOT/scripts/levels.py" check

CHSD="$(ls -d "$("$ARDUINO_CLI" config get directories.data)"/packages/CHGame/hardware/ch32v/*/libraries/CHSd 2>/dev/null | tail -1)"
CHGAME="$(dirname "$CHSD")/CHGame"
[ -n "$CHSD" ] || { echo "error: the CHSd library not found. Run scripts/setup.sh first." >&2; exit 1; }

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
"${CXX:-c++}" -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined -I "$ROOT/tests/card" -I "$CHSD/src" \
  "$ROOT/tests/card/card_test.cpp" "$ROOT/FactoryDesigner/src/level/Card.cpp" "$CHSD/src/Fat.cpp" -o "$WORK/card_test"
"$PYTHON" "$ROOT/tests/card/run.py" "$WORK/card_test" "$CHSD" "$WORK"

SRC="$ROOT/FactoryDesigner/src"
GAME=("$SRC"/entities/*.cpp "$SRC"/game/Game.cpp "$SRC"/game/SaveGame.cpp "$SRC"/game/Items.cpp "$SRC"/level/Level.cpp "$SRC"/map/Map.cpp "$SRC"/gfx/SpritePack.cpp
  "$CHGAME/src/chgame/Save.cpp")
build_game_test() { # NAME SOURCE
  "${CXX:-c++}" -std=c++17 -Wall -Wextra -Wno-unused-parameter -g -fsanitize=address,undefined -DCHSIM -I "$ROOT/tests/sim" -I "$CHGAME/src" \
    "$2" "$ROOT/tests/sim/stubs.cpp" "${GAME[@]}" -o "$WORK/$1"
}
build_game_test level_test "$ROOT/tests/level/level_test.cpp"
"$PYTHON" "$ROOT/tests/level/run.py" "$WORK/level_test" "$WORK"
node "$ROOT/tests/editor/editor_test.js"
build_game_test sim_test "$ROOT/tests/sim/sim_test.cpp"
"$WORK/sim_test" "$ROOT/tests/levels/good/SIM.TXT"
build_game_test recipe_test "$ROOT/tests/sim/recipe_test.cpp"
"$WORK/recipe_test"
build_game_test factory_test "$ROOT/tests/sim/factory_test.cpp"
for level in "$ROOT"/levels/*.TXT; do
  name="$(basename "$level" .TXT)"
  "$WORK/factory_test" "$level" "$ROOT/tests/factories/$name-FAST.TXT" "$ROOT/tests/factories/$name-CHEAP.TXT"
done
build_game_test save_test "$ROOT/tests/save/save_test.cpp"
"$WORK/save_test"
echo "== All tests passed =="
