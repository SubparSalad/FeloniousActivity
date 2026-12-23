"""Tests for Tools/changes.py, in small repositories made for each test.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

from test_versions import GIT, TOOLS

CHANGES, NOTES = "docs/changes", "docs/patch-notes"
CHANGELOG = """# Changelog

- **0.x.0**: a new playable build.

## Unreleased

What changed since is in docs/changes.

## 2026-12-22: The first three days

### Added

- A plant.
- A lamp.

### Fixed

- The lamp fell down.
"""
INDEX = """# Patch notes

| When | Notes | Build |
| --- | --- | --- |
| 22 December 2026 | [A first week](2026-12-22.md) | No build |

The end.
"""


class ChangesTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.write("Tools/changes.py", (TOOLS / "changes.py").read_text(encoding="utf-8"))
        self.write("CHANGELOG.md", CHANGELOG)
        self.write("docs/patch-notes/README.md", INDEX)
        self.write("docs/changes/README.md", "How to write one.\n")
        self.write("docs/roadmap.md", "# Roadmap\n")
        self.git("init", "-q")
        self.git("add", "-A")
        self.git("commit", "-q", "-m", "docs: the start")
        self.git("update-ref", "refs/remotes/origin/main", "HEAD")

    def git(self, *arguments):
        subprocess.run([*GIT, *arguments], cwd=self.root, check=True, capture_output=True, text=True)

    def write(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")

    def change(self, name, text):
        self.write(f"docs/changes/{name}.md", text)

    def read(self, name):
        return (self.root / name).read_text(encoding="utf-8")

    def run_it(self, *arguments):
        done = subprocess.run([sys.executable, "Tools/changes.py", *arguments], cwd=self.root, capture_output=True, text=True)
        self.output = done.stdout + done.stderr
        self.assertNotIn("Traceback", self.output)
        return done.returncode

    def assert_fine(self, *arguments):
        self.assertEqual(self.run_it(*arguments), 0, self.output)

    def assert_reports(self, *words):
        self.assertEqual(self.run_it("--check"), 1, self.output)
        for word in words:
            self.assertIn(word, self.output)

    def some_changes(self):
        self.change("added-cash-machine", "A cash machine, for stage 3 ([the plan](../roadmap.md#stage-3),\n"
                                          "[a page](https://example.com)).\n\nComing: a bank account that pays the rent.\n")
        self.change("fixed-lamp", "**The lamp** stays put.\n\nPlayers: Tapping the lamp no longer\ndrops it.\n")
        self.change("changed-tests", "The tests run in half the time.\n")

    # --- The check ---

    def test_a_folder_with_no_changes_is_fine(self):
        self.assert_fine("--check")
        self.assertIn("0 waiting", self.output)
        self.assert_fine()
        self.assertIn("Nothing is waiting", self.output)

    def test_good_changes_are_fine(self):
        self.some_changes()
        self.assert_fine("--check")
        self.assertIn("3 waiting", self.output)

    def test_a_name_that_does_not_say_what_kind_it_is(self):
        for name in ("cash-machine", "Added-cash", "added_cash", "added-", "new-cash"):
            with self.subTest(name):
                self.change(name, "A cash machine.\n")
                self.assert_reports(f"docs/changes/{name}.md", "added-cash-machine.md", "Found 1 problem(s)")
                (self.root / f"docs/changes/{name}.md").unlink()

    def test_another_kind_of_file(self):
        self.write(f"{CHANGES}/added-cash.txt", "A cash machine.\n")
        self.assert_reports(f"{CHANGES}/added-cash.txt")

    def test_a_change_that_says_nothing_about_what_changed(self):
        for text in ("", "\n\n", "Players: You can get cash.\n"):
            with self.subTest(text):
                self.change("added-cash", text)
                self.assert_reports("the first paragraph has to say what changed")

    def test_a_change_written_as_a_list_or_with_a_heading(self):
        for text in ("- A cash machine.\n", "# Cash machine\n\nPlayers: You can get cash.\n"):
            with self.subTest(text):
                self.change("added-cash", text)
                self.assert_reports("a plain sentence")

    def test_a_second_paragraph_is_told_to_be_a_file_of_its_own(self):
        self.change("added-cash", "A cash machine.\n\nAlso, a second lamp.\n")
        self.assert_reports("Also, a second lamp.", "a file of its own")

    def test_only_one_line_for_the_patch_notes(self):
        self.change("added-cash", "A cash machine.\n\nPlayers: Cash.\n\nComing: More cash.\n")
        self.assert_reports("more than one line for the patch notes")

    def test_a_short_link_in_a_line_for_the_patch_notes(self):
        self.change("added-cash", "A cash machine.\n\nPlayers: Cash, see [the plan](../roadmap.md).\n")
        self.assert_reports("the link to ../roadmap.md goes nowhere")

    def test_links_in_the_patch_notes(self):
        ours = "https://github.com/SubparSalad/FeloniousActivity/blob/main"
        self.write("docs/patch-notes/2026-12-22.md", f"[a]({ours}/docs/roadmap.md#stage-1), [b](https://example.com/x)\n")
        self.assert_fine("--check")
        self.write("docs/patch-notes/2026-12-22.md", f"[a]({ours}/docs/raodmap.md) and ![b](pictures/one.png)\n")
        self.assert_reports("raodmap.md. Was it moved or renamed?", "the link to pictures/one.png goes nowhere", "Found 2 problem(s)")

    # --- Lines added to the changelog by hand ---

    def test_a_line_added_by_hand_is_reported(self):
        for heading in ("## 2026-12-22: The first three days\n\n### Added\n\n", "## Unreleased\n\n"):
            with self.subTest(heading):
                self.write("CHANGELOG.md", CHANGELOG.replace(heading, f"{heading}- A cash machine.\n", 1))
                self.assert_reports("1 new line(s)", "docs/changes/README.md")

    def test_a_line_added_by_hand_is_reported_after_it_is_committed(self):
        self.write("CHANGELOG.md", CHANGELOG.replace("- A plant.\n", "- A plant.\n- A cash machine.\n"))
        self.git("commit", "-q", "-a", "-m", "feature: a cash machine")
        self.assert_reports("\"2026-12-22: The first three days\" has 1 new line(s)")

    def test_an_old_line_can_be_corrected_or_taken_out(self):
        self.write("CHANGELOG.md", CHANGELOG.replace("- A plant.", "- A green plant.").replace("- A lamp.\n", ""))
        self.assert_fine("--check")

    def test_a_copy_that_does_not_know_main_is_not_stopped(self):
        self.git("update-ref", "-d", "refs/remotes/origin/main")
        self.write("CHANGELOG.md", CHANGELOG.replace("- A plant.\n", "- A plant.\n- A cash machine.\n"))
        self.assert_fine("--check")

    def test_main_gathering_in_the_meantime_is_nobody_elses_fault(self):
        self.git("checkout", "-q", "-b", "work")
        self.change("added-door", "A door.\n")
        self.git("add", "-A")
        self.git("commit", "-q", "-m", "feature: a door")
        self.git("checkout", "-q", "-b", "gathering", "origin/main")
        self.write("CHANGELOG.md", CHANGELOG.replace("## 2026-12-22", "## 2027-01-03: More\n\n- One.\n\n## 2026-12-22"))
        self.git("commit", "-q", "-a", "-m", "docs: patch notes")
        self.git("update-ref", "refs/remotes/origin/main", "HEAD")
        self.git("checkout", "-q", "work")
        self.assert_fine("--check")

    # --- Gathering ---

    def test_gathering_without_a_build(self):
        self.some_changes()
        self.assert_fine("--gather", "Cash at last", "--date", "2027-01-03")
        self.assertIn(f"{NOTES}/2027-01-03.md", self.output)
        gathered = ("## 2027-01-03: Cash at last\n\n### Added\n\n- A cash machine, for stage 3 ([the plan](docs/roadmap.md#stage-3), "
                    "[a page](https://example.com)).\n\n### Changed\n\n- The tests run in half the time.\n\n"
                    "### Fixed\n\n- **The lamp** stays put.\n\n")
        self.assertEqual(self.read("CHANGELOG.md"), CHANGELOG.replace("## 2026-12-22", gathered + "## 2026-12-22"))
        notes = self.read(f"{NOTES}/2027-01-03.md")
        self.assertTrue(notes.startswith("# Cash at last\n\n*3 January 2027. No build.*\n"), notes)
        self.assertIn("## Fixes\n\n- Tapping the lamp no longer drops it.\n", notes)
        self.assertIn("## Being built, not playable yet\n\n- A bank account that pays the rent.\n", notes)
        self.assertNotIn("half the time", notes)
        self.assertNotIn("## New", notes)
        self.assertIn("Claude, an AI", notes)
        self.assertIn("| --- | --- | --- |\n| 3 January 2027 | [Cash at last](2027-01-03.md) | No build |\n| 22 December 2026 |",
                      self.read("docs/patch-notes/README.md"))
        self.assertEqual([path.name for path in (self.root / "docs/changes").iterdir()], ["README.md"])
        self.assert_fine("--check")

    def test_gathering_for_a_build(self):
        self.some_changes()
        self.assert_fine("--gather", "One room", "--build", "0.1.0", "--date", "2027-03-14")
        self.assertIn("## 0.1.0, 2027-03-14: One room\n", self.read("CHANGELOG.md"))
        self.assertTrue(self.read(f"{NOTES}/0.1.0.md").startswith("# Felonious Activity 0.1.0: One room\n\n*14 March 2027. Build 0.1.0.*"))
        self.assertIn("| 14 March 2027 | [One room](0.1.0.md) | 0.1.0 |\n", self.read("docs/patch-notes/README.md"))

    def test_the_first_section_ever(self):
        self.write("CHANGELOG.md", "# Changelog\n\n## Unreleased\n\nNothing yet.\n\n")
        self.some_changes()
        self.assert_fine("--gather", "One room")
        self.assertRegex(self.read("CHANGELOG.md"), r"Nothing yet\.\n\n## \d{4}-\d\d-\d\d: One room\n\n### Added\n")

    def test_gathering_that_would_go_wrong_changes_nothing(self):
        def everything():
            return {path: path.read_bytes() for path in self.root.rglob("*.md")}

        def refuses(words, *arguments):
            before = everything()
            self.assertNotEqual(self.run_it("--gather", "Cash", *arguments), 0, self.output)
            self.assertIn(words, self.output)
            self.assertEqual(everything(), before)

        refuses("Nothing to gather")
        self.change("changed-tests", "The tests run in half the time.\n")
        refuses("None of these changes has a line for the patch notes")
        self.some_changes()
        refuses("three numbers", "--build", "v1")
        self.write(f"{NOTES}/2027-01-03.md", "# Already\n")
        refuses("already there", "--date", "2027-01-03")
        self.change("cash", "A cash machine.\n")
        refuses(f"{CHANGES}/cash.md")

    def test_a_build_needs_a_name(self):
        self.some_changes()
        self.assertNotEqual(self.run_it("--build", "0.1.0"), 0)
        self.assertIn("--gather", self.output)

    # --- The release on GitHub ---

    def test_a_link_fills_in_the_release(self):
        body = "*3 January 2027. No build.*\n\nCash & \u201ccarry\u201d, 100% + more #1."
        self.write(f"{NOTES}/2027-01-03.md", f"# Cash at last\n\n{body}\n")
        self.assert_fine("--link", "2027-01-03")
        link = urlsplit(self.output.strip())
        self.assertEqual(link.path, "/SubparSalad/FeloniousActivity/releases/new")
        self.assertEqual(parse_qs(link.query), {"tag": ["notes-2027-01-03"], "target": ["main"], "title": ["Cash at last"],
                                                "body": [body]})

    def test_notes_too_long_for_a_link_are_left_out_of_it(self):
        self.write(f"{NOTES}/2027-01-03.md", "# Cash at last\n\n" + "A lot to say. " * 900)
        self.assert_fine("--link", "2027-01-03")
        self.assertIn("paste them in yourself", self.output)
        self.assertNotIn("body=", self.output)

    def test_a_link_for_a_day_without_notes(self):
        self.write(f"{NOTES}/2027-01-03.md", "# Cash at last\n")
        self.assertNotEqual(self.run_it("--link", "2027-01-04"), 0)
        self.assertIn("There are: 2027-01-03.", self.output)

    def test_what_is_waiting_shows_without_changing_anything(self):
        self.some_changes()
        self.assert_fine()
        for words in ("Waiting for the changelog (3)", "- A cash machine", "Tapping the lamp", "Only in the changelog",
                      "changed-tests.md"):
            self.assertIn(words, self.output)
        self.assertEqual(self.read("CHANGELOG.md"), CHANGELOG)

    # --- Files and names that can't be read or written ---

    def test_a_notes_line_without_an_empty_line_above_it_is_reported(self):
        for word in ("Players", "Coming"):
            self.change("fixed-scale", f"The scale shows grams with one decimal.\n{word}: the scale shows tenths of a gram.\n")
            self.assert_reports("docs/changes/fixed-scale.md", f"{word}:", "empty line")

    def test_a_folder_among_the_changes_is_reported(self):
        (self.root / CHANGES / "old").mkdir()
        self.assert_reports("docs/changes/old", "folder")

    def test_a_change_that_is_not_utf8_is_reported(self):
        (self.root / CHANGES / "added-cafe.md").write_bytes(b"Caf\xe9 opens.\n")
        self.assert_reports("docs/changes/added-cafe.md", "UTF-8")

    def test_a_change_saved_with_a_byte_order_mark_is_gathered_without_it(self):
        (self.root / CHANGES / "added-cafe.md").write_bytes(b"\xef\xbb\xbfA cafe opens.\n\nPlayers: there is a cafe.\n")
        self.assert_fine("--gather", "Coffee", "--date", "2027-01-03")
        self.assertIn("\n- A cafe opens.\n", self.read("CHANGELOG.md"))

    def test_a_missing_changelog_is_reported(self):
        (self.root / "CHANGELOG.md").unlink()
        self.assert_reports("CHANGELOG.md", "missing")

    def test_a_check_that_cannot_compare_with_main_says_so(self):
        self.git("update-ref", "-d", "refs/remotes/origin/main")
        self.write("CHANGELOG.md", CHANGELOG.replace("- A lamp.\n", "- A lamp.\n- A line typed by hand.\n"))
        self.assert_fine("--check")
        self.assertIn("couldn't compare", self.output)
        self.assertNotIn("nothing was added", self.output)

    # --- A gather that stops halfway, or runs twice ---

    def unchanged(self):
        """Nothing was gathered: the changelog, the list of notes and the changes are as they were."""
        self.assertEqual(self.read("CHANGELOG.md"), CHANGELOG)
        self.assertEqual(self.read(f"{NOTES}/README.md"), INDEX)
        self.assertEqual(sorted(path.name for path in (self.root / NOTES).glob("*.md")), ["README.md"])
        self.assertEqual(len(list((self.root / CHANGES).glob("*-*.md"))), 3)

    def test_a_name_that_would_break_the_list_of_notes_is_refused(self):
        self.some_changes()
        for name in ("Rent | bills", "Rent [draft]", "Two\nlines", "   "):
            self.assertNotEqual(self.run_it("--gather", name, "--date", "2027-01-03"), 0, name)
            self.unchanged()

    def test_a_name_that_cannot_be_saved_is_refused_before_anything_is_written(self):
        self.some_changes()
        done = subprocess.run([sys.executable.encode(), b"Tools/changes.py", b"--gather", b"Caf\xe9 night", b"--date", b"2027-01-03"],
                              cwd=self.root, capture_output=True)
        self.assertNotEqual(done.returncode, 0)
        self.assertNotIn(b"Traceback", done.stdout + done.stderr)
        self.unchanged()

    def test_gathering_again_after_one_that_stopped_halfway_is_refused(self):
        self.some_changes()
        kept = {path.name: path.read_text(encoding="utf-8") for path in (self.root / CHANGES).glob("*-*.md")}
        self.assert_fine("--gather", "Cash at last", "--date", "2027-01-03")
        gathered = self.read("CHANGELOG.md")
        # As if the first gather had been stopped after the changelog: no notes, and every change still waiting.
        (self.root / NOTES / "2027-01-03.md").unlink()
        self.write(f"{NOTES}/README.md", INDEX)
        for name, text in kept.items():
            self.write(f"{CHANGES}/{name}", text)
        self.assertNotEqual(self.run_it("--gather", "Cash at last", "--date", "2027-01-03"), 0)
        self.assertIn("already", self.output)
        self.assertEqual(self.read("CHANGELOG.md"), gathered)
        self.assertEqual(gathered.count("## 2027-01-03: Cash at last"), 1)

    def test_a_gather_writes_the_notes_before_the_changelog(self):
        """Stopped at any moment, it leaves the notes page behind, and the next gather refuses to add the section twice."""
        self.some_changes()
        # The script is stopped dead at the moment it would put the new changelog in place, as a kill would.
        self.write("Tools/stop.py", "import importlib.util, os, sys\n"
                                     "spec = importlib.util.spec_from_file_location('changes', 'Tools/changes.py')\n"
                                     "changes = importlib.util.module_from_spec(spec); spec.loader.exec_module(changes)\n"
                                     "real = os.replace\n"
                                     "def stop(source, target):\n"
                                     "    if str(target).endswith('CHANGELOG.md'):\n"
                                     "        os._exit(9)\n"
                                     "    real(source, target)\n"
                                     "os.replace = stop\n"
                                     "sys.argv = ['changes.py', '--gather', 'Cash at last', '--date', '2027-01-03']\n"
                                     "changes.main()\n")
        done = subprocess.run([sys.executable, "Tools/stop.py"], cwd=self.root, capture_output=True, text=True)
        self.assertEqual(done.returncode, 9, done.stdout + done.stderr)
        self.assertEqual(self.read("CHANGELOG.md"), CHANGELOG)
        self.assertTrue((self.root / NOTES / "2027-01-03.md").is_file())
        self.assertEqual(len(list((self.root / CHANGES).glob("*-*.md"))), 3)
        self.assertNotEqual(self.run_it("--gather", "Cash at last", "--date", "2027-01-03"), 0)
        self.assertIn("already there", self.output)
        self.assertEqual(self.read("CHANGELOG.md"), CHANGELOG)


if __name__ == "__main__":
    unittest.main()
