#!/usr/bin/env python3
"""The level editor for the web page: web/editor/ and a data.js made here, with the game's own pictures and levels.

    editor.py OUT_FOLDER
"""
import json
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SPRITES = ["map", "loading_bay", "items", "icons"]  # folders of sprites/


def main(out):
    out = Path(out)
    shutil.copytree(ROOT / "web" / "editor", out, dirs_exist_ok=True)
    pictures = {}
    for folder in SPRITES:
        for path in sorted((ROOT / "sprites" / folder).glob("*.chgspr")):
            pictures[f"{folder}/{path.stem}"] = json.loads(path.read_text())["frames"][0]  # rows of hex digits; f: see-through
    data = {
        "palette": ["#" + colour for colour in (ROOT / "sprites" / "factory-designer.hex").read_text().split()],
        "pictures": pictures,
        "levels": {path.stem: path.read_text() for path in sorted((ROOT / "levels").glob("*.TXT"))},
    }
    (out / "data.js").write_text("// Made by scripts/editor.py.\nconst DATA = " + json.dumps(data, indent=1) + ";\n")
    print(f"{out}: the level editor, {len(pictures)} pictures, {len(data['levels'])} levels")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
