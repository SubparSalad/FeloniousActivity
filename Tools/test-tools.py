#!/usr/bin/env python3
"""Runs every test of the scripts in Tools/, several at a time.

One after another they take over four minutes, because most of them break a copy of the data
tables and run a whole check on it. Side by side, on all of the computer's cores, they take about
a minute. Every test runs, and the last line says how many there were.

Run it from anywhere:
  python3 Tools/test-tools.py                    every test
  python3 Tools/test-tools.py test_check_data    one file of Tools/tests/, or several

GitHub runs it on every push. Only the Python standard library is used.
"""

import os
import re
import subprocess
import sys
import unittest
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

TESTS = Path(__file__).resolve().parent / "tests"
AT_ONCE = 6     # tests of one class handed to one Python. Fewer spread better, more start faster.


def all_tests(suite):
    for item in suite:
        if isinstance(item, unittest.TestSuite):
            yield from all_tests(item)
        else:
            yield item


def run(names):
    """Runs some tests in a Python of their own. Returns how many ran, whether all is well, and what it printed."""
    result = subprocess.run([sys.executable, "-m", "unittest", *names], cwd=TESTS, capture_output=True, text=True)
    said = re.search(r"^Ran (\d+) tests? in", result.stderr, re.MULTILINE)
    ran = int(said[1]) if said else 0
    return ran, result.returncode == 0 and ran == len(names), result.stdout + result.stderr


def main():
    files = [name.removesuffix(".py") for name in sys.argv[1:]] or sorted(path.stem for path in TESTS.glob("test_*.py"))
    for name in files:
        if not (TESTS / f"{name}.py").is_file():
            print(f"There is no test file Tools/tests/{name}.py.")
            return 2
    sys.path.insert(0, str(TESTS))
    loader = unittest.TestLoader()
    suite = loader.loadTestsFromNames(files)
    if loader.errors:
        print("\n".join(loader.errors))
        return 1

    classes = {}
    for test in all_tests(suite):
        classes.setdefault(test.id().rsplit(".", 1)[0], []).append(test.id())
    total = sum(len(names) for names in classes.values())
    if not total:
        print("Found no tests to run.")
        return 1
    batches = [names[start:start + AT_ONCE] for names in classes.values() for start in range(0, len(names), AT_ONCE)]
    ran, broken = 0, 0
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 1) as pool:
        for names, (count, fine, output) in zip(batches, pool.map(run, batches)):
            ran += count
            if not fine:
                broken += 1
                print(f"In {', '.join(names)}:\n{output}")
    if broken or ran != total:
        print(f"✗ Something failed. {ran} of {total} tests ran, and the output of each group with a problem is above.")
        return 1
    print(f"✓ All {total} tests of the scripts passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
