#!/usr/bin/env python3
"""Knows which letters the game's fonts can draw.

The fonts are in Git LFS, so a check on GitHub can't open them. SourceArt/UI/Fonts/letters.json is what they
hold, written down: every letter's number, with the font file's fingerprint, so an old list can't pass for a
new font. Tools/check-text.py reads it.

Usage, after adding or changing a font (works in fish and bash):
  python3 Tools/fontkit.py                    write letters.json again
  python3 Tools/fontkit.py "ąćę Привет ₽"     which of these letters each font is missing

Only the Python standard library is used.
"""

import argparse
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FONTS = ROOT / "SourceArt/UI/Fonts"
LETTERS = FONTS / "letters.json"


def fingerprint(path):
    """The font file's SHA-256, also where Git LFS has left only a pointer to it."""
    data = path.read_bytes()
    pointer = re.match(rb"version https://git-lfs\S*\noid sha256:([0-9a-f]{64})\n", data)
    return pointer[1].decode() if pointer else hashlib.sha256(data).hexdigest()


def read_letters(path):
    """The number of every letter a .ttf can draw, from its "cmap" table (formats 4 and 12, which hold them all)."""
    data = path.read_bytes()
    tables = {data[at:at + 4]: struct.unpack(">I", data[at + 8:at + 12])[0]
              for at in range(12, 12 + 16 * struct.unpack(">H", data[4:6])[0], 16)}
    cmap, letters = tables[b"cmap"], set()
    for i in range(struct.unpack(">H", data[cmap + 2:cmap + 4])[0]):
        start = cmap + struct.unpack(">I", data[cmap + 8 + 8 * i:cmap + 12 + 8 * i])[0]
        kind = struct.unpack(">H", data[start:start + 2])[0]
        if kind == 12:
            for group in range(struct.unpack(">I", data[start + 12:start + 16])[0]):
                first, last, glyph = struct.unpack(">III", data[start + 16 + 12 * group:start + 28 + 12 * group])
                letters.update(range(first + (glyph == 0), last + 1))       # glyph 0 is the empty box
        elif kind == 4:
            count = struct.unpack(">H", data[start + 6:start + 8])[0] // 2
            column = lambda n: struct.unpack(f">{count}H", data[start + n:start + n + 2 * count])
            last, first, delta, offset = column(14), column(16 + 2 * count), column(16 + 4 * count), column(16 + 6 * count)
            for part in range(count):
                for letter in range(first[part], min(last[part], 0xFFFE) + 1):
                    glyph = letter
                    if offset[part]:
                        at = start + 16 + 6 * count + 2 * part + offset[part] + 2 * (letter - first[part])
                        glyph = struct.unpack(">H", data[at:at + 2])[0]
                        if not glyph:
                            continue
                    if (glyph + delta[part]) & 0xFFFF:
                        letters.add(letter)
    return letters


def write_ranges(letters):
    """{0x20, 0x21, 0x22, 0xA0} -> "20-22 A0" """
    ranges = []
    for letter in sorted(letters):
        if ranges and letter == ranges[-1][1] + 1:
            ranges[-1][1] = letter
        else:
            ranges.append([letter, letter])
    return " ".join(f"{first:X}" if first == last else f"{first:X}-{last:X}" for first, last in ranges)


def read_ranges(text):
    letters = set()
    for part in text.split():
        first, _, last = part.partition("-")
        letters.update(range(int(first, 16), int(last or first, 16) + 1))
    return letters


def load():
    """Each font's letters from letters.json, and what's wrong with the list, if anything."""
    try:
        listed = json.loads(LETTERS.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}, ["SourceArt/UI/Fonts/letters.json, the list of letters each font has, is missing or damaged. Ask Claude to run: "
                    "python3 Tools/fontkit.py"]
    files = {path.name: fingerprint(path) for path in FONTS.glob("*.ttf")}
    wrong = [f"SourceArt/UI/Fonts/{name}: letters.json was made from another version of it, or doesn't have it. Ask Claude to run: "
             "python3 Tools/fontkit.py" for name in sorted(files) if listed.get(name, {}).get("sha256") != files[name]]
    wrong += [f"SourceArt/UI/Fonts/letters.json lists {name}, which isn't there. Ask Claude to run: python3 Tools/fontkit.py"
              for name in sorted(set(listed) - set(files))]
    return {name: read_ranges(font["letters"]) for name, font in listed.items()}, wrong


def main():
    parser = argparse.ArgumentParser(description="Know which letters the game's fonts can draw.")
    parser.add_argument("letters", nargs="*", help="say which of these letters each font is missing. Without any, write letters.json again")
    options = parser.parse_args()
    if options.letters:
        fonts, wrong = load()
        if not fonts:
            print("\n".join(wrong))
            return 1
        for name, letters in fonts.items():
            missing = "".join(dict.fromkeys(letter for letter in "".join(options.letters) if ord(letter) not in letters))
            print(f"  {name}: {'has them all' if not missing else 'is missing ' + ' '.join(missing)}")
        return 0
    fonts = sorted(FONTS.glob("*.ttf"))
    if any(path.stat().st_size < 1000 for path in fonts):
        print("The fonts aren't downloaded. Run: git lfs pull --include SourceArt/UI/Fonts")
        return 1
    listed = {path.name: {"sha256": fingerprint(path), "letters": write_ranges(read_letters(path))} for path in fonts}
    LETTERS.write_text(json.dumps(listed, indent=1) + "\n", encoding="utf-8")
    print(f"Wrote {LETTERS.relative_to(ROOT)}: {len(fonts)} fonts.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
