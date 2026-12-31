#!/usr/bin/env python3
"""The levels (levels/*.TXT) as they go on the SD card, in its folder FACTORY.

    levels.py check                          only look at the files
    levels.py card OUT.zip                   the card's files, for the web emulator (sdcard.zip)
    levels.py cart OUT.chgame PROGRAM.bin    the program with the card's files, for the VS Code emulator

A .chgame is CHGame's sharing format: a ZIP with info.json (spec/chgame.md of the CHGame repository).
"""
import json
import os
import re
import sys
import zipfile
from pathlib import Path

LEVELS = Path(__file__).resolve().parent.parent / "levels"
FOLDER = "FACTORY"
MAX_BYTES = 2048
NAME = re.compile(r"[A-Z0-9_-]{1,8}\.TXT")
GAME_ID = "factory-designer"


def read_levels():
    """{name on the card: bytes}. Exits with a message for each bad file."""
    files, errors = {}, []
    for path in sorted(LEVELS.iterdir()):
        if path.name.startswith("."):
            continue
        data = path.read_bytes()
        if not NAME.fullmatch(path.name):
            errors.append(f"{path.name}: the name must be 1 to 8 of A-Z 0-9 _ - and .TXT, in capitals")
        if len(data) > MAX_BYTES:
            errors.append(f"{path.name}: {len(data)} bytes, at most {MAX_BYTES}")
        for number, line in enumerate(data.split(b"\n"), 1):
            if any(not (32 <= c < 127 or c in b"\t\r") for c in line):
                errors.append(f"{path.name}:{number}: only plain ASCII characters")
        files[f"{FOLDER}/{path.name}"] = data
    if not files:
        errors.append(f"no levels in {LEVELS}")
    if errors:
        sys.exit("\n".join("error: " + e for e in errors))
    return files


def write_zip(out, files):
    """The same files give the same bytes. Replaced in one go: the emulator watches the cart."""
    out = Path(out)
    tmp = out.with_name(out.name + ".tmp")
    with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, data in files.items():
            info = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data)
    os.replace(tmp, out)
    print(f"{out}: {len(files)} files, {out.stat().st_size} bytes")


def cart(out, program):
    title = "Factory Designer"
    info = {
        "schemaVersion": 1,
        "title": title,
        "games": [{
            "id": GAME_ID,
            "title": title,
            "binaries": [{"device": "rev1", "filename": f"{GAME_ID}/rev1.bin"}],
            "sdcard": f"{GAME_ID}/sdcard/",
        }],
    }
    files = {"info.json": json.dumps(info, indent=2).encode(), f"{GAME_ID}/rev1.bin": Path(program).read_bytes()}
    files.update({f"{GAME_ID}/sdcard/{name}": data for name, data in read_levels().items()})
    write_zip(out, files)


def main(args):
    if args == ["check"]:
        print(f"{len(read_levels())} levels")
    elif len(args) == 2 and args[0] == "card":
        write_zip(args[1], read_levels())
    elif len(args) == 3 and args[0] == "cart":
        cart(args[1], args[2])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
