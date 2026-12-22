"""What the project's scripts do with a typo: in an option, or in a cell of a planning table.

A script that ignores an option it doesn't know does something else than you asked for, and
a typo in a table should be named with its row and column instead of stopping Python.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import csv
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent.parent
SCRIPTS = sorted(path.name for path in (REPO / "Tools").glob("*.py") if "__main__" in path.read_text(encoding="utf-8"))
# Some scripts draw or make sounds with numpy, which GitHub's computers don't have. This stands in for
# it: enough to start a script, and an option has to be refused before anything is made.
NUMPY = "import sys\nfrom unittest.mock import MagicMock\nsys.modules[__name__] = MagicMock()\n"


class ScratchCopy(unittest.TestCase):
    """A copy of the scripts and the tables they read, so a script that writes can't touch the real ones."""

    TABLES = ()

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name) / "repository"
        (self.root / "Tools").mkdir(parents=True)
        for path in (REPO / "Tools").glob("*.py"):
            shutil.copy(path, self.root / "Tools")
        for name in self.TABLES:
            source, target = REPO / name, self.root / name
            target.parent.mkdir(parents=True, exist_ok=True)
            (shutil.copytree if source.is_dir() else shutil.copy)(source, target)
        (Path(folder.name) / "stand-in").mkdir()
        (Path(folder.name) / "stand-in" / "numpy.py").write_text(NUMPY, encoding="utf-8")
        self.environment = {**os.environ, "PYTHONPATH": str(Path(folder.name) / "stand-in"), "PYTHONDONTWRITEBYTECODE": "1"}

    def run_tool(self, *arguments):
        done = subprocess.run([sys.executable, *arguments], cwd=self.root, env=self.environment, capture_output=True,
                              text=True, stdin=subprocess.DEVNULL, timeout=30)
        return done.returncode, done.stdout + done.stderr

    def files(self):
        return {path: path.read_bytes() for path in self.root.rglob("*") if path.is_file()}


class MistypedOptions(ScratchCopy):
    TABLES = ("Data", "Tools/speed")

    def test_every_script_refuses_an_option_it_does_not_know(self):
        before = self.files()
        with ThreadPoolExecutor() as pool:
            answers = pool.map(lambda name: self.run_tool(f"Tools/{name}", "--chekc"), SCRIPTS)
        for name, (code, said) in zip(SCRIPTS, answers):
            with self.subTest(name):
                self.assertNotIn("Traceback", said)
                self.assertNotEqual(code, 0, said)
                self.assertTrue("--chekc" in said or "usage:" in said or f"Tools/{name}" in said, said)
        self.assertEqual(self.files(), before)

    def test_every_script_was_found(self):
        self.assertGreater(len(SCRIPTS), 25)

    def test_a_shortened_option_is_not_half_understood(self):
        # Python's own option reader takes --che for --check, which these two look up a second time by its full name.
        for name in ("make-studio-plan.py", "make-world-map.py"):
            code, said = self.run_tool(f"Tools/{name}", "--che")
            self.assertEqual(code, 2, said)
            self.assertIn("--che", said)

    def test_a_view_of_the_hallway_that_is_not_there(self):
        code, said = self.run_tool("Tools/preview-hallway.py", "peephole-emtpy")
        self.assertNotEqual(code, 0)
        self.assertIn("peephole-emtpy", said)
        self.assertIn("hallway-peephole-empty", said)


class MistypedCommands(ScratchCopy):
    """The two bash scripts that take a commit or a version."""

    def setUp(self):
        super().setUp()
        for name in ("draft-changelog.sh", "replay-session.sh"):
            shutil.copy(REPO / "Tools" / name, self.root / "Tools")
        git = ["git", "-c", "user.name=Test", "-c", "user.email=test@example.com", "-c", "commit.gpgsign=false",
               "-c", "core.hooksPath=/dev/null", "-c", "init.defaultBranch=main"]
        subprocess.run([*git, "init", "-q"], cwd=self.root, check=True)
        subprocess.run([*git, "commit", "-q", "--allow-empty", "-m", "fix: the tap no longer drips"], cwd=self.root, check=True)

    def run_bash(self, *arguments):
        done = subprocess.run(["bash", *arguments], cwd=self.root, capture_output=True, text=True, timeout=30)
        return done.returncode, done.stdout + done.stderr

    def test_a_version_that_is_not_there(self):
        code, said = self.run_bash("Tools/draft-changelog.sh", "v0.9.9")
        self.assertNotEqual(code, 0)
        self.assertIn("v0.9.9", said)
        self.assertNotIn("Unreleased", said)
        self.assertNotIn("fatal", said)

    def test_the_changelog_is_still_drafted(self):
        self.assertIn("The tap no longer drips", self.run_bash("Tools/draft-changelog.sh")[1])
        self.assertEqual(self.run_bash("Tools/draft-changelog.sh", "HEAD")[0], 0)

    def test_tables_without_a_commit(self):
        (self.root / "F1.log").write_text("", encoding="utf-8")
        for arguments in (("F1.log", "--tables"), ("--tables", "--walk", "F1.log")):
            code, said = self.run_bash("Tools/replay-session.sh", *arguments)
            self.assertEqual(code, 2, said)
            self.assertIn("--tables needs a commit", said)


