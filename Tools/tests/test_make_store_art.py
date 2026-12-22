"""Tests for Tools/make-store-art.py: the drawings are the size Steam wants, and carry no words but the name.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib.util
import re
import sys
import unittest
import xml.etree.ElementTree as ElementTree
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
SPEC = importlib.util.spec_from_file_location("make_store_art", ROOT / "Tools/make-store-art.py")
art = importlib.util.module_from_spec(SPEC)
sys.modules["make_store_art"] = art
SPEC.loader.exec_module(art)

DRAWINGS = {(folder.name, file.stem): file for folder in sorted(art.OUT.iterdir()) if folder.is_dir() for file in sorted(folder.glob("*.svg"))}


class Drawings(unittest.TestCase):
    def test_every_idea_has_every_size(self):
        for idea in {idea for idea, _ in DRAWINGS} | set(art.IDEAS):
            for name, size in {**art.CAPSULES, "icon": (art.ICON, art.ICON)}.items():
                svg = ElementTree.parse(DRAWINGS[idea, name]).getroot()
                self.assertEqual((int(svg.get("width")), int(svg.get("height"))), size, f"{idea}/{name}")
            for name in ("logo", "logo-one-color"):
                self.assertEqual(ElementTree.parse(DRAWINGS[idea, name]).getroot().get("width"), str(art.LOGO_WIDE), f"{idea}/{name}")

    def test_no_words_and_nothing_from_outside(self):
        # Steam allows only the game's name on a capsule, and a letter that needs a font can turn into another one.
        for key, file in DRAWINGS.items():
            tags = {element.tag.split("}")[1] for element in ElementTree.parse(file).iter() if isinstance(element.tag, str)}
            self.assertFalse(tags & {"text", "tspan", "image", "foreignObject", "use", "script"}, key)
            self.assertNotIn("href", file.read_text(encoding="utf-8"), key)

    def test_the_store_page_asks_for_the_same_sizes(self):
        page = (ROOT / "docs/marketing/steam-store-page.md").read_text(encoding="utf-8")
        for name, (w, h) in art.CAPSULES.items():
            self.assertIn(f"| {name.capitalize()} capsule | {w} x {h} |", page)


class Circle(unittest.TestCase):
    def test_both_halves_meet(self):
        # An arc whose ends are a hair too close for its radius bulges, and moved the lens five pixels.
        for r in (254.16, 0.04 + 99.99, 33.333, 197.12):
            numbers = [float(v) for v in re.findall(r"-?\d+(?:\.\d+)?", art.circle(500.0, 500.0, r))]
            radius, across, back = numbers[2], numbers[7], numbers[14]
            self.assertAlmostEqual(across, 2 * radius, places=6)
            self.assertAlmostEqual(back, -across, places=6)


if __name__ == "__main__":
    unittest.main()
