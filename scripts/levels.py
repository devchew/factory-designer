#!/usr/bin/env python3
"""The levels (levels/*.TXT) as they go on the SD card, in its folder FACTORY.

    levels.py check [FOLDER]                 only check the files
    levels.py card OUT.zip [FOLDER]          the card's files, for the web emulator (sdcard.zip)
    levels.py cart OUT.chgame PROGRAM.bin    the program with the card's files, for the VS Code emulator

FOLDER: another one than levels/. The rules are in PLAN.md, section 5. A bad file stops everything, with its line.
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


# ---- The rules of a level file: the same as in FactoryDesigner/src/level/Level.cpp, with the same words for what is
# wrong. scripts/test.sh compares the two.

ITEMS = ("coal iron_ore copper_ore iron_bar copper_bar diamond silver_ore crushed_silver silver_bar "
         "wire motor circuit ring robot").split()
MACHINES = "belt drill smelter crusher splitter roller assembler jeweller".split()
REQUIRED = ["name", "need", "use", "time", "cost"]
KEYS = REQUIRED + ["text", "price", "map"]
LINE_CHARS = 120
NAME_CHARS = 18
TEXT_CHARS, TEXT_COLS, TEXT_ROWS = 95, 19, 5
MAX_ORDERS = 3
MIN_WIDTH, MIN_HEIGHT, MAX_SIDE, MAX_CELLS = 8, 6, 32, 240
BAY = ["BBBBBB", "BBBRRR"]


class LevelError(Exception):
    def __init__(self, line, message):
        super().__init__(message)
        self.line, self.message = line, message  # line 0: the whole file


def clean_line(raw, number):
    """A line without its comment and the blanks around it."""
    line, comment = "", False
    for c in raw:
        c = 32 if c == 9 else c
        if c == 13:
            continue
        if not 32 <= c < 127:
            raise LevelError(number, "Only plain ASCII characters, please")
        if c == ord(";"):
            comment = True
        elif comment or c == 32 and len(line) in (0, LINE_CHARS):
            continue
        elif len(line) == LINE_CHARS:
            raise LevelError(number, "The line is too long")
        else:
            line += chr(c)
    return line.rstrip(" ")


def wrap(text, cols):
    """The lines of a text, broken between words; a word longer than a line is cut."""
    lines = []
    while text := text.lstrip(" "):
        length = len(text) if len(text) <= cols else text.rfind(" ", 0, cols + 1)
        length = length if length > 0 else cols
        lines.append(text[:length].rstrip(" "))
        text = text[length:]
    return lines


def number(word, limit):
    """None if it is not a number of at most `limit`."""
    return int(word) if re.fullmatch("[0-9]+", word) and int(word) <= limit else None


def parse_value(level, key, value):
    """Puts a key's value into `level`; returns what is wrong with it."""
    words = value.split()
    if key == "name":
        if not 1 <= len(value) <= NAME_CHARS:
            return "The name must have 1 to 18 characters"
        level["name"] = value
    elif key == "text":
        if len(value) > TEXT_CHARS or len(wrap(value, TEXT_COLS)) > TEXT_ROWS:
            return "The text must fit in 95 characters and 5 lines of 19"
        level["text"] = value
    elif key == "need":
        if len(level["need"]) == MAX_ORDERS:
            return "At most 3 orders"
        if not words or words[0] not in ITEMS:
            return "Unknown item"
        if words[0] in level["need"]:
            return "This item was ordered before"
        amount = number(words[1], 999) if len(words) == 2 else None
        if not amount:
            return "The amount must be 1 to 999"
        level["need"][words[0]] = amount
    elif key == "use":
        for word in words:
            if word not in MACHINES:
                return "Unknown machine"
            if word in level["use"]:
                return "This machine was given before"
            level["use"].append(word)
        if not words:
            return "No machines given"
    elif key in ("time", "cost"):
        limits = [number(w, 60000) for w in words]
        if len(limits) != 3 or None in limits or not 0 < limits[0] < limits[1] < limits[2]:
            return "Three rising numbers, please, 1 to 60000"
        level[key] = limits
    elif key == "price":
        if not words or words[0] not in MACHINES:
            return "Unknown machine"
        price = number(words[1], 999) if len(words) == 2 else None
        if price is None:
            return "The price must be 0 to 999"
        level["price"][words[0]] = price
    elif key == "map":
        if words:
            return "The map starts on the next line"
        for required in REQUIRED:
            if not level[required]:
                return f'"{required}" is missing above the map'
    return None


