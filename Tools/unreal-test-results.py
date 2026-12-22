#!/usr/bin/env python3
"""Reads the results Unreal's test run leaves behind and says them in plain words.

Tools/test-unreal.sh runs this after the tests. Unreal writes index.json, one entry for each
test, and the script puts everything Unreal printed beside it in unreal.log.

Usage: python3 Tools/unreal-test-results.py Saved/TestResults --name FeloniousActivity --unreal-said 0
Ends with 0 only when at least one test ran and every one of them passed.
"""

import argparse
import json
import re
import sys
from pathlib import Path


def messages(test, kinds):
    """What a test complained about: its events of these kinds, without repeats."""
    found = []
    for entry in test.get("entries", []):
        event = entry.get("event", {})
        if str(event.get("type", "")).lower() in kinds and event.get("message") not in found:
            found.append(event.get("message"))
    return found


def why_nothing_ran(log):
    """The lines worth reading when Unreal stopped before it got to the tests."""
    lines = log.read_text(encoding="utf-8", errors="replace").splitlines() if log.is_file() else []
    telling = [line for line in lines if re.search(r"\berror\b|fatal|incompatible|missing or built|No automation tests matched", line, re.I)]
    return (telling or lines)[-15:]


def main():
    parser = argparse.ArgumentParser(description="Says how Unreal's test run went.")
    parser.add_argument("folder", type=Path)
    parser.add_argument("--name", default="FeloniousActivity")
    parser.add_argument("--unreal-said", type=int, default=0, help="the number Unreal ended with")
    options = parser.parse_args()
    log = options.folder / "unreal.log"

    try:
        # Unreal can start the file with an invisible mark, which utf-8-sig skips.
        tests = json.loads((options.folder / "index.json").read_text(encoding="utf-8-sig")).get("tests", [])
    except FileNotFoundError:
        print("  ✗ Unreal stopped before it finished the tests. The lines that look most like the reason:")
        for line in why_nothing_ran(log):
            print(f"      {line}")
        print(f"\nEverything it said is in {log}. Give that to Claude.")
        return 1
    except json.JSONDecodeError as error:
        print(f"  ✗ The results in {options.folder / 'index.json'} are cut off or broken ({error}). Run the tests again.")
        return 1

    if not tests:
        print(f"  ✗ Unreal found no test whose name starts with {options.name}. Check the spelling, and that the test module "
              "is switched on and built (docs/guides/tests-in-unreal.md).")
        return 1

    bad = skipped = 0
    for test in sorted(tests, key=lambda each: each.get("fullTestPath", "")):
        name, state = test.get("fullTestPath", "a test without a name"), test.get("state", "no result")
        if state == "Success":
            notes = messages(test, {"warning"})
            print(f"  ✓ {name}" + (f" ({len(notes)} warning{'s' if len(notes) > 1 else ''})" if notes else ""))
            continue
        if state == "Skipped":
            skipped += 1
            print(f"  - {name}: skipped")
            continue
        bad += 1
        print(f"  ✗ {name}: {'failed' if state.lower().startswith('fail') else state}")
        for message in messages(test, {"error"}) or ["It gave no reason. Look for its name in the log."]:
            print(f"      {message}")

    print()
    if bad:
        print(f"{bad} of {len(tests)} {'tests' if len(tests) > 1 else 'test'} didn't pass. Everything Unreal said is in {log}.")
        return 1
    passed = len(tests) - skipped
    if not passed:
        print("Every test was skipped, so nothing was checked.")
        return 1
    if options.unreal_said != 0:
        print(f"All {passed} tests passed, but Unreal itself ended with the error number {options.unreal_said}, so something went wrong "
              f"around them. Give Claude {log}.")
        return 1
    print(f"All {passed} tests passed." if passed > 1 else "The test passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
