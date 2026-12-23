"""Tests for Tools/bugs.py: reading a bug file and laying the page out by date.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib.util
import unittest
from pathlib import Path

SPEC = importlib.util.spec_from_file_location("bugs", Path(__file__).resolve().parent.parent / "bugs.py")
bugs = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(bugs)

FIXED = "The scale said the tray was empty.\nNow it opens.\n\nFound: 2026-12-21\nFixed: 2026-12-22\nWhere: browser prototype\n"
OPEN = "A plant flowers too soon.\n\nFound: 2026-12-23\nWhere: game rules\nLink: https://example.com/pull/1\n"


class ReadingABug(unittest.TestCase):
    def test_a_whole_file_reads(self):
        bug = bugs.Bug("scale-says-tray-empty.md", FIXED)
        self.assertEqual(bug.problems, [])
        self.assertEqual(bug.words, "The scale said the tray was empty. Now it opens.")
        self.assertEqual((bug.found.day, bug.fixed.day, bug.where), (21, 22, "browser prototype"))

    def test_an_open_bug_has_no_fixed_day(self):
        bug = bugs.Bug("flowers-too-soon.md", OPEN)
        self.assertEqual(bug.problems, [])
        self.assertIsNone(bug.fixed)

    def test_mistakes_are_named(self):
        for name, text, word in [
            ("Scale Bug.md", FIXED, "name"),
            ("a.md", "Found: 2026-12-21\nWhere: saves\n", "what went wrong"),
            ("a.md", "Words.\n\nWhere: saves\n", "Found"),
            ("a.md", "Words.\n\nFound: yesterday\nWhere: saves\n", "isn't a date"),
            ("a.md", "Words.\n\nFound: 2026-12-21\n", "Where"),
            ("a.md", "Words.\n\nFound: 2026-12-21\nWhere: the moon\n", "isn't one of"),
            ("a.md", "Words.\n\nFound: 2026-12-22\nFixed: 2026-12-21\nWhere: saves\n", "before it was found"),
            ("a.md", "Words.\n\nFound: 2026-12-22\nFound: 2026-12-22\nWhere: saves\n", "two"),
            ("a.md", "Words.\n\nFound: 2026-12-22\nWhere: saves\nLink: ../x.md\n", "https://"),
        ]:
            with self.subTest(word=word):
                problems = bugs.Bug(name, text).problems
                self.assertEqual(len(problems), 1, problems)
                self.assertIn(word, problems[0])


class ThePage(unittest.TestCase):
    def test_days_come_newest_first_and_open_bugs_on_top(self):
        older = bugs.Bug("older.md", FIXED.replace("Fixed: 2026-12-22", "Fixed: 2026-12-21"))
        text = bugs.page([older, bugs.Bug("scale.md", FIXED), bugs.Bug("flowers.md", OPEN)])
        self.assertIn("**2 bugs fixed, 1 still open.**", text)
        places = [text.index(part) for part in ("## Still open", "A plant flowers too soon.", "## 22 December 2026", "## 21 December 2026")]
        self.assertEqual(places, sorted(places))
        self.assertIn("*Found 21 December 2026.*", text.split("## 22 December 2026")[1].split("## 21")[0])
        self.assertIn("([how](https://example.com/pull/1))", text)

    def test_no_open_bugs_says_so(self):
        self.assertIn("Nothing that anybody knows of.", bugs.page([bugs.Bug("scale.md", FIXED)]))

    def test_the_real_files_all_read(self):
        self.assertEqual([(bug.name, bug.problems) for bug in bugs.read_bugs() if bug.problems], [])


if __name__ == "__main__":
    unittest.main()