class MistypedCells(ScratchCopy):
    TABLES = ("Data", "docs/level/studio-layout.csv", "docs/world/roads.csv", "docs/world/build-plan.csv", "docs/marketing/trailer.md",
              "docs/marketing/trailer-shots.csv", "docs/marketing/trailer-cuts.csv", "docs/marketing/screenshot-marks.csv",
              "docs/marketing/screenshots.md", "docs/visual-style.csv", "docs/after-the-arrest.md")

    def after(self, table, row, column, value, script):
        """What the script says once this cell holds this value. The real table is brought back afterwards."""
        path = self.root / table
        before = path.read_text(encoding="utf-8")
        with path.open(encoding="utf-8", newline="") as file:
            reader = csv.DictReader(file)
            rows = list(reader)
        found = [each for each in rows if row in (each.get("Name"), each.get("Shot"), each.get("Item"))]
        self.assertTrue(found, f"{table} has no row {row}")
        found[0][column] = value
        with path.open("w", encoding="utf-8", newline="") as file:
            writer = csv.DictWriter(file, reader.fieldnames, lineterminator="\n")
            writer.writeheader()
            writer.writerows(rows)
        code, said = self.run_tool(f"Tools/{script}", "--check")
        path.write_text(before, encoding="utf-8")
        self.assertNotIn("Traceback", said)
        self.assertNotEqual(code, 0, said)
        return said

    def assert_names_the_cell(self, table, row, column, value, script, *words):
        said = self.after(table, row, column, value, script)
        for piece in (Path(table).name, row, column, *words):
            self.assertIn(piece, said)

    def test_floor_plan(self):
        table, script = "docs/level/studio-layout.csv", "make-studio-plan.py"
        self.assert_names_the_cell(table, "Fridge", "X", "1,5", script, '"1,5"', "1.5")
        self.assert_names_the_cell(table, "Fridge", "ScaleZ", "", script, "empty")
        self.assert_names_the_cell(table, "Fridge", "Yaw", "nan", script, '"nan"')
        self.assert_names_the_cell(table, "Pot", "Asset", "SM_Pott", script, '"SM_Pott"')
        self.assert_names_the_cell(table, "Fridge", "Kind", "cube", script, '"cube"', "Cube")
        self.assertIn("no row called Spot_VisitorArrive", self.after(table, "Spot_VisitorArrive", "Name", "Spot_VisitorArives", script))

    def test_roads(self):
        table, script = "docs/world/roads.csv", "make-world-map.py"
        self.assert_names_the_cell(table, "KilnLane_South", "WidthM", "17,5", script, '"17,5"', "17.5")
        self.assert_names_the_cell(table, "MerrowBridge", "Points", "", script)
        self.assert_names_the_cell(table, "MerrowBridge", "Points", "180 330;180", script, '"180"')
        self.assert_names_the_cell(table, "MerrowBridge", "Points", "180 330", script)
        self.assertIn("no row called CityLine_East", self.after(table, "CityLine_East", "Name", "CityLine_Esat", script))

    def test_build_plan(self):
        table, script = "docs/world/build-plan.csv", "make-world-map.py"
        self.assert_names_the_cell(table, "Street_Kit", "WeeksEach", "", script, "empty")
        self.assert_names_the_cell(table, "Street_Kit", "ActualWeeks", "x", script, '"x"')
        self.assert_names_the_cell(table, "Street_Kit", "Kind", "kit", script, '"kit"', "Put Kit.")

    def test_trailer_shots(self):
        table, script = "docs/marketing/trailer-shots.csv", "make-storyboard.py"
        self.assert_names_the_cell(table, "FirstLight", "Y", "130x", script, '"130x"')
        self.assert_names_the_cell(table, "FirstLight", "FOV", "0", script)
        self.assert_names_the_cell(table, "FirstLight", "View", "eyes", script, '"eyes"', "Eyes")
        self.assert_names_the_cell(table, "FirstLight", "Version", "nan", script)
        typo = "docs/after-the-arrest.md".replace("arrest", "arest")
        self.assertIn(f"File: there's no page called {typo}", self.after(table, "File", "Line", typo, script))

    def test_trailer_cuts(self):
        table, script = "docs/marketing/trailer-cuts.csv", "make-storyboard.py"
        self.assert_names_the_cell(table, "Knock", "Seconds", "", script, "empty")
        self.assert_names_the_cell(table, "Knock", "Seconds", "0", script)

    def test_screenshot_marks(self):
        said = self.after("docs/marketing/screenshot-marks.csv", "The closet", "Yaw", "14,5", "make-storyboard.py")
        self.assertRegex(said, r"screenshot-marks\.csv:3  Row 2, Yaw: .*Put 14\.5")

    def test_a_name_that_is_used_twice(self):
        for table, column, first, second, script in (
                ("docs/world/roads.csv", "Name", "KilnLane_South", "MerrowBridge", "make-world-map.py"),
                ("docs/world/build-plan.csv", "Item", "Street_Kit", "Walkup_Kit", "make-world-map.py"),
                ("docs/marketing/trailer-shots.csv", "Shot", "FirstLight", "Note", "make-storyboard.py"),
                ("docs/visual-style.csv", "Name", "Quiet", "Faint", "make-style-sheet.py")):
            self.assertRegex(self.after(table, second, column, first, script), f"Row {first} is .*line [0-9]+")

    def test_a_typo_in_a_quote_from_a_page_does_not_take_forever(self):
        said = self.after("docs/marketing/trailer-shots.csv", "File", "Read",
                          "An officer saw a purpel light, four floors up, from a moving car.", "make-storyboard.py")
        self.assertIn("File: \"An officer saw a purpel light", said)
        self.assertIn("docs/after-the-arrest.md", said)

    def test_colors(self):
        table, script = "docs/visual-style.csv", "make-style-sheet.py"
        self.assert_names_the_cell(table, "Quiet", "Hex", "#a7adb", script, '"#a7adb"')
        self.assert_names_the_cell(table, "Old cream", "G", "x", script, '"x"')
        self.assert_names_the_cell(table, "Quiet", "Hex", "", script, "empty")


if __name__ == "__main__":
    unittest.main()
