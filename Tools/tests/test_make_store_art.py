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

DRAWINGS = {(idea, file.stem): file for idea in art.IDEAS for file in sorted(art.folder_of(idea).glob("*.svg"))}


def size_of(idea, name):
    svg = ElementTree.parse(DRAWINGS[idea, name]).getroot()
    return int(svg.get("width")), int(svg.get("height"))


class Drawings(unittest.TestCase):
    def test_every_idea_has_every_size(self):
        for idea in art.IDEAS:
            for name, size in {**art.CAPSULES, "icon": (art.ICON, art.ICON)}.items():
                self.assertEqual(size_of(idea, name), size, f"{idea}/{name}")
            for name in ("logo", "logo-one-color"):
                self.assertEqual(size_of(idea, name)[0], art.LOGO_WIDE, f"{idea}/{name}")

    def test_the_chosen_logo_has_the_library_pictures_and_the_page_background(self):
        for name, size in art.LIBRARY.items():
            self.assertEqual(size_of(art.CHOSEN, name), size, name)

    def test_only_the_library_capsule_of_those_has_the_name(self):
        # Steam wants no words on the hero or behind the page. #5a9bff is the blue end of the name's paint.
        for name, named in (("library-capsule", True), ("library-hero", False), ("page-background", False)):
            self.assertEqual("#5a9bff" in DRAWINGS[art.CHOSEN, name].read_text(encoding="utf-8"), named, name)

    def test_the_ideas_not_chosen_are_kept_apart(self):
        self.assertEqual(sorted(folder.name for folder in art.OUT.iterdir() if folder.is_dir()), sorted([art.CHOSEN, art.NOT_CHOSEN]))
        for idea in art.IDEAS:
            self.assertTrue(art.folder_of(idea).with_suffix(".png").is_file(), idea)
        self.assertIn("not chosen", (art.OUT / art.NOT_CHOSEN / "README.md").read_text(encoding="utf-8"))

    def test_every_font_is_where_the_script_looks_with_its_license(self):
        fonts = re.findall(r'face\("([^"]+\.ttf)"', (ROOT / "Tools/make-store-art.py").read_text(encoding="utf-8"))
        self.assertEqual(len(set(fonts)), len(art.IDEAS))
        for font in fonts:
            self.assertTrue((art.FONTS / font).is_file(), font)
            self.assertTrue((art.FONTS / f"{font.rsplit('-', 1)[0]}-License.txt").is_file(), font)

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
        for name, (w, h) in art.LIBRARY.items():
            self.assertRegex(page, rf"\| {name.replace('-', ' ').capitalize()}( \(optional\))? \| {w} x {h} \|")


class SafeArea(unittest.TestCase):
    def test_the_eye_and_fingers_stay_where_steam_never_crops(self):
        (w, h), (safe_w, safe_h) = art.LIBRARY["library-hero"], art.SAFE
        d = art.Drawing(w, h, "")
        art.scene_blinds(d, "library-hero")     # needs no fonts, because the hero has no name
        left, top, right, bottom = d.seen_at
        self.assertGreaterEqual(left, (w - safe_w) / 2)
        self.assertGreaterEqual(top, (h - safe_h) / 2)
        self.assertLessEqual(right, (w + safe_w) / 2)
        self.assertLessEqual(bottom, (h + safe_h) / 2)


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
