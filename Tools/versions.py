#!/usr/bin/env python3
"""Checks that the game's version and its save format agree, and says what the next build can be called.

The rule, from docs/guides/builds-and-releases.md: only a new playable build, whose number
ends in .0 (0.2.0), may change how the game saves. A fix build (0.2.1) never does. So
anybody can move between a build and its fixes, forward or back, and keep their run.

Where the numbers come from:
  - The game's version is Project Version in Config/DefaultGame.ini. The editor writes
    it there from Project Settings > Project > Description.
  - The save's versions are the "...Version" numbers in the simulation plugin's
    Public/Saving/ headers.
  - What was given out before comes from the release tags (v0.1.0). A tag is the whole
    project as it was that day, so there's no second list to keep up to date.

Usage:
  python3 Tools/versions.py            what the next build can be called, and why
  python3 Tools/versions.py --check    fails if the numbers break the rule
  python3 Tools/versions.py --release  fails unless this version can be given to somebody
  python3 Tools/versions.py --version  only the game's version
  python3 Tools/versions.py --saves    only the save's versions

Tools/check-repo.sh runs --check, so GitHub checks every push, and Tools/package-game.sh
runs --release. Its tests are in Tools/tests/. Only the Python standard library is used.
"""

import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SETTINGS = "Config/DefaultGame.ini"
SETTINGS_SECTION = "[/Script/EngineSettings.GeneralProjectSettings]"
SAVE_HEADERS = "Plugins/FeloniousSim/Source/FeloniousSim/Public/Saving"
SAVE_SECTIONS = "Plugins/FeloniousSim/Source/FeloniousSim/Private/Saving/SaveSections.cpp"
WHERE_TO_SET_IT = "Project Settings > Project > Description > Project Version"

GAME_VERSION = re.compile(r"(\d+)\.(\d+)\.(\d+)")
SAVE_VERSION = re.compile(r"\bconstexpr\s+std::uint16_t\s+(\w+)Version\s*=\s*(\d+)\s*;")
KNOWN_VERSION = re.compile(r"\breturn\s+(\w+)Version\s*;")


def git(*arguments):
    try:
        return subprocess.run(["git", *arguments], cwd=ROOT, check=True, capture_output=True, text=True).stdout
    except OSError as trouble:
        sys.exit(f"This script needs Git, and it can't be started: {trouble}")


def parse(text):
    """0.1.0 as (0, 1, 0), so that 0.10.0 comes after 0.9.0. None if it isn't three numbers."""
    match = GAME_VERSION.fullmatch(text)
    return tuple(int(part) for part in match.groups()) if match else None


def show(version):
    return ".".join(str(part) for part in version)


def project_version():
    """Project Version as the editor wrote it, or None while nobody has set it."""
    path = ROOT / SETTINGS
    if not path.is_file():
        return None
    data = path.read_bytes()
    # Unreal's settings files can be UTF-16, which starts with one of these two marks.
    text = data.decode("utf-16" if data[:2] in (b"\xff\xfe", b"\xfe\xff") else "utf-8-sig")
    section = ""
    for line in text.splitlines():
        line = line.strip()
        if line.startswith("["):
            section = line
        elif section == SETTINGS_SECTION and line.startswith("ProjectVersion="):
            return line.partition("=")[2].strip().strip('"') or None
    return None


def save_versions(tag=None):
    """The save code's version numbers, such as {"Plant": 1}: today's, or those of the build with this tag."""
    if tag:
        names = git("ls-tree", "-r", "--name-only", tag, "--", f"{SAVE_HEADERS}/").splitlines()
        texts = [git("show", f"{tag}:{name}") for name in names]
    else:
        texts = [path.read_text(encoding="utf-8") for path in sorted((ROOT / SAVE_HEADERS).glob("*.h"))]
    return {name: int(number) for text in texts for name, number in SAVE_VERSION.findall(text)}


def given_out():
    """The builds somebody has been given, oldest first, with their tags: {(0, 1, 0): "v0.1.0"}."""
    try:
        listed = git("tag", "--list")
    except subprocess.CalledProcessError as trouble:    # a copy downloaded as a zip has no .git folder
        sys.exit("The builds that were given out are marked in Git, and Git can't read this repository:\n"
                 f"  {(trouble.stderr or str(trouble)).strip()}\n"
                 "A copy downloaded as a zip has no Git in it. Clone the repository instead.")
    tags = {parse(tag.removeprefix("v")): tag for tag in listed.split()}
    return {version: tags[version] for version in sorted(version for version in tags if version)}


def newest_of_its_line(current, releases):
    """The newest build with the same first two numbers: 0.1.2 for 0.1.3. None if there isn't one."""
    return max((version for version in releases if current and version[:2] == current[:2]), default=None)


def next_versions(current, releases):
    """What the next fix build and the next playable build would be called."""
    newest = max(releases)
    fixed = newest_of_its_line(current, releases) or newest
    return (*fixed[:2], fixed[2] + 1), (newest[0], newest[1] + 1, 0)


