"""Tests for Tools/bugs.py: reading a bug file and laying the pages out, and comparing quoted code with its commit.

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

EXPLAINED = FIXED + """Link: https://github.com/SubparSalad/FeloniousActivity/pull/153
Commit: e7c96633f15d
Title: The scale thought a full tray was empty
Page: browser-controls

## What was broken

```diff
@@ Game.cpp @@
- return Tray.Empty();
```

It looked at one tray.

## What fixed it

```diff
@@ Game.cpp @@
+ return AllTrays.Empty();
  }
```

It looks at all of them.
"""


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
        self.assertIn("| **All** | | **2** | **1** |", text)
        places = [text.index(part) for part in ("## Still open", "A plant flowers too soon.", "## Fixed on 22 December 2026", "## Fixed on 21 December 2026")]
        self.assertEqual(places, sorted(places))
        self.assertIn("([more](https://example.com/pull/1))", text)

    def test_no_open_bugs_says_so(self):
        self.assertIn("Nothing that anybody knows of.", bugs.page([bugs.Bug("scale.md", FIXED)]))

    def test_the_real_files_all_read(self):
        self.assertEqual([(bug.name, bug.problems) for bug in bugs.read_bugs() if bug.problems], [])


class ExplainingAFix(unittest.TestCase):
    def test_a_whole_explanation_reads(self):
        bug = bugs.Bug("scale.md", EXPLAINED)
        self.assertEqual(bug.problems, [])
        self.assertTrue(bug.explained)
        self.assertEqual(bug.words, "The scale said the tray was empty. Now it opens.")

    def test_mistakes_are_named(self):
        for old, new, word in [
            ("Fixed: 2026-12-22\n", "", "no \"Fixed:\" line"),
            ("Title: The scale thought a full tray was empty\n", "", "Title:"),
            ("Page: browser-controls", "Page: police", "Page: police"),
            ("Page: browser-controls", "Page: the-moon", "browser-controls, browser-runs"),
            ("## What fixed it", "## The fix", "two parts"),
            ("@@ Game.cpp @@\n-", "-", "which file"),
            ("- return", "+ return", "should start with"),
            ("```diff\n@@ Game.cpp @@\n-", "```cpp\n@@ Game.cpp @@\n-", "```cpp"),
            ("It looked at one tray.\n", "", "without a word"),
        ]:
            with self.subTest(word=word):
                self.assertIn(old, EXPLAINED)
                problems = bugs.Bug("scale.md", EXPLAINED.replace(old, new, 1)).problems
                self.assertTrue(any(word in problem for problem in problems), problems)

    def test_the_first_page_links_to_the_explanation_and_the_heading_is_there(self):
        bug = bugs.Bug("scale.md", EXPLAINED)
        self.assertIn("(fixes/browser-controls.md#the-scale-thought-a-full-tray-was-empty)", bugs.page([bug]))
        made = bugs.fixes_page([bug], "browser-controls")
        self.assertIn("\n## The scale thought a full tray was empty\n", made)
        self.assertIn("[Pull request 153](", made)

    def test_links_lead_to_the_same_place_from_both_pages(self):
        words = "See [the plan](../../proposals/save-plan.md#a-part) and [its twin](twin.md), not [this](https://example.com/a.md)."
        still_open = bugs.Bug("open.md", OPEN.replace("A plant flowers too soon.", words))
        first = bugs.page([still_open])
        self.assertIn("(../proposals/save-plan.md#a-part)", first)
        self.assertIn("(bugs/twin.md)", first)
        self.assertIn("(https://example.com/a.md)", first)
        explained = EXPLAINED.replace("The scale said the tray was empty.", words).replace("return Tray.Empty();", "Say(](twin.md));")
        made = bugs.fixes_page([bugs.Bug("scale.md", explained)], "browser-controls")
        self.assertIn("(../../proposals/save-plan.md#a-part)", made)
        self.assertIn("(../bugs/twin.md)", made)
        self.assertIn("- Say(](twin.md));", made)

    def test_a_fix_nobody_explained_is_listed(self):
        made = bugs.fixes_list([bugs.Bug("scale.md", FIXED)])
        self.assertIn("not explained yet (1)", made)
        self.assertIn("(../bugs/scale.md)", made)

    def test_two_fixes_cannot_share_a_title(self):
        two = [bugs.Bug("one.md", EXPLAINED), bugs.Bug("two.md", EXPLAINED)]
        self.assertEqual([name for name, _ in bugs.twins(two)], ["two.md"])

    def test_words_around_the_list_are_left_alone(self):
        text = f"Before\n{bugs.LIST_START}\nold\n{bugs.LIST_END}\nAfter\n"
        made = bugs.between_markers(text, "new")
        self.assertTrue(made.startswith("Before\n") and made.endswith("\nAfter\n"))
        self.assertNotIn("old", made)
        with self.assertRaises(SystemExit):
            bugs.between_markers("no markers", "new")

    def test_quoted_code_has_to_be_in_the_commit(self):
        there = {"core/Game.cpp": ({"return Tray.Empty();", "}"}, {"return AllTrays.Empty();", "}"},
                                    {"return Tray.Empty();"}, {"return AllTrays.Empty();"})}
        self.assertEqual(bugs.code_problems(bugs.Bug("scale.md", EXPLAINED), lambda commit: there), [])
        for old, new, word in [("Tray.Empty();", "Tray.Full();", "Tray.Full()"), ("+ return All", "  return Every", "Every"),
                               ("@@ Game.cpp @@", "@@ Other.cpp @@", "Other.cpp")]:
            with self.subTest(word=word):
                problems = bugs.code_problems(bugs.Bug("scale.md", EXPLAINED.replace(old, new, 1)), lambda commit: there)
                self.assertIn(word, " ".join(problems))
        self.assertIn("whole history", bugs.code_problems(bugs.Bug("scale.md", EXPLAINED), lambda commit: None)[0])

    def test_a_long_line_can_be_shortened(self):
        self.assertTrue(bugs.is_in("if (Tray … Empty())", {"if (Tray.IsOpen() && Tray.Empty())"}))
        self.assertFalse(bugs.is_in("if (Jar … Empty())", {"if (Tray.IsOpen() && Tray.Empty())"}))


if __name__ == "__main__":
    unittest.main()
