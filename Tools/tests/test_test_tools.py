"""Tests for Tools/test-tools.py, the script that runs these tests, on a small folder of tests of its own.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import multiprocessing
import os
import re
import shutil
import signal
import subprocess
import sys
import tempfile
import time
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent

PASSES = "import unittest\n\nclass A(unittest.TestCase):\n    def test_fine(self):\n        self.assertTrue(True)\n"
SKIPS = ("import unittest\n\nclass B(unittest.TestCase):\n    def test_needs_the_fonts(self):\n"
         "        self.skipTest(\"the fonts aren't downloaded\")\n")
# It says when it has started, so the runner is only killed once a worker is busy.
SLEEPS = ("import pathlib, time, unittest\n\nclass C(unittest.TestCase):\n    def test_slow(self):\n"
          "        pathlib.Path('started').write_text('yes')\n        time.sleep(60)\n")

# Starts the runner with the way of making workers that is named, as if it were this Python's own way. Linux used to
# make them by copying the runner ("fork"); since Python 3.14 a helper process makes them ("forkserver"), so there
# the runner isn't their parent. GitHub runs 3.14.
WITH_METHOD = ("import multiprocessing, runpy, sys; multiprocessing.set_start_method(sys.argv[1]); sys.argv = [sys.argv[2]]; "
               "runpy.run_path(sys.argv[0], run_name='__main__')")


class TestToolsTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        (self.root / "Tools/tests").mkdir(parents=True)
        shutil.copy(TOOLS / "test-tools.py", self.root / "Tools/test-tools.py")

    def write(self, name, text):
        (self.root / "Tools/tests" / name).write_text(text, encoding="utf-8")

    def runner(self, method):
        return [sys.executable, "-c", WITH_METHOD, method, "Tools/test-tools.py"]

    def run_tests(self, method="fork"):
        done = subprocess.run(self.runner(method), cwd=self.root, capture_output=True, text=True, timeout=60)
        return done.returncode, done.stdout + done.stderr

    def methods(self):
        return [method for method in ("fork", "forkserver") if method in multiprocessing.get_all_start_methods()]

    def test_tests_that_pass_are_all_counted(self):
        self.write("test_a.py", PASSES)
        for method in self.methods():
            with self.subTest(method=method):
                code, output = self.run_tests(method)
                self.assertEqual(code, 0, output)
                self.assertIn("All 1 tests", output)
                self.assertNotIn("skipped", output)

    def test_a_skipped_test_is_not_called_passed(self):
        self.write("test_a.py", PASSES)
        self.write("test_b.py", SKIPS)
        code, output = self.run_tests()
        self.assertEqual(code, 0, output)
        self.assertNotIn("All 2 tests", output)
        self.assertIn("1 test passed", output)
        self.assertIn("1 was skipped", output)
        self.assertIn("the fonts aren't downloaded", output)
        self.assertIn("test_needs_the_fonts", output)

    def test_the_shares_run_every_test_exactly_once(self):
        self.write("test_a.py", "import pathlib, unittest\n\nclass A(unittest.TestCase):\n" + "".join(
            f"    def test_{letter}(self):\n        with open('ran', 'a') as ran:\n            ran.write('{letter}')\n" for letter in "abcde"))
        for part, count in (("1/2", 3), ("2/2", 2)):
            done = subprocess.run([sys.executable, "Tools/test-tools.py", "--part", part], cwd=self.root,
                                  capture_output=True, text=True, timeout=60)
            self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
            self.assertIn(f"All {count} tests", done.stdout)
        self.assertEqual(sorted((self.root / "ran").read_text()), list("abcde"))

    def test_github_runs_every_share(self):
        workflow = (TOOLS.parent / ".github/workflows/repo-check.yml").read_text(encoding="utf-8")
        shares = re.findall(r"run: python3 Tools/test-tools\.py --part (\d+)/(\d+)$", workflow, re.MULTILINE)
        self.assertTrue(shares)
        self.assertEqual(sorted(shares), [(str(number), str(len(shares))) for number in range(1, len(shares) + 1)])

    def still_running(self):
        """Every process working in this folder, which only the runner and what it started do."""
        found = []
        for entry in Path("/proc").iterdir():
            if entry.name.isdigit():
                try:
                    working_in = os.readlink(entry / "cwd")
                except OSError:
                    continue
                if working_in == str(self.root.resolve()):
                    found.append(int(entry.name))
        return found

    @unittest.skipUnless(Path("/proc/self/cwd").exists(), "needs Linux's /proc to find the processes")
    def test_its_workers_stop_when_the_runner_is_killed(self):
        self.write("test_c.py", SLEEPS)
        for method in self.methods():
            with self.subTest(method=method):
                (self.root / "started").unlink(missing_ok=True)
                runner = subprocess.Popen(self.runner(method), cwd=self.root, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
                self.addCleanup(lambda: [os.kill(pid, signal.SIGKILL) for pid in self.still_running()])
                deadline = time.monotonic() + 20
                while not (self.root / "started").exists() and time.monotonic() < deadline:
                    time.sleep(0.1)
                self.assertTrue((self.root / "started").exists(), "the slow test never started")
                runner.kill()
                runner.wait()
                deadline = time.monotonic() + 10
                while self.still_running() and time.monotonic() < deadline:
                    time.sleep(0.1)
                self.assertEqual(self.still_running(), [], "processes were left running after their runner was killed")


if __name__ == "__main__":
    unittest.main()
