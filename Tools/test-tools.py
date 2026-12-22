#!/usr/bin/env python3
"""Runs every test in Tools/tests, several at once: one for each processor core.

    python3 Tools/test-tools.py                  every test
    python3 Tools/test-tools.py test_check_data  only the tests whose name has these words in it

They are the same tests as `python3 -m unittest discover -s Tools/tests`, which runs them one after another
and takes over four minutes, because most of them read all the data tables again.
"""

import argparse
import concurrent.futures
import os
import sys
import time
import unittest
from pathlib import Path

TESTS = Path(__file__).resolve().parent / "tests"


def every_test():
    """The tests in the order unittest finds them, which is the same in every process."""
    found, waiting = [], [unittest.TestLoader().discover(str(TESTS))]
    while waiting:
        item = waiting.pop()
        if isinstance(item, unittest.TestSuite):
            waiting.extend(reversed(list(item)))
        else:
            found.append(item)
    return found


def get_ready():
    global mine
    mine = every_test()


def run_one(place, name):
    """Runs one test. Gives back how many ran (a test that can't start counts as none) and what went wrong."""
    test = mine[place]
    if test.id() != name:
        return 0, [f"{name}: this process found {test.id()} in its place."]
    result = unittest.TestResult()
    unittest.TestSuite([test]).run(result)
    wrong = [f"{case.id()}\n{trace}" for case, trace in result.errors + result.failures]
    wrong += [f"{case.id()}\nIt was expected to fail, and passed." for case in result.unexpectedSuccesses]
    return result.testsRun, wrong


def main():
    parser = argparse.ArgumentParser(description="Runs every test in Tools/tests, several at once.")
    parser.add_argument("words", nargs="*", help="run only the tests whose name has one of these words in it")
    words = parser.parse_args().words
    names = [test.id() for test in every_test()]
    chosen = [(place, name) for place, name in enumerate(names) if not words or any(word in name for word in words)]
    if not chosen:
        print(f"  ✗ No test in Tools/tests has {' or '.join(words) or 'a name'} in its name.")
        return 1
    start, ran, wrong = time.monotonic(), 0, []
    with concurrent.futures.ProcessPoolExecutor(os.cpu_count(), initializer=get_ready) as pool:
        for count, problems in pool.map(run_one, *zip(*chosen)):
            ran += count
            wrong += problems
    for problem in wrong:
        print(f"  ✗ {problem}")
    seconds = round(time.monotonic() - start)
    if wrong or ran != len(chosen):
        print(f"  ✗ {len(wrong)} problem{'' if len(wrong) == 1 else 's'}. {ran} of {len(chosen)} tests ran, in {seconds} seconds.")
        return 1
    print(f"  ✓ All {ran} tests of the scripts in Tools passed in {seconds} seconds.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
