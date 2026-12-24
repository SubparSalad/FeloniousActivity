"""Tests for the build's last word: which of the page's files were never downloaded."""

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOL = Path(__file__).resolve().parent.parent / "prototype" / "build" / "never-downloaded.py"
# What Git LFS leaves in a file's place until "git lfs pull" has run.
STAND_IN = "version https://git-lfs.github.com/spec/v1\noid sha256:" + "a" * 64 + "\nsize 20560\n"


class NeverDownloaded(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.page = Path(folder.name)

    def put(self, name, real=True):
        path = self.page / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"a real file, " * 100 if real else STAND_IN.encode())

    def said(self, folder=None):
        run = subprocess.run([sys.executable, str(TOOL), str(folder or self.page)], capture_output=True, text=True)
        # The build goes on whatever is missing: GitHub's checks build without these files.
        self.assertEqual(run.returncode, 0, run.stderr)
        # A warning goes where errors go, so the build's own list of what it made stays as it was.
        self.assertEqual(run.stdout, "")
        return run.stderr

    def test_a_page_that_has_all_its_files_gets_no_word(self):
        for name in ("sounds/knock.mp3", "fonts/inter.woff2", "fonts/inter-license.txt", "pictures/kai.webp", "main.js"):
            self.put(name)
        self.assertEqual(self.said(), "")

    def test_fonts_are_counted_and_it_says_what_the_page_does_without_them(self):
        self.put("fonts/inter.woff2", real=False)
        self.put("fonts/inter-italic.woff2", real=False)
        self.put("fonts/caveat-brush.woff2")
        self.put("fonts/inter-license.txt")
        said = self.said()
        self.assertIn("\n  fonts: 2, so it writes in whatever font the phone has\n", said)
        self.assertNotIn("sounds:", said)
        self.assertNotIn("others:", said)

    def test_sounds_are_counted_as_before(self):
        self.put("sounds/knock.mp3", real=False)
        self.put("sounds/door.mp3")
        self.assertIn("\n  sounds: 1, so it plays made-up tones in their place\n", self.said())

    def test_anything_else_is_counted_with_one_of_them_named(self):
        self.put("pictures/kai-head.webp", real=False)
        self.put("title/room.webp", real=False)
        self.put("music/day.mp3", real=False)
        self.assertIn("\n  others: 3, such as music/day.mp3, so it goes without them\n", self.said())

    def test_it_says_once_how_to_get_them(self):
        self.put("sounds/knock.mp3", real=False)
        self.put("fonts/inter.woff2", real=False)
        said = self.said()
        self.assertTrue(said.lstrip("\n").startswith("WARNING: "), said)
        self.assertEqual(said.count("git lfs pull"), 1, said)
        self.assertLess(said.index("sounds:"), said.index("fonts:"))

    def test_a_small_real_file_is_no_stand_in(self):
        path = self.page / "fonts" / "tiny.woff2"
        path.parent.mkdir(parents=True)
        path.write_bytes(b"wOF2 and a few bytes")
        self.assertEqual(self.said(), "")

    def test_a_folder_that_is_not_there_is_said_and_the_build_goes_on(self):
        self.assertIn("isn't a folder", self.said(self.page / "nowhere"))


if __name__ == "__main__":
    unittest.main()
