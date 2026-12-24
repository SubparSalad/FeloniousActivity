#!/usr/bin/env python3
"""Writes parts.js: the list of the page's parts, made from the files in parts/.

A browser can't look into a folder, so the list is made when the page is built. A new
screen is then a new file in parts/, and no list in the repository to add it to, so two
jobs that each add one never touch the same line (web/registry.js says what a part is).

Usage: parts.py <built web folder>    (Tools/build-prototype.sh runs it)
"""

import sys
from pathlib import Path


def listing(folder: Path) -> str:
    """The text of parts.js for a built web folder: every .js file in its parts/, by name."""
    names = sorted(path.name for path in (folder / "parts").glob("*.js"))
    lines = ["// Made by Tools/prototype/build/parts.py from the files in parts/. Not in the repository."]
    lines += [f"import p{at} from './parts/{name}';" for at, name in enumerate(names)]
    lines.append(f"export default [{', '.join(f'p{at}' for at in range(len(names)))}];")
    return "\n".join(lines) + "\n"


def main() -> None:
    if len(sys.argv) != 2:
        sys.exit("Usage: parts.py <built web folder>")
    folder = Path(sys.argv[1])
    (folder / "parts.js").write_text(listing(folder), encoding="utf-8")


if __name__ == "__main__":
    main()