def bay_right(rows, row):
    pieces = [m.start() for m in re.finditer("[BR]", row)]
    y = len(rows)
    if y >= len(BAY):
        return not pieces
    at = row.find(BAY[y])
    return at >= 0 and len(pieces) == len(BAY[y]) and (y == 0 or rows[0].find(BAY[0]) == at)


def check_row(rows, row):
    """What is wrong with the next row of a map."""
    if re.search(r"[^.cipvdsBRw]", row):
        return "Unknown character in the map"
    if "w" in row:
        return "There is no water in the game yet"
    if not rows and not MIN_WIDTH <= len(row) <= MAX_SIDE:
        return "The map must be 8 to 32 cells wide"
    if rows and len(row) != len(rows[0]):
        return "This row is not as wide as the first"
    if (len(rows) + 1) * len(row) > MAX_CELLS:
        return "The map has over 240 cells"
    if not bay_right(rows, row):
        return "The bay must be BBBBBB over BBBRRR in the top rows, once"
    return None


def parse_level(data):
    """A level file's content; raises LevelError for the first thing that is wrong."""
    if len(data) > MAX_BYTES:
        raise LevelError(0, "The file is over 2 KB")
    level = {"name": "", "text": "", "need": {}, "use": [], "time": [], "cost": [], "price": {}, "map": None}
    seen, last = set(), 1  # last: the last line with something on it
    for n, raw in enumerate(data.split(b"\n"), 1):
        line = clean_line(raw, n)
        if not line:
            continue
        last = n
        if level["map"] is not None:
            wrong = check_row(level["map"], line)
            level["map"].append(line)
        else:
            key, _, value = line.partition(" ")
            if key not in KEYS:
                wrong = "Unknown key"
            elif key in seen and key not in ("need", "price"):
                wrong = "This key was given before"
            else:
                wrong = parse_value(level, key, value.lstrip(" "))
                seen.add(key)
                if key == "map":
                    level["map"] = []
        if wrong:
            raise LevelError(n, wrong)
    if level["map"] is None:
        raise LevelError(last, "There is no map")
    if len(level["map"]) < MIN_HEIGHT:
        raise LevelError(last, "The map must have 6 rows or more")
    return level


def read_levels(folder=LEVELS):
    """{name on the card: bytes}. Exits with a message for each bad file."""
    files, errors = {}, []
    for path in sorted(Path(folder).iterdir()):
        if path.name.startswith("."):
            continue
        data = path.read_bytes()
        if not NAME.fullmatch(path.name):
            errors.append(f"{path}: the name must be 1 to 8 of A-Z 0-9 _ - and .TXT, in capitals")
        try:
            parse_level(data)
        except LevelError as e:
            errors.append(f"{path}:{e.line}: {e.message}" if e.line else f"{path}: {e.message}")
        files[f"{FOLDER}/{path.name}"] = data
    if not files:
        errors.append(f"no levels in {folder}")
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
    if len(args) in (1, 2) and args[0] == "check":
        print(f"{len(read_levels(*args[1:]))} levels are right")
    elif len(args) in (2, 3) and args[0] == "card":
        write_zip(args[1], read_levels(*args[2:]))
    elif len(args) == 3 and args[0] == "cart":
        cart(args[1], args[2])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
