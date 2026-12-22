"""Tests for Tools/test-unreal.sh, with a stand-in for Unreal that writes the results file in a moment.

The stand-in takes the flags Unreal takes and writes the file Epic's page describes. Whether
the real Unreal does the same can only be tested on a PC that has it.
"""

import json
import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from test_versions import Repository, TOOLS

UNREAL_STAND_IN = r"""#!/usr/bin/env bash
printf '%s\n' "$@" > "$UNREAL_ARGUMENTS"
for argument in "$@"; do
  case "$argument" in
    -ReportExportPath=*) out="${argument#*=}" ;;
  esac
done
echo "LogInit: Display: starting"
[[ -n "${UNREAL_PRINTS:-}" ]] && echo "$UNREAL_PRINTS"
[[ -n "${UNREAL_RESULTS:-}" ]] && printf '%s' "$UNREAL_RESULTS" > "$out/index.json"
exit "${UNREAL_ENDS_WITH:-0}"
"""


def result(name, state="Success", *events):
    return {"testDisplayName": name.rsplit(".", 1)[-1], "fullTestPath": name, "state": state,
            "entries": [{"event": {"type": kind, "message": message}} for kind, message in events]}


def results(*tests):
    return json.dumps({"succeeded": 0, "failed": 0, "tests": list(tests)})


class TestUnrealTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        base = Path(folder.name)
        self.unreal, self.arguments, self.home = base / "Unreal Engine", base / "arguments", base / "home"
        self.home.mkdir()
        self.repo = Repository(base / "game")
        for name in ("test-unreal.sh", "unreal-test-results.py", "unreal-env.sh"):
            shutil.copy(TOOLS / name, self.repo.root / "Tools" / name)
        self.repo.write("FeloniousActivity.uproject", "{}")
        editor = self.unreal / "Engine/Binaries/Linux/UnrealEditor"
        editor.parent.mkdir(parents=True)
        editor.write_text(UNREAL_STAND_IN, encoding="utf-8")
        editor.chmod(0o755)

    def run_tests(self, *arguments, **environment):
        done = subprocess.run(
            ["bash", "Tools/test-unreal.sh", *arguments], cwd=self.repo.root, capture_output=True, text=True,
            env={**os.environ, "HOME": str(self.home), "UE_ROOT": str(self.unreal), "UNREAL_ARGUMENTS": str(self.arguments), **environment})
        self.output = done.stdout + done.stderr
        return done.returncode

    def flags(self):
        return self.arguments.read_text(encoding="utf-8").splitlines()

    def test_passes_when_every_test_passed(self):
        good = results(result("FeloniousActivity.Pot.Grows"), result("FeloniousActivity.Save.Comes back"))
        self.assertEqual(self.run_tests(UNREAL_RESULTS=good), 0, self.output)
        self.assertIn("All 2 tests passed.", self.output)
        self.assertIn("-ExecCmds=Automation RunTest FeloniousActivity;Quit", self.flags())
        self.assertIn(str(self.repo.root / "FeloniousActivity.uproject"), self.flags())

    def test_runs_only_the_tests_asked_for(self):
        self.run_tests("FeloniousActivity.Save", UNREAL_RESULTS=results(result("FeloniousActivity.Save.Comes back")))
        self.assertIn("-ExecCmds=Automation RunTest FeloniousActivity.Save;Quit", self.flags())

    def test_names_what_failed_and_why_once(self):
        why = ("Error", "Expected 'The pot is empty' to be true.")
        bad = results(result("FeloniousActivity.Pot.Grows"), result("FeloniousActivity.Pot.Harvest", "Fail", ("Info", "fine"), why, why))
        self.assertEqual(self.run_tests(UNREAL_RESULTS=bad), 1)
        self.assertIn("✗ FeloniousActivity.Pot.Harvest: failed", self.output)
        self.assertEqual(self.output.count("The pot is empty"), 1)
        self.assertIn("1 of 2 tests didn't pass.", self.output)

    def test_a_test_that_never_finished_is_not_a_pass(self):
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(result("FeloniousActivity.Pot.Grows", "InProcess"))), 1)

    def test_skipped_tests_are_named_and_all_skipped_is_not_a_pass(self):
        one, two = result("FeloniousActivity.A"), result("FeloniousActivity.B", "Skipped")
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(one, two)), 0, self.output)
        self.assertIn("FeloniousActivity.B: skipped", self.output)
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(two)), 1)

    def test_warnings_are_counted_but_pass(self):
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(result("FeloniousActivity.A", "Success", ("Warning", "slow")))), 0)
        self.assertIn("(1 warning)", self.output)

    def test_no_tests_found_is_not_a_pass(self):
        self.assertEqual(self.run_tests("FeloniusActivity", UNREAL_RESULTS=results()), 1)
        self.assertIn("no test whose name starts with FeloniusActivity", self.output)

    def test_shows_the_reason_when_unreal_stops_early(self):
        self.assertEqual(self.run_tests(UNREAL_ENDS_WITH="1", UNREAL_PRINTS="LogCore: Error: modules are missing or built with a different version"), 1)
        self.assertIn("modules are missing", self.output)
        self.assertNotIn("LogInit", self.output)

    def test_an_old_pass_is_never_reported_again(self):
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(result("FeloniousActivity.A"))), 0, self.output)
        self.assertEqual(self.run_tests(UNREAL_ENDS_WITH="1"), 1)

    def test_a_pass_with_a_crash_afterwards_is_not_a_pass(self):
        self.assertEqual(self.run_tests(UNREAL_ENDS_WITH="139", UNREAL_RESULTS=results(result("FeloniousActivity.A"))), 1)
        self.assertIn("139", self.output)

    def test_reads_results_that_start_with_a_byte_order_mark(self):
        self.assertEqual(self.run_tests(UNREAL_RESULTS="\ufeff" + results(result("FeloniousActivity.A"))), 0, self.output)

    def test_half_written_results_are_not_a_pass(self):
        self.assertEqual(self.run_tests(UNREAL_RESULTS='{"tests": [{'), 1)
        self.assertIn("cut off", self.output)

    def test_an_unknown_option_never_starts_unreal(self):
        self.assertEqual(self.run_tests("--all"), 2)
        self.assertFalse(self.arguments.exists())


if __name__ == "__main__":
    unittest.main()
