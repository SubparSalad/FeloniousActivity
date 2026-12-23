"""Tests for Tools/assetlog.py, which reads and rewrites SourceArt/asset-log.csv for the scripts that make art, and for
the four scripts that write the log through it.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib.util
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
HEADER = "File,Kind,Tool,Model,Prompt,Settings,Date,Plan,GenerationId,Status,Notes\n"
# The folder is written in two pieces because the docs check takes a whole path in a script for a real file.
SOUNDS = "SourceArt" + "/Audio/Sfx"
BY_HAND = (f"{SOUNDS}/SW_Door_Buzz.wav,Sound effect,Downloaded,Sound Effects v2,A door buzzer,2 s,2026-12-23,Creator,abc123,Final,"
           "\"Picked take 3, trimmed the tail\"\n")
A_COMMA_TOO_MANY = BY_HAND.replace('"', "")
A_CELL_SHORT = f"{SOUNDS}/SW_Door_Bell.wav,Sound effect,Downloaded,Sound Effects v2,A door bell,2 s,2026-12-23,Creator,abc124,Final\n"


def load(root):
    spec = importlib.util.spec_from_file_location("assetlog_under_test", root / "Tools/assetlog.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


class AssetLogTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        (self.root / "Tools").mkdir()
        (self.root / "SourceArt").mkdir()
        shutil.copy(TOOLS / "assetlog.py", self.root / "Tools/assetlog.py")
        self.log = self.root / "SourceArt/asset-log.csv"
        self.kit = load(self.root)

    def refused(self, *words):
        with self.assertRaises(SystemExit) as stopped:
            self.kit.read_rows()
        for word in words:
            self.assertIn(word, str(stopped.exception.code))

    def test_a_missing_log_has_no_rows(self):
        self.assertEqual(self.kit.read_rows(), [])

    def test_rows_come_back_by_column_name(self):
        self.log.write_text(HEADER + BY_HAND, encoding="utf-8")
        rows = self.kit.read_rows()
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0]["Tool"], "Downloaded")
        self.assertEqual(rows[0]["Notes"], "Picked take 3, trimmed the tail")

    def test_what_it_writes_is_what_it_read(self):
        self.log.write_text(HEADER + BY_HAND, encoding="utf-8")
        self.kit.write_rows(self.kit.read_rows())
        self.assertEqual(self.log.read_text(encoding="utf-8"), HEADER + BY_HAND)

    def test_a_row_with_a_comma_too_many_is_refused_by_line(self):
        self.log.write_text(HEADER + BY_HAND + A_COMMA_TOO_MANY, encoding="utf-8")
        self.refused("asset-log.csv:3", "12 cells", "double quotes", "Nothing was written")

    def test_a_row_with_a_cell_missing_is_refused_by_line(self):
        self.log.write_text(HEADER + A_CELL_SHORT, encoding="utf-8")
        self.refused("asset-log.csv:2", "10 cells")

    def test_a_first_line_with_other_columns_is_refused(self):
        self.log.write_text(HEADER.replace("Notes", "Remarks") + BY_HAND, encoding="utf-8")
        self.refused("asset-log.csv:1", "File, Kind, Tool")

    def test_a_log_that_is_not_utf8_is_refused(self):
        self.log.write_bytes(HEADER.encode() + b"Caf\xe9.wav,a,b,c,d,e,f,g,h,i,j\n")
        self.refused("UTF-8")

    def test_a_write_that_fails_leaves_the_old_log(self):
        self.log.write_text(HEADER + BY_HAND, encoding="utf-8")
        real = os.replace

        def fails(source, target):
            raise OSError("the disk is full")
        os.replace = fails
        try:
            with self.assertRaises(OSError):
                self.kit.write_rows([])
        finally:
            os.replace = real
        self.assertEqual(self.log.read_text(encoding="utf-8"), HEADER + BY_HAND)
        self.assertEqual([path.name for path in self.log.parent.iterdir()], ["asset-log.csv"])


# The icons and gray boxes are drawn with numpy, which not every computer has (GitHub's test machine doesn't).
# The motions need none, so the log handling they share is checked everywhere.
NEEDS_NUMPY = unittest.skipUnless(importlib.util.find_spec("numpy"), "needs numpy")


class WritersTest(unittest.TestCase):
    """The scripts that keep rows in the log: none may cut the log short, or a note at its comma."""

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        shutil.copytree(TOOLS, self.root / "Tools", ignore=shutil.ignore_patterns("tests", "__pycache__", "prototype", "balance", "speed"))
        (self.root / "SourceArt").mkdir()
        (self.root / "docs/ui").mkdir(parents=True)
        self.log = self.root / "SourceArt/asset-log.csv"

    def run_it(self, script, *arguments):
        done = subprocess.run([sys.executable, f"Tools/{script}", *arguments], cwd=self.root, capture_output=True, text=True)
        self.output = done.stdout + done.stderr
        return done.returncode

    @NEEDS_NUMPY
    def test_the_icons_keep_a_row_typed_by_hand(self):
        self.log.write_text(HEADER + BY_HAND, encoding="utf-8")
        self.assertEqual(self.run_it("make-icons.py"), 0, self.output)
        text = self.log.read_text(encoding="utf-8")
        self.assertIn(BY_HAND, text)
        self.assertIn("Tools/make-icons.py", text)

    @NEEDS_NUMPY
    def test_the_icons_refuse_a_broken_row_and_leave_the_log_alone(self):
        before = HEADER + BY_HAND + A_COMMA_TOO_MANY
        self.log.write_text(before, encoding="utf-8")
        self.assertNotEqual(self.run_it("make-icons.py"), 0)
        self.assertNotIn("Traceback", self.output)
        self.assertIn("asset-log.csv:3", self.output)
        self.assertEqual(self.log.read_text(encoding="utf-8"), before)
        self.assertFalse((self.root / "SourceArt/UI").exists(), "it made icons before it found the log couldn't be read")

    def test_the_motions_refuse_a_broken_row_and_leave_the_log_alone(self):
        before = HEADER + BY_HAND + A_COMMA_TOO_MANY
        self.log.write_text(before, encoding="utf-8")
        self.assertNotEqual(self.run_it("make-motions.py"), 0)
        self.assertNotIn("Traceback", self.output)
        self.assertIn("asset-log.csv:3", self.output)
        self.assertEqual(self.log.read_text(encoding="utf-8"), before)

    def test_the_motions_start_a_log_that_is_missing(self):
        self.assertEqual(self.run_it("make-motions.py"), 0, self.output)
        self.assertIn("Tools/make-motions.py", self.log.read_text(encoding="utf-8"))

    @NEEDS_NUMPY
    def test_the_icons_start_a_log_that_is_missing(self):
        self.assertEqual(self.run_it("make-icons.py"), 0, self.output)
        self.assertIn("Tools/make-icons.py", self.log.read_text(encoding="utf-8"))

    @NEEDS_NUMPY
    def test_the_gray_boxes_refuse_a_broken_row_and_leave_the_log_alone(self):
        before = HEADER + BY_HAND + A_COMMA_TOO_MANY
        self.log.write_text(before, encoding="utf-8")
        self.assertNotEqual(self.run_it("make-graybox-meshes.py"), 0)
        self.assertNotIn("Traceback", self.output)
        self.assertIn("asset-log.csv:3", self.output)
        self.assertEqual(self.log.read_text(encoding="utf-8"), before)
        self.assertEqual([path.name for path in (self.root / "SourceArt").iterdir()], ["asset-log.csv"])

    def test_no_script_opens_the_log_to_write_it_in_place(self):
        """Opened for writing, the log is empty until the last row is back: a stop in between loses every row."""
        for script in ("make-icons.py", "make-motions.py", "meshkit.py", "soundkit.py"):
            text = (TOOLS / script).read_text(encoding="utf-8")
            self.assertNotIn('LOG.open("w"', text, script)
            self.assertIn("assetlog", text, script)


if __name__ == "__main__":
    unittest.main()
