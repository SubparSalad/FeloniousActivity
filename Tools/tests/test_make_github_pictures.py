"""Tests for Tools/make-github-pictures.py: the pictures are the right size, need no font and nothing from outside,
their words can be read, and the files in docs/pictures/ are the ones the script draws now. The banner comes from
Tools/draw-banner.py, which needs Blender, so here only its finished files are looked at.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests -p 'test_make_github_pictures.py'

Drawing a word needs fontTools and the fonts from Git LFS, and the PNG needs a browser too. The banner's files are in
Git LFS as well. Those tests are skipped where any of it is missing, as in GitHub's checks, which don't fetch from LFS.
"""

import contextlib
import importlib.util
import io
import re
import struct
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ElementTree
from unittest import mock
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "Tools"))     # make-style-sheet.py reads its tables with tablekit.py


def load(script):
    spec = importlib.util.spec_from_file_location(script.replace("-", "_"), ROOT / "Tools" / f"{script}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


pictures = load("make-github-pictures")
contrast = load("make-style-sheet").contrast      # WCAG's, the same one the game's own colors are checked with

WORDS = ["Playable", "Tested", "Planned", "Now", "Next", "Later", "Done"]
LABELS = [f"label-{word.lower()}.svg" for word in WORDS]
SVG = "{http://www.w3.org/2000/svg}"
FONTS = [pictures.LABEL_FONT, ROOT / "SourceArt/Marketing/Fonts/Archivo-Variable.ttf"]
NEEDS_FONTS = unittest.skipUnless(importlib.util.find_spec("fontTools") and all(font.stat().st_size >= 1000 for font in FONTS),
                                  "needs fontTools and the fonts from Git LFS")


BANNERS = {"banner.webp": (2560, 640), "banner-narrow.webp": (1280, 640)}


def fetched(path) -> bool:
    """Whether the file itself is here, not only its place in Git LFS."""
    return path.exists() and not path.read_bytes().startswith(b"version https://git-lfs")


def committed(name) -> str:
    return (pictures.OUT / name).read_text(encoding="utf-8")


class Drawings(unittest.TestCase):
    def test_the_script_draws_the_seven_labels(self):
        self.assertEqual(sorted(pictures.FILES), sorted(LABELS))

    def test_sizes(self):
        for name in LABELS:
            label = ElementTree.fromstring(committed(name))
            self.assertEqual((label.get("height"), label.get("viewBox")), ("22", f"0 0 {label.get('width')} 22"), name)

    def test_each_label_has_its_word_as_title(self):
        for word, name in zip(WORDS, LABELS):
            self.assertEqual(ElementTree.fromstring(committed(name)).find(f"{SVG}title").text, word, name)

    def test_no_words_that_need_a_font_and_nothing_from_outside(self):
        for name in pictures.FILES:
            text = committed(name)
            tags = {element.tag.removeprefix(SVG) for element in ElementTree.fromstring(text).iter()}
            self.assertFalse(tags & {"text", "tspan", "image", "foreignObject", "use", "script", "style"}, name)
            self.assertNotIn("href", text, name)
            self.assertIsNone(re.search(r"url\((?!#)", text), name)      # every fill and filter points inside the file
            self.assertEqual(re.findall(r"https?://[^\"' <]+", text), ["http://www.w3.org/2000/svg"], name)


class Banner(unittest.TestCase):
    def test_the_front_page_shows_both_and_says_what_is_on_them(self):
        page = (ROOT / "README.md").read_text(encoding="utf-8")
        top = page[:page.index("# Felonious Activity")]
        self.assertIn('<source media="(max-width: 700px)" srcset="docs/pictures/banner-narrow.webp">', top)
        self.assertRegex(top, '<img src="docs/pictures/banner.webp" width="100%" alt="[^"]{40,}">')

    @unittest.skipUnless(all(fetched(pictures.OUT / name) for name in BANNERS), "needs the banner's files from Git LFS")
    def test_sizes_and_see_through_corners(self):
        for name, size in BANNERS.items():
            data = (pictures.OUT / name).read_bytes()
            self.assertEqual((data[:4], data[8:16]), (b"RIFF", b"WEBPVP8X"), name)
            self.assertTrue(data[20] & 0x10, f"{name} has no see-through part, so its corners aren't round")
            self.assertEqual(tuple(int.from_bytes(data[at:at + 3], "little") + 1 for at in (24, 27)), size, name)
            self.assertLess(len(data), 400_000, f"{name} makes the front page slow, and every visit counts against Git LFS")


class Labels(unittest.TestCase):
    def paint(self, name):
        """The letters' color, the pill's, and the color of the pill's edge."""
        label = ElementTree.fromstring(committed(name))
        pill = label.find(f"{SVG}rect")
        return label.find(f"{SVG}path").get("fill"), pill.get("fill"), pill.get("stroke")

    def test_the_words_can_be_read(self):
        for name in LABELS:
            letters, pill, _ = self.paint(name)
            self.assertGreaterEqual(contrast(letters, pill), 4.5, name)      # WCAG 2.2 AA for small text

    def test_each_pill_stands_out_on_a_white_page_and_on_a_dark_one(self):
        for name in LABELS:
            edge = self.paint(name)[2]
            for page in ("#ffffff", "#0d1117"):                              # GitHub's light and dark
                self.assertGreaterEqual(contrast(edge, page), 3, f"{name} on {page}")   # WCAG's least for shapes

    def test_the_colors_say_how_far_along_it_is(self):
        color = pictures.colors()
        fills = dict(zip(WORDS, ("Amber", "Good", "Quiet", "Amber", "Good", "Quiet", "Good")))
        for word, name in zip(WORDS, LABELS):
            self.assertEqual(self.paint(name)[:2], (color["Ink"], color[fills[word]]), name)


class Committed(unittest.TestCase):
    def same(self, name):
        self.assertTrue(committed(name) == pictures.FILES[name](),
                        f"{name} is out of date. Run python3 Tools/make-github-pictures.py and commit it.")

    @NEEDS_FONTS
    def test_the_labels_are_the_ones_the_script_draws(self):
        for name in LABELS:
            with self.subTest(name):
                self.same(name)


class Options(unittest.TestCase):
    def ask(self, *options):
        """What the script returns and prints when it's run with these options. Fails if it starts to draw."""
        said = io.StringIO()
        with mock.patch.object(sys, "argv", ["make-github-pictures.py", *options]), contextlib.redirect_stdout(said), \
                mock.patch.object(pictures, "FILES", {"label-now.svg": lambda: self.fail(f"{options} drew a picture")}):
            return pictures.main(), said.getvalue()

    def test_help_says_how_to_run_it_and_draws_nothing(self):
        for option in ("--help", "-h"):
            code, said = self.ask(option)
            self.assertEqual(code, 0, option)
            for part in ("make-github-pictures.py --share", "docs/pictures/label-playable.svg", "Saved/GitHub/share-picture.png", "Tools/draw-banner.py"):
                self.assertIn(part, said, option)

    def test_a_wrong_option_stops_it_before_it_draws(self):
        with self.assertRaises(SystemExit) as stopped:
            self.ask("--png")
        self.assertIn("--png", str(stopped.exception))


@NEEDS_FONTS
@unittest.skipUnless(fetched(pictures.SHARE_SCENE), "needs the scene behind the name from Git LFS")
class SharePicture(unittest.TestCase):
    def test_the_name_is_inside_the_middle(self):
        d = pictures.share()
        self.assertEqual((d.w, d.h), (1280, 640))
        x, y, wide, high = d.name_box
        self.assertTrue(d.w * 0.1 <= x and x + wide <= d.w * 0.9, (x, wide))
        self.assertTrue(d.h * 0.1 <= y and y + high <= d.h * 0.9, (y, high))
        self.assertNotIn("<text", pictures.file(d))

    @unittest.skipUnless(pictures.browser(), "needs Chromium or Chrome")
    def test_the_png_is_one_github_takes(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "share-picture.png"
            size = pictures.png(pictures.share(), path)
            data = path.read_bytes()
        self.assertEqual((data[:4], struct.unpack(">II", data[16:24])), (b"\x89PNG", (1280, 640)))
        self.assertLess(size, 1_000_000)


if __name__ == "__main__":
    unittest.main()