def find_changes(current, saves, releases):
    """Returns what breaks the rule, and what changed in a way the rule allows."""
    # Until somebody raises the game's version, today's project is a fix of the last build.
    fix_of = newest_of_its_line(current, releases) if current else max(releases, default=None)
    before = fix_of or max((version for version in releases if version < current), default=None)
    if before is None:
        return [], []
    problems, allowed = [], []
    playable = show(next_versions(current, releases)[1])
    for name, old in sorted(save_versions(releases[before]).items()):
        new = saves.get(name)
        if new is None:
            problems.append(f"{name}Version was in {show(before)} and is gone. A number people's saves already use "
                            "is never renamed or removed.")
        elif new < old:
            problems.append(f"{name}Version went down from {old} to {new}, so this game would refuse every save "
                            f"from {show(before)}. A save version only goes up.")
        elif new > old and fix_of:
            problems.append(f"{name}Version went from {old} to {new} since {show(before)}. Only a new playable build "
                            f"may change how the game saves, so set the game's version to {playable} "
                            f"({WHERE_TO_SET_IT}).")
        elif new > old:
            allowed.append(f"{name}Version went from {old} to {new} since {show(before)}")
    return problems, allowed


def unknown_to_the_version_check(saves):
    """A section that CurrentVersionOf leaves out: an older build wouldn't refuse a newer save of it."""
    path = ROOT / SAVE_SECTIONS
    known = set(KNOWN_VERSION.findall(path.read_text(encoding="utf-8"))) if path.is_file() else set()
    # The file format isn't a section. The save store checks it by itself.
    return [f"{name}Version isn't in CurrentVersionOf in {SAVE_SECTIONS}, so an older build would open a newer save "
            "it can't read. Add a case for its section." for name in sorted(set(saves) - known - {"FileFormat"})]


def why_not_ready(current, releases):
    """Why this version can't be given to somebody yet, if it can't."""
    if current is None:
        return [f"The game has no version yet. Set it in {WHERE_TO_SET_IT}, such as 0.1.0 for the first build."]
    if not releases:
        return []
    fix, playable = (show(version) for version in next_versions(current, releases))
    choose = f"Set {WHERE_TO_SET_IT} to {fix} for a fix build, or {playable} for a new playable build."
    if current in releases:
        same = git("rev-parse", f"{releases[current]}^{{commit}}") == git("rev-parse", "HEAD")
        return [] if same else [f"{show(current)} was already given out, and the project has changed since. {choose}"]
    newest = newest_of_its_line(current, releases) or max(releases)
    if current < newest:
        return [f"{show(current)} is older than {show(newest)}, which was already given out. {choose}"]
    return []


def explain(current, saves, releases, allowed):
    """What the next build can be called, for a person."""
    if not releases:
        print(f"No build has been given out yet, and the game's version is {show(current) if current else 'not set'}.")
        print("The first playable build is 0.1.0.")
    else:
        fix, playable = (show(version) for version in next_versions(current, releases))
        print(f"The last build given out was {show(max(releases))}, and the game's version is "
              f"{show(current) if current else 'not set'}.")
        if allowed:
            print(f"The save has changed: {', '.join(allowed)}.")
            print("The new build opens older runs. The older build refuses new ones, and leaves them as they are.")
        elif current is None or current in releases:
            print("The save hasn't changed since. The next build can be:")
            print(f"  {fix}  a fix build")
            print(f"  {playable}  a new playable build")
        else:
            print("The save hasn't changed since, so runs move between the two builds in either direction.")
    print(f"To change the game's version: {WHERE_TO_SET_IT}. The save's versions: {list_saves(saves)}.")


def list_saves(saves):
    return ", ".join(f"{name} {number}" for name, number in sorted(saves.items()))


def main():
    parser = argparse.ArgumentParser(description="Checks the game's version against its save format.")
    choice = parser.add_mutually_exclusive_group()
    choice.add_argument("--check", action="store_true", help="fail if the numbers break the rule")
    choice.add_argument("--release", action="store_true", help="fail unless this version can be given to somebody")
    choice.add_argument("--version", action="store_true", help="print only the game's version")
    choice.add_argument("--saves", action="store_true", help="print only the save's versions")
    wanted = parser.parse_args()

    written = project_version()
    saves = save_versions()
    if wanted.version:
        print(written or "")
        return 0
    if wanted.saves:
        print(list_saves(saves))
        return 0

    current = parse(written) if written else None
    releases = given_out()
    problems, allowed = [], []
    if written and current is None:
        problems.append(f"The game's version is {written}, and it has to be three numbers, such as 0.1.0 "
                        f"({WHERE_TO_SET_IT}).")
    elif not saves:
        problems.append(f"No save versions found in {SAVE_HEADERS}. If the save code moved, change SAVE_HEADERS in "
                        "Tools/versions.py.")
    else:
        problems, allowed = find_changes(current, saves, releases)
        problems += unknown_to_the_version_check(saves)
        if wanted.release:
            problems += why_not_ready(current, releases)

    if problems:
        for problem in problems:
            print(f"  ✗ {problem}")
        return 1
    if wanted.check or wanted.release:
        print(f"  ✓ Versions: the game is {show(current) if current else 'not numbered yet'}, "
              f"{f'the last build given out is {show(max(releases))}' if releases else 'no build has been given out'}, "
              f"and the save's {len(saves)} version numbers agree.")
    else:
        explain(current, saves, releases, allowed)
    return 0


if __name__ == "__main__":
    sys.exit(main())
