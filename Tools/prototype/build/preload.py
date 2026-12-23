#!/usr/bin/env python3
"""Tells a phone about every script the title screen needs, all at once.

A browser learns of a module only when the one that imports it has arrived, so on a slow
connection the page waited for one script after another. This adds a line for each to the
built page's index.html: main.js, everything it imports, and the game's own sim.mjs, which
core.js asks for by name. The browser fetches them side by side and runs them as before.

Usage: preload.py <built web folder>    (Tools/build-prototype.sh runs it)
"""

import posixpath
import re
import sys
from pathlib import Path

# "import x from './a.js'", "export { y } from './b.js'" and "import './c.js'", over lines too.
IMPORT = re.compile(r"""^\s*(?:import|export)\s+(?:[^;'"]*?\bfrom\s*)?['"](\.\.?/[^'"]+)['"]""", re.M)
SCRIPT = re.compile(r'<script type="module" src="([^"]+)"></script>')
BY_NAME = ["sim.mjs"]  # loaded with import() by a name built at run time


def modules(folder, starts):
    """The scripts in the order they're met, each once. A path that isn't there is left out."""
    seen, queue = [], list(starts)
    while queue:
        name = queue.pop(0)
        if name in seen or not (folder / name).is_file():
            continue
        seen.append(name)
        if name.endswith(".js"):
            for path in IMPORT.findall((folder / name).read_text(encoding="utf-8")):
                queue.append(posixpath.normpath(posixpath.join(posixpath.dirname(name), path)))
    return seen


def main():
    folder = Path(sys.argv[1])
    page = folder / "index.html"
    html = page.read_text(encoding="utf-8")
    starts = SCRIPT.findall(html)
    if not starts or "</head>" not in html:
        sys.exit(f"{page}: no module script or no </head>, so nothing can be preloaded.")
    found = modules(folder, starts + BY_NAME)
    missing = [name for name in BY_NAME if name not in found]
    if missing:
        sys.exit(f"{folder}: {', '.join(missing)} is missing, so the page is not whole.")
    links = "".join(f'<link rel="modulepreload" href="{name}">\n' for name in found)
    page.write_text(html.replace("</head>", links + "</head>", 1), encoding="utf-8")


if __name__ == "__main__":
    main()
