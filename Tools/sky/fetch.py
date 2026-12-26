#!/usr/bin/env python3
"""Downloads the sky's raw sources into ~/Dev/sky-sources (about 200 MB, outside the repository).

    python3 Tools/sky/fetch.py

All are free to use with credit; see SourceArt/Environment/Sky/README.md for the licences.
"""

import hashlib
import pathlib
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
import skylib

NASA = "https://assets.science.nasa.gov/content/dam/science/cds/svs/a000000"
D3 = "https://raw.githubusercontent.com/ofrohn/d3-celestial/master"
FILES = {
    "milkyway_2020_8k.exr": f"{NASA}/a004800/a004851/milkyway_2020_8k.exr",
    "lroc_color_16bit_srgb_4k.tif": f"{NASA}/a004700/a004720/lroc_color_16bit_srgb_4k.tif",
    "ldem_4_uint.tif": f"{NASA}/a004700/a004720/ldem_4_uint.tif",
    "stars.6.json": f"{D3}/data/stars.6.json",
    "constellations.lines.json": f"{D3}/data/constellations.lines.json",
    "constellations.json": f"{D3}/data/constellations.json",
    "d3-celestial-LICENSE.txt": f"{D3}/LICENSE",
}

if __name__ == "__main__":
    skylib.SOURCES.mkdir(parents=True, exist_ok=True)
    sums = []
    for name, url in FILES.items():
        path = skylib.SOURCES / name
        if not path.exists():
            print("downloading", name, flush=True)
            part = path.with_suffix(path.suffix + ".part")
            subprocess.run(["curl", "-fL", "--retry", "3", "-C", "-", "-sS", "-o", str(part), url], check=True)
            part.rename(path)
        sums.append(f"{hashlib.sha256(path.read_bytes()).hexdigest()}  {name}  {path.stat().st_size}")
    print("\n".join(sums))
