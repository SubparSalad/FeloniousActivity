"""Tests for Tools/test-unreal.sh and the mark Tools/build-editor.sh leaves for it, with a stand-in for Unreal that writes the results file in a moment.

The stand-in takes the flags Unreal takes and writes the file Epic's page describes. Whether
the real Unreal does the same can only be tested on a PC that has it.
"""

import json
import os
import shutil
import subprocess
import tempfile
import time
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


def results(*tests, **totals):
    return json.dumps({"succeeded": 0, "failed": 0, **totals, "tests": list(tests)})


CODE = "Plugins/FeloniousSim/Source/FeloniousSimTests/Private/Tests/PlantGrowthComponentTest.cpp"


def code(*names):
    return "// IMPLEMENT_SIMPLE_AUTOMATION_TEST(FOld, \"FeloniousActivity.Taken out\", Flags)\n" + "".join(
        f'IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTest{at}, "{name}",\n\tEAutomationTestFlags::EditorContext)\n' for at, name in enumerate(names))


class TestUnrealTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        base = Path(folder.name)
        self.unreal, self.arguments, self.home = base / "Unreal Engine", base / "arguments", base / "home"
        self.home.mkdir()
        self.repo = Repository(base / "game")
        for name in ("test-unreal.sh", "unreal-test-results.py", "unreal-env.sh", "build-editor.sh"):
            shutil.copy(TOOLS / name, self.repo.root / "Tools" / name)
        self.repo.write("FeloniousActivity.uproject", "{}")
        editor = self.unreal / "Engine/Binaries/Linux/UnrealEditor"
        editor.parent.mkdir(parents=True)
        editor.write_text(UNREAL_STAND_IN, encoding="utf-8")
        editor.chmod(0o755)
        self.build_script = self.unreal / "Engine/Build/BatchFiles/Linux/Build.sh"
        self.build_script.parent.mkdir(parents=True)
        self.repo.write(CODE, "// no tests yet\n")
        self.build()

    def build(self, ends_with=0, meanwhile=""):
        """Runs the real build script with a stand-in for Unreal's own."""
        self.build_script.write_text(f"#!/usr/bin/env bash\n{meanwhile}\nexit {ends_with}\n", encoding="utf-8")
        self.build_script.chmod(0o755)
        return subprocess.run(["bash", "Tools/build-editor.sh"], cwd=self.repo.root, capture_output=True, text=True,
                              env={**os.environ, "HOME": str(self.home), "UE_ROOT": str(self.unreal)}).returncode

    def change(self, name, text):
        """Changes a file, and dates it a little later than anything the test did before."""
        self.repo.write(name, text)
        later = time.time() + 5
        os.utime(self.repo.root / name, (later, later))

    def run_tests(self, *arguments, script="Tools/test-unreal.sh", **environment):
        done = subprocess.run(
            ["bash", str(script), *arguments], cwd=self.repo.root, capture_output=True, text=True,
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

    def test_through_a_link_it_still_finds_the_project(self):
        link = self.home / "test-unreal"      # as a ~/bin folder or a launcher holds one
        link.symlink_to(self.repo.root / "Tools/test-unreal.sh")
        good = results(result("FeloniousActivity.Pot.Grows"))
        self.assertEqual(self.run_tests(script=link, UNREAL_RESULTS=good), 0, self.output)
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
        self.assertIn("1 test didn't pass.", self.output)

    def test_a_test_that_never_finished_is_not_a_pass(self):
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(result("FeloniousActivity.Pot.Grows", "InProcess"))), 1)

    def test_a_skipped_test_is_not_a_pass(self):
        one, two = result("FeloniousActivity.A"), result("FeloniousActivity.B", "Skipped")
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(one, two)), 1)
        self.assertIn("FeloniousActivity.B: didn't finish (Skipped)", self.output)

    def test_a_test_in_the_code_that_unreal_left_out_is_not_a_pass(self):
        self.repo.write(CODE, code("FeloniousActivity.A", "FeloniousActivity.B", "FeloniousActivity.Save.C"))
        self.build()
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(result("FeloniousActivity.A"))), 1)
        self.assertIn("FeloniousActivity.B: it's in the code, but Unreal didn't run it", self.output)
        self.assertNotIn("Taken out", self.output)
        only_save = results(result("FeloniousActivity.Save.C"))
        self.assertEqual(self.run_tests("FeloniousActivity.Save", UNREAL_RESULTS=only_save), 0, self.output)

    def test_a_test_that_needs_the_game_running_is_named_and_not_counted(self):
        self.repo.write(CODE, code("FeloniousActivity.A") + 'IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGame, "FeloniousActivity.Walk",\n'
                        "\tEAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)\n\nbool FGame::RunTest(const FString&);\n")
        self.build()
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(result("FeloniousActivity.A"))), 0, self.output)
        self.assertIn("they need the game running: FeloniousActivity.Walk.", self.output)

    def test_a_test_with_cases_counts_as_run(self):
        self.repo.write(CODE, code("FeloniousActivity.Strains"))
        self.build()
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(result("FeloniousActivity.Strains.ShortNotice"))), 0, self.output)

    def test_a_pass_that_logged_an_error_is_not_a_pass(self):
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(result("FeloniousActivity.A", "Success", ("Error", "oh no")))), 1)
        self.assertIn("oh no", self.output)

    def test_unreals_own_totals_are_believed_over_the_list(self):
        for total in ("failed", "notRun", "inProcess"):
            self.assertEqual(self.run_tests(UNREAL_RESULTS=results(result("FeloniousActivity.A"), **{total: 1})), 1)
            self.assertIn(f"{total}: 1", self.output)

    def test_results_of_the_wrong_shape_are_not_a_pass(self):
        for wrong in ("[]", '{"tests": 3}', '{"tests": [{"fullTestPath": null, "state": null, "entries": null}]}'):
            self.assertEqual(self.run_tests(UNREAL_RESULTS=wrong), 1)
            self.assertNotIn("Traceback", self.output)

    def test_code_that_changed_since_the_build_is_never_tested(self):
        good = {"UNREAL_RESULTS": results(result("FeloniousActivity.A"))}
        for name in (CODE, "Source/FeloniousActivity/Clock.h", "Plugins/FeloniousSim/FeloniousSim.uplugin"):
            self.change(name, "// changed\n")
            self.assertEqual(self.run_tests(**good), 1)
            self.assertIn(name, self.output)
            self.assertFalse(self.arguments.exists())
            os.utime(self.repo.root / name, (1, 1))
        # The plugin's own tests and what Unreal makes while building aren't part of the build.
        self.change("Plugins/FeloniousSim/Tests/PlantModelTests.cpp", "// changed\n")
        self.change("Source/Intermediate/Clock.gen.cpp", "// changed\n")
        self.assertEqual(self.run_tests(**good), 0, self.output)

    def test_a_build_that_failed_or_never_ran_is_never_tested(self):
        good = {"UNREAL_RESULTS": results(result("FeloniousActivity.A"))}
        self.change(CODE, "// changed\n")
        self.assertEqual(self.build(ends_with=6), 6)
        self.assertEqual(self.run_tests(**good), 1)
        (self.repo.root / "Saved/LastEditorBuild").unlink()
        self.assertEqual(self.run_tests(**good), 1)
        self.assertIn("hasn't been built", self.output)

    def test_a_file_changed_while_it_builds_counts_as_changed(self):
        self.assertEqual(self.build(meanwhile=f'sleep 0.05; echo "// later" > "{self.repo.root / CODE}"'), 0)
        self.assertEqual(self.run_tests(UNREAL_RESULTS=results(result("FeloniousActivity.A"))), 1)
        self.assertIn("so these tests would check the old code", self.output)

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
