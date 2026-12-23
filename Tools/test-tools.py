#!/usr/bin/env python3
"""Runs every test in Tools/tests, several at once: one for each processor core.

    python3 Tools/test-tools.py                  every test
    python3 Tools/test-tools.py test_check_data  only the tests whose name has these words in it
    python3 Tools/test-tools.py --part 1/2       every second test; with --part 2/2, the rest

They are the same tests as `python3 -m unittest discover -s Tools/tests`, which runs them one after another
and takes over four minutes, because most of them read all the data tables again.
"""

import argparse
import concurrent.futures
import multiprocessing
import os
import sys
import threading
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


def stop_with_the_runner():
    """Ends this worker once the runner that started it is gone. A killed runner can't tell its workers to stop, and they
    would wait for work for ever, with every data table in memory. Asked through multiprocessing, because a worker's
    parent process is the runner only when it was made by copying it: since Python 3.14 a helper process makes them."""
    multiprocessing.parent_process().join()
    os._exit(1)


def get_ready():
    global mine
    threading.Thread(target=stop_with_the_runner, daemon=True).start()
    mine = every_test()


def run_one(place, name):
    """Runs one test. Gives back how many ran (a test that can't start counts as none), what went wrong, and the tests
    that skipped themselves with their reason: a skipped test checked nothing, so it isn't a pass."""
    test = mine[place]
    if test.id() != name:
        return 0, [f"{name}: this process found {test.id()} in its place."], []
    result = unittest.TestResult()
    unittest.TestSuite([test]).run(result)
    wrong = [f"{case.id()}\n{trace}" for case, trace in result.errors + result.failures]
    wrong += [f"{case.id()}\nIt was expected to fail, and passed." for case in result.unexpectedSuccesses]
    return result.testsRun, wrong, [f"{case.id()}: {reason}" for case, reason in result.skipped]


def share(text):
    """Reads "--part 2/3": the second of three equal shares of the tests."""
    number, slash, of = text.partition("/")
    if not (slash and number.isdecimal() and of.isdecimal() and 1 <= int(number) <= int(of)):
        raise argparse.ArgumentTypeError(f"write a share such as 1/2, not {text}")
    return int(number), int(of)


def main():
    parser = argparse.ArgumentParser(description="Runs every test in Tools/tests, several at once.")
    parser.add_argument("words", nargs="*", help="run only the tests whose name has one of these words in it")
    parser.add_argument("--part", type=share, default=(1, 1), metavar="N/M",
                        help="run share N of M, so that GitHub can run the shares side by side")
    options = parser.parse_args()
    words, (number, of) = options.words, options.part
    names = [test.id() for test in every_test()]
    chosen = [(place, name) for place, name in enumerate(names) if not words or any(word in name for word in words)]
    # Dealt out like cards, so the slow tests of one file don't all land in the same share.
    chosen = chosen[number - 1::of]
    if not chosen:
        print(f"  ✗ No test in Tools/tests has {' or '.join(words) or 'a name'} in its name.")
        return 1
    start, ran, wrong, skipped = time.monotonic(), 0, [], []
    with concurrent.futures.ProcessPoolExecutor(os.cpu_count(), initializer=get_ready) as pool:
        for count, problems, skips in pool.map(run_one, *zip(*chosen)):
            ran += count
            wrong += problems
            skipped += skips
    for problem in wrong:
        print(f"  ✗ {problem}")
    seconds = round(time.monotonic() - start)
    if wrong or ran != len(chosen):
        print(f"  ✗ {len(wrong)} problem{'' if len(wrong) == 1 else 's'}. {ran} of {len(chosen)} tests ran, in {seconds} seconds.")
        return 1
    if skipped:
        passed = ran - len(skipped)
        print(f"  ✓ {passed} test{'' if passed == 1 else 's'} passed in {seconds} seconds. {len(skipped)} {'was' if len(skipped) == 1 else 'were'} skipped, "
              f"and checked nothing here:")
        for skip in skipped:
            print(f"      - {skip}")
        return 0
    which = "" if of == 1 else f" in share {number} of {of}"
    print(f"  ✓ All {ran} tests of the scripts in Tools{which} passed in {seconds} seconds.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
