"""Tests for Tools/make-favicon.py: the drawings in the repository are the script's, and the set fits what browsers ask for.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests -p 'test_make_favicon.py'
"""

import importlib.util
import re
import struct
import unittest
import xml.etree.ElementTree as ElementTree
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
SPEC = importlib.util.spec_from_file_location("make_favicon", ROOT / "Tools/make-favicon.py")
favicon = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(favicon)

DRAWN = {"icon-16": favicon.small(False), "icon": favicon.small(True), "icon-large": favicon.large()}


class Drawings(unittest.TestCase):
    def test_the_files_are_what_the_script_draws(self):
        self.assertEqual(sorted(file.stem for file in favicon.OUT.glob("*.svg")), sorted(DRAWN))
        for name, drawing in DRAWN.items():
            self.assertEqual((favicon.OUT / f"{name}.svg").read_text(encoding="utf-8"), drawing, f"{name}: run python3 Tools/make-favicon.py")

    def test_every_drawing_opens_and_needs_nothing_from_outside(self):
        for name, drawing in {**DRAWN, "apple": favicon.large(0), "maskable": favicon.large(0, 0.84)}.items():
            ids = {element.get("id") for element in ElementTree.fromstring(drawing).iter()}
            self.assertLessEqual(set(re.findall(r"url\(#([\w-]+)\)", drawing)), ids, name)
            self.assertNotRegex(drawing, r"<image|<text|href=", name)

    def test_the_tab_icon_stays_small(self):
        self.assertLess(len(DRAWN["icon"]), 4096)


class TheSet(unittest.TestCase):
    def test_the_ico_file_points_at_each_picture(self):
        pictures = {16: b"sixteen", 32: b"thirty-two", 48: b"forty-eight"}
        made = favicon.ico(pictures)
        self.assertEqual(struct.unpack("<HHH", made[:6]), (0, 1, 3))
        for i, (size, png) in enumerate(pictures.items()):
            wide, high, _, _, _, bits, length, at = struct.unpack("<BBBBHHII", made[6 + 16 * i:22 + 16 * i])
            self.assertEqual((wide, high, bits, made[at:at + length]), (size, size, 32, png))

    def test_the_page_lines_use_relative_addresses(self):
        # The same lines go on the website and on a private preview, which lives in a folder of its own.
        addresses = re.findall(r'href="([^"]+)"', favicon.TAGS) + [icon["src"] for icon in favicon.MANIFEST["icons"]]
        self.assertEqual(len(addresses), 7)
        for address in addresses:
            self.assertRegex(address, r"^[\w-]+\.\w+$")


if __name__ == "__main__":
    unittest.main()
