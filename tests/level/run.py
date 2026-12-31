"""Runs level_test, the checker of scripts/levels.py and the reader of the web editor on the same files: all must say the same.
  run.py LEVEL_TEST WORK_FOLDER"""
import random
import subprocess
import sys
from pathlib import Path

test, work = sys.argv[1], Path(sys.argv[2]) / "random"
sys.dont_write_bytecode = True
root = Path(__file__).parents[2]
sys.path.insert(0, str(root / "scripts"))
import levels  # noqa: E402

failed = 0


def fail(message):
    global failed
    failed += 1
    print("FAIL  " + message)


def game(paths):
    r = subprocess.run([test, *map(str, paths)], capture_output=True, text=True, timeout=100)
    if r.returncode:
        sys.exit(f"level_test: {r.returncode}\n{r.stderr}")
    return r.stdout.split("\n")[:-1]


def editor(*args):
    r = subprocess.run(["node", str(root / "tests/level/editor_check.js"), *args], capture_output=True, text=True, timeout=100)
    if r.returncode:
        sys.exit(f"editor_check.js: {r.returncode}\n{r.stderr}")
    return r.stdout.split("\n")[:-1]


def editor_reads(paths):
    listed = work / "list"
    listed.write_text("\n".join(map(str, paths)))
    return editor(str(listed))


ITEMS = {name: n for n, name in enumerate(levels.ITEMS, 1)}  # as in Items.h
MACHINES = {"belt": 1, "drill": 2, "smelter": 3, "crusher": 5, "splitter": 6, "roller": 7, "assembler": 8, "jeweller": 9}  # as in Entity.h
PRICES = {"belt": 3, "drill": 25, "smelter": 60, "crusher": 80, "splitter": 20,
          "roller": 70, "assembler": 120, "jeweller": 150}
TILES = {".": 0, "s": 1, "i": 2, "B": 3, "R": 4, "c": 5, "p": 6, "d": 7, "v": 8}


def checker(data):
    """What level_test should print, worked out by the Python checker."""
    try:
        v = levels.parse_level(data)
    except levels.LevelError as e:
        return f"{e.line}|{e.message}"
    prices = [0] * 10
    for name, price in {**PRICES, **v["price"]}.items():
        prices[MACHINES[name]] = price
    rows = v["map"]
    return "|".join([
        "", v["name"], v["text"], "".join(line + "/" for line in levels.wrap(v["text"], levels.TEXT_COLS)),
        *(f"{ITEMS[item]} {amount}" for item, amount in v["need"].items()),
        "use " + " ".join(str(MACHINES[m]) for m in v["use"]),
        " ".join(map(str, v["time"])), " ".join(map(str, v["cost"])), "price " + " ".join(map(str, prices)),
        f"{len(rows[0])}x{len(rows)} bay {rows[0].find('B')} " + "".join(str(TILES[c]) for c in "".join(rows))])


def compare(what, paths):
    for path, got, web in zip(paths, game(paths), editor_reads(paths), strict=True):
        want = checker(path.read_bytes())
        if not got == want == web:
            fail(f"{what} {path.name}\n  game     {got}\n  checker  {want}\n  editor   {web}\n  {path.read_bytes()!r}")


work.mkdir()
if game(["recipes"]) != editor("recipes"):
    fail(f"recipes\n  game    {game(['recipes'])}\n  editor  {editor('recipes')}")
good = sorted((root / "levels").glob("*.TXT")) + sorted((root / "tests/levels/good").glob("*.TXT"))
for path, got in zip(good, game(good), strict=True):
    if not got.startswith("|"):
        fail(f"{path.name} is right, but: {got}")
compare("good", good)

lines = (root / "tests/levels/bad.txt").read_text().split("\n")
want = {line.split()[0]: line.split(" ", 2)[1:] for line in lines if line and line[0] != ";"}
bad = sorted((root / "tests/levels/bad").glob("*.TXT"))
if {p.stem for p in bad} != set(want):
    fail(f"bad.txt and bad/ differ: {sorted({p.stem for p in bad} ^ set(want))}")
for path, web in zip(bad, editor_reads(bad), strict=True):
    line, message = want[path.stem]
    if web != f"{line}|{message}":
        fail(f"editor, {path.name}: {web}, not {line}|{message}")
    if checker(path.read_bytes()) != f"{line}|{message}":
        fail(f"checker, {path.name}: {checker(path.read_bytes())}, not {line}|{message}")
in_game = [p for p in bad if want[p.stem][0] != "0"]  # the size is checked by Card.cpp: tests/card
for path, got in zip(in_game, game(in_game), strict=True):
    if got != "|".join(want[path.stem]):
        fail(f"game, {path.name}: {got}, not {'|'.join(want[path.stem])}")

# Right files with something broken at random: whatever it is, the two must agree on it.
random.seed(5)
WORDS = [b" ", b"\n", b"\r\n", b"\t", b";", b"\0", b"\xc5", b"0", b"9", b"99", b"B", b"R", b"BBBBBB", b"BBBRRR", b".", b"w", b"map",
         b"name x", b"text " + b"word " * 9, b"need coal 5", b"use", b"belt", b"price drill 7", b"a" * 30, b" " * 130, b"-"]
sources = [p.read_bytes() for p in good * 20 + in_game]
made = []
for n in range(3000):
    data = bytearray(random.choice(sources))
    for _ in range(random.randint(1, 3)):
        a = random.randrange(len(data) + 1)
        kind = random.randrange(4)
        if kind == 0:
            del data[a:a + random.randint(1, 9)]
        elif kind == 1:
            data[a:a] = random.choice(WORDS)
        elif kind == 2:
            data[a:a + 1] = random.choice(WORDS)
        else:  # a line twice, or lost
            rows = data.split(b"\n")
            i = random.randrange(len(rows))
            rows[i:i + 1] = random.choice([[], [rows[i]] * 2])
            data = bytearray(b"\n".join(rows))
    made.append(work / f"{n}")
    made[-1].write_bytes(data[:2048])
compare("random", made)
still_right = sum(checker(p.read_bytes()).startswith("|") for p in made)

print(f"level files: {len(good)} good, {len(bad)} bad, {len(made)} random ones ({still_right} still right)")
sys.exit(f"{failed} failed" if failed else 0)
