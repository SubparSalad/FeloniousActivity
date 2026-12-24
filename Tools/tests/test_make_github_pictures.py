"""Tests for Tools/make-github-pictures.py and for the front page's banner: the share picture is the size GitHub takes,
with the name inside the middle. The banner comes from Tools/draw-banner.py, which needs Blender, so here only its
finished files are looked at.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests -p 'test_make_github_pictures.py'

The share picture needs fontTools, the files from Git LFS and a browser. The banner's files are in Git LFS as well.
Those tests are skipped where any of it is missing, as in GitHub's checks, which don't fetch from LFS.
"""

import contextlib
import importlib.util
import io
import struct
import sys
import tempfile
import unittest
from unittest import mock
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "Tools"))     # make-store-art.py imports from Tools/


def load(script):
    spec = importlib.util.spec_from_file_location(script.replace("-", "_"), ROOT / "Tools" / f"{script}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


pictures = load("make-github-pictures")

FONTS = [ROOT / "SourceArt/Marketing/Fonts/Archivo-Variable.ttf"]
NEEDS_FONTS = unittest.skipUnless(importlib.util.find_spec("fontTools") and all(font.stat().st_size >= 1000 for font in FONTS),
                                  "needs fontTools and the fonts from Git LFS")


BANNERS = {"banner.webp": (2560, 640), "banner-narrow.webp": (1440, 640)}


def fetched(path) -> bool:
    """Whether the file itself is here, not only its place in Git LFS."""
    return path.exists() and not path.read_bytes().startswith(b"version https://git-lfs")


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


class Options(unittest.TestCase):
    def ask(self, *options):
        """What the script returns and prints when it's run with these options. Fails if it starts to draw."""
        said = io.StringIO()
        with mock.patch.object(sys, "argv", ["make-github-pictures.py", *options]), contextlib.redirect_stdout(said), \
                mock.patch.object(pictures, "png", lambda *_: self.fail(f"{options} drew a picture")):
            return pictures.main(), said.getvalue()

    def test_help_says_how_to_run_it_and_draws_nothing(self):
        for option in ("--help", "-h"):
            code, said = self.ask(option)
            self.assertEqual(code, 0, option)
            for part in ("make-github-pictures.py --share", "Saved/GitHub/share-picture.png", "Tools/draw-banner.py"):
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
