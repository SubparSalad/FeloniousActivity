"""Tests for Tools/sim-files.sh, which finds the simulation's models and test files so that
no script keeps a list of them. Each test makes a small pretend repository. No compiler is needed.

Run them with: python3 -m unittest Tools/tests/test_sim_files.py
"""

import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "Tools/sim-files.sh"
SOURCE = "Plugins/FeloniousSim/Source/FeloniousSim"
TESTS = "Plugins/FeloniousSim/Tests"


def ask(function, repository):
    """What one of the script's functions prints for a repository, and whether it worked."""
    return subprocess.run(["bash", "-c", 'source "$1"; "$2" "$3"', "bash", str(SCRIPT), function, str(repository)],
                          capture_output=True, text=True)


def long_tests():
    done = subprocess.run(["bash", "-c", 'source "$1"; printf "%s\\n" "${SIM_LONG_TESTS[@]}"', "bash", str(SCRIPT)],
                          capture_output=True, text=True, check=True)
    return done.stdout.split()


class SimFilesTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.long = long_tests()
        for name in ("ZebraTests", "AppleTests", "TestMain", *self.long):
            self.write(f"{TESTS}/{name}.cpp", '#include "TestFramework.h"\n')

    def write(self, name, text):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")

    def test_plain_models_are_found_and_unreals_files_left_out(self):
        self.write(f"{SOURCE}/Private/Growing/PlantModel.cpp", '#include "Growing/PlantModel.h"\n')
        self.write(f"{SOURCE}/Public/Growing/PlantModel.h", "#include <vector>\n")
        self.write(f"{SOURCE}/Private/Case/CaseModel.cpp", '#include "Case/CaseModel.h"\n')
        self.write(f"{SOURCE}/Private/Growing/PlantRows.cpp", '#include "Growing/PlantRows.h"\n')
        self.write(f"{SOURCE}/Public/Growing/PlantRows.h", '#include "Growing/PlantModel.h"\n#include "PlantRows.generated.h"\n')
        self.write(f"{SOURCE}/Private/Growing/PlantComponent.cpp", '#include "CoreMinimal.h"\n')
        self.write(f"{SOURCE}/Private/FeloniousSimModule.cpp", '#include "Modules/ModuleManager.h"\n')
        done = ask("sim_models", self.root)
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertEqual(done.stdout.split(), ["Case/CaseModel", "Growing/PlantModel"])

    def test_test_files_come_by_the_alphabet_with_the_long_ones_last(self):
        done = ask("sim_test_files", self.root)
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertEqual(done.stdout.split(), ["AppleTests", "ZebraTests", *self.long, "TestMain"])

    def test_a_new_test_file_is_found_without_a_line_anywhere(self):
        self.write(f"{TESTS}/BrandNewTests.cpp", "")
        self.assertIn("BrandNewTests", ask("sim_test_files", self.root).stdout.split())

    def test_only_files_right_inside_the_tests_folder_count(self):
        self.write(f"{TESTS}/Fixtures/NotATest.cpp", "")
        self.write(f"{TESTS}/PlantData.h", "")
        self.assertEqual(len(ask("sim_test_files", self.root).stdout.split()), len(self.long) + 3)

    def test_a_renamed_long_test_is_named(self):
        (self.root / f"{TESTS}/{self.long[0]}.cpp").unlink()
        done = ask("sim_test_files", self.root)
        self.assertEqual(done.returncode, 1)
        self.assertIn(self.long[0], done.stderr)
        self.assertEqual(done.stdout, "")

    def test_the_real_repository_leaves_no_test_file_out(self):
        found = ask("sim_test_files", ROOT).stdout.split()
        on_disk = sorted(path.stem for path in (ROOT / TESTS).glob("*.cpp"))
        self.assertEqual(sorted(found), on_disk)
        self.assertEqual(len(found), len(set(found)))
        self.assertGreater(len(ask("sim_models", ROOT).stdout.split()), 40)

    @unittest.skipUnless(shutil.which("make"), "make isn't installed")
    def test_the_memory_checks_build_the_same_files(self):
        done = subprocess.run(["make", "-s", "-C", str(ROOT / "Tools/stress-saves"), "list"], capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertEqual(done.stdout.split(), ask("sim_models", ROOT).stdout.split() + ask("sim_test_files", ROOT).stdout.split())


if __name__ == "__main__":
    unittest.main()
