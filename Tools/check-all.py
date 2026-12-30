"""Runs GitHub's checks on your PC, so a pull request can be pushed once, when it's finished.

    python3 Tools/check-all.py               the checks GitHub would run for what this branch changes
    python3 Tools/check-all.py --all         every check
    python3 Tools/check-all.py --browser     what the branch needs, and the browser check as well
    python3 Tools/check-all.py --list        only say what would run

It reads which files each check watches from .github/workflows, so it skips what GitHub skips. A check whose tool
isn't installed here counts as not passed. Every check runs even after one has failed.
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

# Every check on GitHub: its workflow, then what it runs there as (command, settings, programs it needs).
# Tools/tests/test_github_checks.py fails when a workflow runs a script that isn't listed here.
CHECKS = {
    "repo-check": [
        ("bash Tools/check-repo.sh", {}, []),
        ("python3 Tools/make-studio-plan.py --check", {}, []),
        ("python3 Tools/later-props.py --check", {}, []),
        ("python3 Tools/make-world-map.py --check", {}, []),
        ("python3 Tools/test-tools.py", {}, []),
    ],
    "sim-tests": [
        ("bash Tools/test-sim.sh", {"CXX": "clang++"}, ["clang++"]),
        ("bash Tools/test-sim.sh", {"CXX": "g++"}, ["g++"]),
        ("bash Tools/replay-session.sh --example careful", {}, []),
        ("bash Tools/stress-saves/run.sh suite", {}, ["clang++", "make"]),
        ("bash Tools/sim-speed.sh", {}, ["g++"]),
    ],
    "balance-sweep": [
        ("bash Tools/balance-sweep.sh --quick", {}, []),
        ("bash Tools/long-game.sh --quick", {}, []),
    ],
    "unreal-check": [
        ("python3 Tools/check-unreal.py --with-self-test", {}, ["clang++"]),
    ],
    "prototype-tests": [
        ("bash Tools/test-prototype.sh", {}, ["node"]),
    ],
}


def watched(text):
    """The files listed for pull requests in a workflow. None when every pull request runs it."""
    found = re.search(r"^  pull_request:\n(?:    types: .*\n)?    paths:\n((?:      - .*\n)+)", text, re.MULTILINE)
    return [line.strip()[2:].strip('"') for line in found[1].splitlines()] if found else None


def pattern(line):
    """A line of GitHub's list as a regular expression: ** crosses folders, * stays in one."""
    text = re.escape(line).replace(r"\*\*/", "(?:.*/)?").replace(r"\*\*", ".*").replace(r"\*", "[^/]*")
    return re.compile(text + r"\Z")


def git(*words):
    return subprocess.run(["git", *words], cwd=ROOT, check=True, capture_output=True, text=True).stdout


def changed_files():
    """What this branch changes: commits since it left main, and what isn't committed yet."""
    try:
        base = git("merge-base", "origin/main", "HEAD").strip()
    except subprocess.CalledProcessError:
        return None
    names = git("diff", "--name-only", "--no-renames", "-z", base).split("\0")
    names += git("ls-files", "--others", "--exclude-standard", "-z").split("\0")
    return sorted({name for name in names if name})


def wanted(files):
    """The checks these files call for. All of them when the files aren't known."""
    names = []
    for name in CHECKS:
        lines = watched((ROOT / ".github/workflows" / f"{name}.yml").read_text(encoding="utf-8"))
        if files is None or lines is None or any(pattern(line).match(file) for line in lines for file in files):
            names.append(name)
    return names


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--all", action="store_true", help="every check, whatever changed")
    parser.add_argument("--browser", action="store_true", help="the browser check too")
    parser.add_argument("--list", action="store_true", help="only say what would run")
    asked = parser.parse_args()

    files = None if asked.all else changed_files()
    if files is None and not asked.all:
        print("Can't find origin/main, so everything runs.")
    names = wanted(files)
    if asked.browser and "prototype-tests" not in names:
        names.append("prototype-tests")
    print("Checks to run: " + ", ".join(names))
    if asked.list:
        return 0

    failed, missing = [], []
    for name in names:
        for command, settings, needs in CHECKS[name]:
            words = " ".join([*(f"{key}={value}" for key, value in settings.items()), command])
            absent = [program for program in needs if not shutil.which(program)]
            if absent:
                missing.append(f"{words} (needs {', '.join(absent)})")
                continue
            print(f"\n=== {words}", flush=True)
            if subprocess.run(command.split(), cwd=ROOT, env={**os.environ, **settings}).returncode:
                failed.append(words)

    print()
    for words in failed:
        print(f"FAILED   {words}")
    for words in missing:
        print(f"NOT RUN  {words}")
    if failed or missing:
        return 1
    print("Everything passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
