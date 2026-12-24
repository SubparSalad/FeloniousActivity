#!/usr/bin/env python3
"""Says which files of a built page were never downloaded. Tools/build-prototype.sh ends with it.

Sounds, pictures, music and fonts come through Git LFS. Where "git lfs pull" hasn't run, each is
a few lines of text that stand in for the real file, and the build copies those into the page.
The page still opens: it plays made-up tones, and it quietly writes in whatever font the phone
has, so nothing looks broken to whoever built it. This is the one place that says so.

It only warns, and always ends with 0: GitHub's checks build without these files on purpose.

Usage: python3 never-downloaded.py <built web folder>
"""

import sys
from pathlib import Path

STAND_IN = b"version https://git-lfs"   # how Git LFS's few lines begin
LONGEST_STAND_IN = 1024                 # they are about 130 bytes; a real sound or font is far more
# The folder, what its files are called, and what the page does without them.
KNOWN = (
    ("sounds", "sounds", "so it plays made-up tones in their place"),
    ("fonts", "fonts", "so it writes in whatever font the phone has"),
)


def stand_ins(page: Path) -> list[str]:
    """The files of the page that are only Git LFS's stand-in, by name from the page's top."""
    found = []
    for path in sorted(page.rglob("*")):
        if not path.is_file() or path.stat().st_size > LONGEST_STAND_IN:
            continue
        with path.open("rb") as file:
            if file.read(len(STAND_IN)) == STAND_IN:
                found.append(path.relative_to(page).as_posix())
    return found


def warning(names: list[str]) -> str:
    """What to say about them: nothing when none is missing."""
    if not names:
        return ""
    lines = ["", "WARNING: files of this page were never downloaded. To get them, run: git lfs pull  (then build again)"]
    rest = list(names)
    for folder, called, then in KNOWN:
        here = [name for name in rest if name.startswith(folder + "/")]
        rest = [name for name in rest if name not in here]
        if here:
            lines.append(f"  {called}: {len(here)}, {then}")
    if rest:
        lines.append(f"  others: {len(rest)}, such as {rest[0]}, so it goes without them")
    return "\n".join(lines) + "\n"


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__.strip().splitlines()[-1], file=sys.stderr)
        return 0
    page = Path(sys.argv[1])
    if not page.is_dir():
        print(f"\nWARNING: {page} isn't a folder, so nobody looked for files that were never downloaded.", file=sys.stderr)
        return 0
    sys.stderr.write(warning(stand_ins(page)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
