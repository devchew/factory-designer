"""Runs card_test on card images made by CHSd's fatimg.py.  run.py CARD_TEST CHSD_FOLDER WORK_FOLDER"""
import binascii
import subprocess
import sys
from pathlib import Path

test, chsd, work = sys.argv[1], Path(sys.argv[2]), Path(sys.argv[3])
sys.dont_write_bytecode = True
sys.path.insert(0, str(chsd / "tools"))
import fatimg  # noqa: E402

failed = 0


def run(image, *args):
    r = subprocess.run([test, str(image), *args], capture_output=True, text=True, timeout=20)
    return r.stdout.split("\n")[:-1] if r.returncode == 0 else [f"exit {r.returncode}"]


def expect(what, got, want):
    global failed
    if got != want:
        failed += 1
    print(("ok    " if got == want else "FAIL  ") + what + ("" if got == want else f"\n  got  {got}\n  want {want}"))


def image(name, files, **options):
    path = work / (name + ".img")
    fatimg.build_image(str(path), files, **options)
    return path


def level(name):
    return f"; a comment\r\nname  {name}\r\nmap\r\n..\r\n".encode()


def content(data):
    """What card_test prints of a file it has read."""
    if len(data) > 2048:
        return "|TooLong"
    total = 0
    for c in data:
        total = (total * 31 + c) & 0xFFFFFFFF
    return f"|{len(data)} {total} {binascii.crc_hqx(data, 0xFFFF) or 1}"


ours = {f"FACTORY/{p.name}": p.read_bytes() for p in sorted((Path(__file__).parents[2] / "levels").glob("*.TXT"))}
names = [p[8:-4] + "|" + next(l[4:].strip() for l in d.decode().split("\n") if l.startswith("name")) + content(d) for p, d in ours.items()]
for fs in ("fat16", "fat32"):
    expect(f"our levels, {fs}", run(image(fs, ours, fs=fs)), names + [f"Ok {len(ours)}"])

mixed = {
    "FACTORY/B.TXT": level("Bee"), "FACTORY/10.TXT": level("Ten"), "FACTORY/A.TXT": level("  Spaces ; comment"),
    "FACTORY/2.TXT": level("A name that is far too long"), "FACTORY/README.MD": b"name  Not a level",
    "FACTORY/SUB.TXT/X.TXT": level("In a folder"), "OTHER.TXT": level("In the root"),
    "FACTORY/EMPTY.TXT": b"", "FACTORY/NONAME.TXT": b"names  x\nname\nmap", "FACTORY/LAST.TXT": b"name  No line end",
}
want = [w + content(mixed[f"FACTORY/{w.split('|')[0]}.TXT"]) for w in
        ("10|Ten", "2|A name that is far", "A|Spaces", "B|Bee", "EMPTY|", "LAST|No line end", "NONAME|")] + ["Ok 7"]
fat16 = image("mixed", mixed, fs="fat16", lfn=True, decoys=True)
expect("order, other files, odd names", run(fat16), want)
expect("no partition table", run(image("super", mixed, fs="fat16", mbr=False)), want)

many = {f"FACTORY/{n:02d}.TXT": level(f"Level {n}") for n in reversed(range(1, 41))}
expect("40 files: the first 32 by name", run(image("many", many, fs="fat16")),
       [f"{n:02d}|Level {n}" + content(level(f"Level {n}")) for n in range(1, 33)] + ["Ok 32"])
long = (level("In pieces") + bytes(range(256)) * 8)[:2048]
expect("a file in 4 pieces", run(image("pieces", {"FACTORY/P.TXT": long}, fs="fat16", spc=1, fragment=4)), ["P|In pieces" + content(long), "Ok 1"])
expect("a file over 2 KB", run(image("over", {"FACTORY/P.TXT": long + b";"}, fs="fat16")), ["P|In pieces|TooLong", "Ok 1"])

expect("no card", run("none"), ["NoCard 0"])
expect("no folder", run(image("nofolder", {"GAMES/X.TXT": b"x"}, fs="fat16")), ["NoFolder 0"])
expect("an empty folder", run(image("nolevels", {"FACTORY/": None}, fs="fat16")), ["NoLevels 0"])
blank = work / "blank.img"
blank.write_bytes(bytes(512 * 64))
expect("a blank card", run(blank), ["Unreadable 0"])
for mbr in (True, False):
    exfat = work / "exfat.img"
    fatimg.make_exfat_stub(str(exfat), mbr)
    expect(f"exFAT{'' if mbr else ', no partition table'}", run(exfat), ["ExFat 0"])

# The card pulled out after every possible number of reads: always NoCard, never a wrong name.
bad, reads = [], 0
while reads < 500:
    got = run(fat16, str(reads))
    if got == want:
        break
    if got[-1] != "NoCard 0" or got[:-1] != want[:len(got) - 1]:
        bad.append((reads, got))
    reads += 1
expect(f"pulled out after 0 to {reads - 1} reads", (bad, reads > 5, reads < 500), ([], True, True))

sys.exit(f"{failed} failed" if failed else 0)
