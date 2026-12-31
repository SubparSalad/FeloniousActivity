#!/usr/bin/env python3
"""Reads the results Unreal's test run leaves behind and says them in plain words.

Tools/test-unreal.sh runs this after the tests. Unreal writes index.json, one entry for each
test and totals for all of them, and the script puts everything Unreal printed beside it in
unreal.log.

Usage: python3 Tools/unreal-test-results.py Saved/TestResults --name FeloniousActivity --unreal-said 0

Ends with 0 only when every test the editor can run, of those in the code whose name starts like that, ran,
passed and logged no error, and Unreal's own totals and ending agree.
"""

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
# A test's name, then its flags.
WRITTEN_TEST = re.compile(r'\bIMPLEMENT_\w*AUTOMATION_TEST\w*\s*\(\s*\w+\s*,\s*(?:\w+\s*,\s*)?(?:TEXT\s*\(\s*)?"([^"]+)"([^)]*(?:\)\s*,[^)]*)?)\)')


def written_tests(name):
    """The tests in the C++ whose names start like this: those the editor runs, and those only a running game does."""
    editor, game = set(), set()
    for folder in ("Source", "Plugins"):
        for path in (ROOT / folder).rglob("*.cpp"):
            code = re.sub(r"//[^\n]*|/\*.*?\*/", "", path.read_text(encoding="utf-8", errors="replace"), flags=re.S)
            for test, rest in WRITTEN_TEST.findall(code):
                if test.startswith(name):
                    (game if "ClientContext" in rest and "EditorContext" not in rest else editor).add(test)
    return editor, game


def messages(test, kinds):
    """What a test said: its events of these kinds, without repeats."""
    found = []
    for entry in test.get("entries") or []:
        event = entry.get("event") or {}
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
        report = json.loads((options.folder / "index.json").read_text(encoding="utf-8-sig"))
    except FileNotFoundError:
        print("  ✗ Unreal stopped before it finished the tests. The lines that look most like the reason:")
        for line in why_nothing_ran(log):
            print(f"      {line}")
        print(f"\nEverything it said is in {log}. Give that to Claude.")
        return 1
    except json.JSONDecodeError as error:
        print(f"  ✗ The results in {options.folder / 'index.json'} are cut off or broken ({error}). Run the tests again.")
        return 1
    if not isinstance(report, dict) or not isinstance(report.get("tests", []), list):
        print(f"  ✗ The results in {options.folder / 'index.json'} don't look the way they should. Give Claude that file.")
        return 1

    tests = [test for test in report.get("tests", []) if isinstance(test, dict)]
    if not tests:
        print(f"  ✗ Unreal found no test whose name starts with {options.name}. Check the spelling, and that the test module "
              "is switched on and built (docs/guides/tests-in-unreal.md).")
        return 1

    bad = 0
    ran = set()
    for test in sorted(tests, key=lambda each: str(each.get("fullTestPath"))):
        name, state = str(test.get("fullTestPath") or "a test without a name"), str(test.get("state") or "no result")
        ran.add(name)
        errors = messages(test, {"error"})
        if state == "Success" and not errors:
            notes = messages(test, {"warning"})
            print(f"  ✓ {name}" + (f" ({len(notes)} warning{'s' if len(notes) > 1 else ''})" if notes else ""))
            continue
        bad += 1
        said = "Unreal calls it a pass, but it logged an error" if state == "Success" else "failed" if state.lower().startswith("fail") else f"didn't finish ({state})"
        print(f"  ✗ {name}: {said}")
        for message in errors or ["It gave no reason. Look for its name in the log."]:
            print(f"      {message}")

    # A test with several cases is listed once for each, with the case after its name.
    in_editor, in_game = written_tests(options.name)
    if in_game:
        print(f"  - Not run here, because they need the game running: {', '.join(sorted(in_game))}. "
              "The top of each one's file says how to run it.")
    for name in sorted(in_editor):
        if not any(each == name or each.startswith(name + ".") for each in ran):
            bad += 1
            print(f"  ✗ {name}: it's in the code, but Unreal didn't run it. Is the last build up to date?")

    print()
    if bad:
        print(f"{bad} test{'s' if bad > 1 else ''} didn't pass. Everything Unreal said is in {log}.")
        return 1
    totals = [f"{key}: {report[key]}" for key in ("failed", "notRun", "inProcess") if report.get(key)]
    if totals:
        print(f"Every test listed here passed, but Unreal's own count says {', '.join(totals)}. Give Claude {options.folder}.")
        return 1
    if options.unreal_said != 0:
        print(f"Every test passed, but Unreal itself ended with the error number {options.unreal_said}, so something went wrong "
              f"around them. Give Claude {log}.")
        return 1
    print(f"All {len(tests)} tests passed." if len(tests) > 1 else "The test passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
