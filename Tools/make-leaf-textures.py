#!/usr/bin/env python3
"""Draws the cannabis leaflet's veins for the plant's leaf material.

    python3 Tools/make-leaf-textures.py

Writes T_Leaf_Detail.png and T_Leaf_Normal.png into SourceArt/Growing/. Across a picture's width a
leaflet runs from its base to its tip; down its height, from one edge through the midrib to the other
(the UVs Tools/make-demo-plant.py gives every leaflet). The detail picture doesn't color the leaf:
it says how much lighter or darker each spot is than the leaf's own color, at half value (128 is
"as it is"), so one picture serves healthy, sick, burnt and dead leaves. It needs numpy.
"""

from __future__ import annotations

import argparse
import struct
import zlib
from pathlib import Path

import assetlog
import meshkit   # first: it says how to install numpy if it is missing
from meshkit import np

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "SourceArt" / "Growing"
TOOL_NAME = "Tools/make-leaf-textures.py"
MADE = "2026-12-26"
WIDE, HIGH = 512, 256
SIDE_VEINS = 9
VEIN_RUN = 0.17      # how far toward the tip a side vein travels on its way to the edge


def png(path: Path, rgb: np.ndarray) -> None:
    raw = b"".join(b"\0" + row.tobytes() for row in np.clip(rgb + 0.5, 0, 255).astype(np.uint8))

    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", rgb.shape[1], rgb.shape[0], 8, 2, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def noise(rng, cells_across: int, cells_down: int) -> np.ndarray:
    """Smooth random blotches, -1 to 1."""
    grid = rng.uniform(-1, 1, (cells_down + 1, cells_across + 1))
    x, y = np.linspace(0, cells_across - 1e-6, WIDE), np.linspace(0, cells_down - 1e-6, HIGH)
    x0, y0 = x.astype(int), y.astype(int)
    fx, fy = x - x0, (y - y0)[:, None]
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    top = grid[y0][:, x0] * (1 - fx) + grid[y0][:, x0 + 1] * fx
    low = grid[y0 + 1][:, x0] * (1 - fx) + grid[y0 + 1][:, x0 + 1] * fx
    return top * (1 - fy) + low * fy


def line(distance: np.ndarray, width) -> np.ndarray:
    return np.exp(-(distance / width) ** 2)


def textures():
    rng = np.random.default_rng(420)
    u = np.linspace(0, 1, WIDE)[None, :].repeat(HIGH, 0)
    v = np.linspace(-1, 1, HIGH)[:, None].repeat(WIDE, 1)      # -1 and 1 are the leaf's edges
    out = np.abs(v)

    midrib = line(v, 0.085 * (1 - 0.75 * u))
    side = np.zeros_like(u)
    for k in range(SIDE_VEINS):
        start = 0.03 + 0.092 * k
        # each runs from the midrib out and forward to a tooth, bending toward the tip as it goes
        path = start + VEIN_RUN * (out ** 1.25)
        side = np.maximum(side, line(u - path, 0.0065 * (1 - 0.55 * out)) * (1 - 0.6 * out ** 3))
    fine = line(np.sin((u * 46 - out * 9) * np.pi), 0.22) * (1 - side) * 0.35

    bright = 1.0 + 0.13 * noise(rng, 9, 5) + 0.07 * noise(rng, 40, 20) + 0.04 * noise(rng, 150, 75)
    bright *= 1.0 - 0.16 * line(out - 1.0, 0.16)                 # a darker edge
    veins = np.maximum(midrib, 0.8 * side)
    rgb = np.stack([bright + veins * 0.75 + fine * 0.12,
                    bright + veins * 0.62 + fine * 0.10,
                    bright + veins * 0.25 + fine * 0.04], axis=2)

    # height: veins are pressed in from above, and the blade swells a little between them
    height = -1.0 * midrib - 0.7 * side - 0.18 * fine + 0.3 * noise(rng, 26, 13) * (1 - veins)
    dy, dx = np.gradient(height)
    strength = 3.2
    normal = np.stack([-dx * strength, -dy * strength, np.ones_like(height)], axis=2)
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    return rgb * 127.5, (normal * 0.5 + 0.5) * 255


def main() -> None:
    argparse.ArgumentParser(description="Draws the leaf textures for the plant.").parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    detail, normal = textures()
    png(OUT / "T_Leaf_Detail.png", detail)
    png(OUT / "T_Leaf_Normal.png", normal)
    rows = [r for r in assetlog.read_rows() if r.get("Tool") != TOOL_NAME]
    for name, what in (("T_Leaf_Detail", "The veins and blotches on a cannabis leaflet, as lighter and darker"),
                       ("T_Leaf_Normal", "The leaflet's pressed-in veins, for the light to catch")):
        rows.append({"File": f"SourceArt/Growing/{name}.png", "Kind": "Texture", "Tool": TOOL_NAME,
                     "Model": "Drawn in code, no AI service", "Prompt": what,
                     "Settings": f"{WIDE} x {HIGH} pixels; base to tip across, edge to edge down",
                     "Date": MADE, "Plan": "Free", "GenerationId": "recipe 1", "Status": "Try",
                     "Notes": "4. One plant that changes every day (#253)"})
    assetlog.write_rows(rows)
    print(f"Wrote T_Leaf_Detail.png and T_Leaf_Normal.png ({WIDE} x {HIGH}) under SourceArt/Growing/.")


if __name__ == "__main__":
    main()
