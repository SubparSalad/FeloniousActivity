"""Tests that GitHub's checks (.github/workflows) skip only what they may, and leave no test out.

A pull request or a merge runs a check only when it changes a file on the check's list, and on a pull request the
check gets nothing but the files on that list. The list is written three times, because GitHub can't read one copy
for all of them. If the copies differ, a change could go in unchecked. nightly.yml runs those checks on everything.

Run them with: python3 -m unittest Tools/tests/test_github_checks.py
"""

import importlib.util
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORKFLOWS = {file.name: file.read_text(encoding="utf-8") for file in sorted((ROOT / ".github/workflows").glob("*.yml"))}
ONLY_PULL_REQUESTS = "${{ github.event_name == 'pull_request' && env.NEEDS || '' }}"
NOT_DRAFTS = "    if: github.event_name != 'pull_request' || !github.event.pull_request.draft\n"
# The closed browser game's check watches only the game's own files, so it takes the whole repository when it runs.
OWN_FILES_ONLY = {"prototype-tests.yml"}
SPEC = importlib.util.spec_from_file_location("check_all", ROOT / "Tools/check-all.py")
CHECK_ALL = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CHECK_ALL)


def block(text, head):
    """The lines below a line that starts with head, as long as they are further in than it."""
    found = re.search(rf"^( *){re.escape(head)}\n((?:\1 +\S.*\n)+)", text, re.MULTILINE)
    return [line.strip() for line in found[2].splitlines()] if found else []


def watched(text):
    """The files that make a pull request run this check. Empty when every pull request does."""
    return CHECK_ALL.watched(text) or []


def steps(text):
    """Every step of every job, as text."""
    return re.split(r"^      - ", text.split("\njobs:\n")[1], flags=re.MULTILINE)[1:]


class SkippedChecks(unittest.TestCase):
    def setUp(self):
        self.choosy = {name: text for name, text in WORKFLOWS.items() if watched(text)}
        self.listed = {name: text for name, text in self.choosy.items() if name not in OWN_FILES_ONLY}

    def test_some_checks_are_choosy_and_the_repository_check_never_is(self):
        self.assertIn("sim-tests.yml", self.choosy)
        self.assertNotIn("repo-check.yml", self.choosy)

    def test_all_copies_of_a_list_are_the_same(self):
        for name, text in self.listed.items():
            self.assertEqual(watched(text), block(text, "NEEDS: |"), f"{name}: the list under paths: and the one under NEEDS: differ")
            push = text.split("\n  push:\n")[1].split("\n  workflow_call:")[0]
            self.assertEqual([line.removeprefix("- ").strip('"') for line in block(push, "paths:")], watched(text),
                             f"{name}: the lists for a pull request and for main differ")

    def test_a_pull_request_gets_only_the_files_on_the_list(self):
        for name, text in self.listed.items():
            checkouts = [step for step in steps(text) if step.startswith("uses: actions/checkout@")]
            self.assertEqual(len(checkouts), len(re.findall(r"^    runs-on: ", text, re.MULTILINE)), name)
            for step in checkouts:
                self.assertIn(f"          sparse-checkout: {ONLY_PULL_REQUESTS}\n", step, name)
                self.assertIn("          sparse-checkout-cone-mode: false\n", step, name)

    def test_a_check_runs_when_it_is_changed_itself(self):
        for name, text in self.choosy.items():
            self.assertIn(f".github/workflows/{name}", watched(text))
            for action in re.findall(r"uses: \./(\S+)", text):
                self.assertIn(f"{action}/**", watched(text), name)

    def test_each_line_of_a_list_finds_a_file(self):
        # Nobody has added these yet: the game's own Unreal code, and a file that would change which Python code is read.
        may_be_missing = {"Source/**", "Tools/*/__init__.py"}
        for name, text in self.choosy.items():
            for line in set(watched(text)) - may_be_missing:
                pattern = line + "/*" if line.endswith("**") else line
                self.assertTrue(any(ROOT.glob(pattern)), f"{name}: nothing in the repository fits {line}. Was it renamed?")

    def test_the_nightly_run_has_every_check_that_can_skip_a_merge(self):
        nightly = set(re.findall(r"uses: \./\.github/workflows/(\S+)", WORKFLOWS["nightly.yml"]))
        self.assertEqual(nightly, set(self.choosy))
        for name in nightly:
            self.assertIn("\n  workflow_call:\n", WORKFLOWS[name], name)

    def test_a_run_on_main_is_never_stopped_halfway(self):
        for name, text in WORKFLOWS.items():
            if name == "nightly.yml":
                continue
            stem = name.removesuffix(".yml")
            # A name of its own in each file: nightly.yml calls them, and github.workflow would then be its name.
            self.assertIn(f"  group: {stem}-${{{{ github.event_name }}}}-", text, name)
            self.assertIn("  cancel-in-progress: ${{ github.event_name == 'pull_request' }}\n", text, name)

    def test_drafts_are_skipped_until_they_are_ready(self):
        for name, text in WORKFLOWS.items():
            if name == "nightly.yml":
                continue
            self.assertIn("    types: [opened, synchronize, reopened, ready_for_review]\n", text, name)
            self.assertEqual(text.count(NOT_DRAFTS), len(re.findall(r"^    runs-on: ", text, re.MULTILINE)), name)

    def test_the_check_on_your_pc_runs_what_github_runs(self):
        self.assertEqual({f"{name}.yml" for name in CHECK_ALL.CHECKS}, set(WORKFLOWS) - {"nightly.yml"})
        for name, commands in CHECK_ALL.CHECKS.items():
            here = {command.split()[1] for command, _, _ in commands}
            there = set(re.findall(r"^ +(?:run: )?(?:python3|bash) (Tools/[\w./-]+)", WORKFLOWS[f"{name}.yml"], re.MULTILINE))
            self.assertEqual(there - here, set(), f"{name}.yml runs a script that Tools/check-all.py doesn't")


class SplitChecks(unittest.TestCase):
    def test_the_parts_of_the_script_tests_are_all_run(self):
        parts = re.findall(r"run: python3 Tools/test-tools\.py(?: --part (\d+)/(\d+))?\n", WORKFLOWS["repo-check.yml"])
        of = int(parts[0][1])
        self.assertEqual(sorted(parts), [(str(number), str(of)) for number in range(1, of + 1)])

    def test_a_job_keeps_what_it_compiled_under_the_name_it_fetched_it_by(self):
        for name, text in WORKFLOWS.items():
            uses = re.findall(r"uses: \./\.github/actions/compiled-files\n +with:\n +do: (\w+)\n +name: (.+)\n", text)
            self.assertEqual(len(uses), text.count("./.github/actions/compiled-files\n"), name)
            for fetched, kept in zip(uses[::2], uses[1::2], strict=True):
                self.assertEqual((fetched[0], kept[0], fetched[1]), ("fetch", "keep", kept[1]), name)
            self.assertEqual(len(set(uses)), len(uses), f"{name}: two jobs share a store")


if __name__ == "__main__":
    unittest.main()
