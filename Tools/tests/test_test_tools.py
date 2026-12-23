"""Tests for Tools/test-tools.py, the script that runs these tests, on a small folder of tests of its own.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import multiprocessing
import os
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
# Writes down each of its tests as it runs, so it shows which ran, and how often.
NOTES = ("import unittest\n\nclass {name}(unittest.TestCase):\n    pass\n\n"
         "for number in range({count}):\n"
         "    def test(self):\n"
         "        with open('ran', 'a') as ran:\n"
         "            ran.write(self.id() + '\\n')\n"
         "    setattr({name}, f'test_{{number:02}}', test)\n")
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

    def run_part(self, *arguments):
        """The exit code, what the runner said, and the tests that ran."""
        (self.root / "ran").unlink(missing_ok=True)
        done = subprocess.run([sys.executable, "Tools/test-tools.py", *arguments], cwd=self.root, capture_output=True, text=True, timeout=60)
        ran = self.root / "ran"
        return done.returncode, done.stdout + done.stderr, ran.read_text().split() if ran.exists() else []

    def test_the_parts_together_are_every_test_each_once(self):
        self.write("test_a.py", NOTES.format(name="A", count=11))
        self.write("test_b.py", NOTES.format(name="B", count=2))
        self.write("test_new_one_nobody_listed.py", NOTES.format(name="C", count=4))
        code, output, every = self.run_part()
        self.assertEqual((code, len(every), len(set(every))), (0, 17, 17), output)
        for parts in (1, 2, 3, 5, 17):
            with self.subTest(parts=parts):
                together, sizes = [], []
                for which in range(1, parts + 1):
                    code, output, ran = self.run_part("--part", f"{which}/{parts}")
                    self.assertEqual(code, 0, output)
                    self.assertIn(f"All {len(ran)} tests", output)
                    together += ran
                    sizes.append(len(ran))
                self.assertEqual(sorted(together), sorted(every))
                self.assertLessEqual(max(sizes) - min(sizes), 1, sizes)

    def test_a_part_splits_only_the_tests_the_words_chose(self):
        self.write("test_a.py", NOTES.format(name="A", count=5))
        self.write("test_b.py", NOTES.format(name="B", count=5))
        first, second = self.run_part("test_b", "--part", "1/2"), self.run_part("test_b", "--part", "2/2")
        self.assertEqual((first[0], second[0]), (0, 0), first[1] + second[1])
        self.assertEqual(sorted(first[2] + second[2]), [f"test_b.B.test_{number:02}" for number in range(5)])

    def test_a_part_that_is_not_one_is_refused(self):
        self.write("test_a.py", NOTES.format(name="A", count=3))
        for text in ("0/2", "3/2", "x/y", "1/0", "2", "1/2/3", "-1/2", "1.5/2", ""):
            with self.subTest(text=text):
                code, output, ran = self.run_part(f"--part={text}")
                self.assertEqual((code, ran), (2, []), output)
                self.assertIn(f'"{text}" isn\'t a part. Write K/N', output)
                self.assertNotIn("Traceback", output)

    def test_a_part_with_no_test_in_it_is_not_a_pass(self):
        self.write("test_a.py", NOTES.format(name="A", count=2))
        code, output, ran = self.run_part("--part", "3/3")
        self.assertEqual((code, ran), (1, []), output)
        self.assertIn("✗ Part 3/3 has no test in it: there are only 2 to split.", output)
        self.assertNotIn("passed", output)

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
