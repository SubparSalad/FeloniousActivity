"""Tests for Tools/package-game.sh, with a stand-in for Unreal that makes the same files in a second.

Only Unreal is pretend: the repository, Git, the version check and the archive are real.
What Unreal itself does with these flags can only be tested on a PC that has it.
"""

import os
import shutil
import subprocess
import tarfile
import tempfile
import unittest
from pathlib import Path

from test_versions import Repository, TOOLS

# Does what RunUAT.sh does as far as the script can see: takes the flags, prints a log, and
# leaves the staged game in the archive folder and the symbol files in the project.
UNREAL_STAND_IN = r"""#!/usr/bin/env bash
printf '%s\n' "$@" > "$UNREAL_ARGUMENTS"
kind=Development
for argument in "$@"; do
  case "$argument" in
    -archivedirectory=*) out="${argument#*=}" ;;
    -clientconfig=*) kind="${argument#*=}" ;;
    -project=*) project="${argument#*=}" ;;
  esac
done
echo "LogCook: Display: Cooked packages 812"
[[ "${UNREAL_DOES:-}" == "fail" ]] && { echo "AutomationTool exiting with ExitCode=25 (Error_UnknownCookFailure)"; exit 25; }
[[ "${UNREAL_DOES:-}" == "make nothing" ]] && exit 0
[[ "${UNREAL_DOES:-}" == "make the wrong kind" ]] && kind=Development
name="$(basename "$project" .uproject)"
binary="$name"
[[ "$kind" != "Development" ]] && binary="$name-Linux-$kind"
built="$(dirname "$project")/Binaries/Linux"
mkdir -p "$out/Linux/$name/Binaries/Linux" "$out/Linux/Engine" "$built"
echo "the game" | tee "$built/$binary" > "$out/Linux/$name/Binaries/Linux/$binary"
echo "readable names" | tee "$built/$binary.debug" > "$built/$binary.sym"
printf '#!/bin/sh\necho playing\n' > "$out/Linux/$name.sh"
chmod +x "$out/Linux/$name.sh" "$out/Linux/$name/Binaries/Linux/$binary"
"""
BUILD_VERSION = ('{"MajorVersion": 5, "MinorVersion": 9, "PatchVersion": 2, "Changelist": 1, "CompatibleChangelist": 1,'
                 ' "IsLicenseeVersion": 0, "IsPromotedBuild": 1, "BranchName": "++UE5+Release-5.9"}')


class PackageGameTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        base = Path(folder.name)
        self.builds, self.unreal, self.arguments = base / "Builds", base / "Unreal Engine", base / "arguments"
        self.home = base / "home"
        self.home.mkdir()

        self.repo = Repository(base / "game")
        for name in ("package-game.sh", "unreal-env.sh"):
            shutil.copy(TOOLS / name, self.repo.root / "Tools" / name)
        shutil.copy(TOOLS.parent / ".gitignore", self.repo.root / ".gitignore")
        self.repo.write("FeloniousActivity.uproject", "{}")
        self.repo.write("SourceArt/UI/Fonts/Inter-License.txt", "free to ship")
        self.repo.write("docs/legal/credits.txt", "Copyright 1998 – {YEAR}, Epic Games, Inc.\n")
        self.repo.game_version("0.1.0")
        self.repo.saves(Plant=1, Heat=1)
        self.repo.commit()

        self.program("Engine/Binaries/Linux/UnrealEditor", "#!/bin/sh\n")
        self.program("Engine/Build/BatchFiles/RunUAT.sh", UNREAL_STAND_IN)
        (self.unreal / "Engine/Build/Build.version").write_text(BUILD_VERSION, encoding="utf-8")

        # The script looks for an open editor on the whole computer. Here it only finds what this test started: tests run side by
        # side, and whoever runs them may have the real editor open.
        self.look = base / "bin"
        self.look.mkdir()
        (self.look / "pgrep").write_text(f'#!/bin/sh\nexec "{shutil.which("pgrep")}" -P {os.getpid()} "$@"\n', encoding="utf-8")
        (self.look / "pgrep").chmod(0o755)

    def program(self, name, text):
        path = self.unreal / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
        path.chmod(0o755)

    def package(self, *arguments, pushed=True, script="Tools/package-game.sh", without=(), **environment):
        if pushed:      # as after Sync Changes: GitHub has the last commit
            self.repo.git("update-ref", "refs/remotes/origin/main", "HEAD")
        settings = {**os.environ, "HOME": str(self.home), "UE_ROOT": str(self.unreal), "BUILDS_DIR": str(self.builds),
                    "UNREAL_ARGUMENTS": str(self.arguments), "PATH": f"{self.look}{os.pathsep}{os.environ['PATH']}", **environment}
        done = subprocess.run(
            ["bash", str(script), *arguments], cwd=self.repo.root, capture_output=True, text=True,
            env={name: value for name, value in settings.items() if name not in without})
        self.output = done.stdout + done.stderr
        return done.returncode

    def assert_packages(self, *arguments, **environment):
        self.assertEqual(self.package(*arguments, **environment), 0, self.output)

    def assert_refuses(self, *arguments, naming, **environment):
        """Stops before Unreal starts, so nobody waits half an hour to be told."""
        self.arguments.unlink(missing_ok=True)
        self.assertNotEqual(self.package(*arguments, **environment), 0, self.output)
        self.assertFalse(self.arguments.exists(), "Unreal was started")
        for words in naming:
            self.assertIn(words, self.output)

    def flags(self):
        return self.arguments.read_text(encoding="utf-8").splitlines()

    def only_build(self):
        builds = list(self.builds.iterdir())
        self.assertEqual(len(builds), 1, builds)
        return builds[0]

    # Wherever and however it's started

    def test_through_a_link_it_still_finds_the_project(self):
        link = self.builds.parent / "package-game"      # as a ~/bin folder or a launcher holds one
        link.symlink_to(self.repo.root / "Tools/package-game.sh")
        self.assert_packages(script=link)
        self.assertIn(f"-project={self.repo.root}/FeloniousActivity.uproject", self.flags())

    def test_without_home_it_packages_when_the_builds_folder_is_named(self):
        self.assert_packages(without=("HOME",))
        self.only_build()

    def test_without_home_or_a_builds_folder_it_says_what_to_set(self):
        self.assert_refuses(naming=("BUILDS_DIR",), without=("HOME", "BUILDS_DIR"))
        self.assertNotIn("unbound variable", self.output)

    # A test build, for the developer

    def test_a_test_build_is_a_development_build_in_a_folder_of_its_own(self):
        self.assert_packages()
        build = self.only_build()
        self.assertRegex(build.name, r"^test-\d{4}-\d\d-\d\d-\d{4}$")
        self.assertTrue(os.access(build / "Linux/FeloniousActivity.sh", os.X_OK))
        self.assertIn("-clientconfig=Development", self.flags())
        self.assertIn(f"-project={self.repo.root}/FeloniousActivity.uproject", self.flags())

    def test_a_test_build_keeps_the_names_that_make_its_crash_logs_readable(self):
        self.assert_packages()
        self.assertNotIn("-nodebuginfo", self.flags())

    def test_a_test_build_can_have_uncommitted_changes_and_says_so(self):
        self.repo.write("Data/Core/DT_GameRules.csv", "Name\n")
        self.assert_packages()
        self.assertIn("uncommitted", self.output)
        self.assertIn("uncommitted", (self.only_build() / "Linux/build-info.txt").read_text(encoding="utf-8"))

    def test_a_test_build_needs_no_version(self):
        self.repo.game_version(None)
        self.repo.commit()
        self.assert_packages()

    def test_a_test_build_saves_in_its_own_folder(self):
        self.assert_packages()
        self.assertIn(f"{self.only_build()}/Linux/FeloniousActivity/Saved/", self.output)

    # A build for somebody else

    def test_a_shipping_build_is_named_after_its_version(self):
        self.assert_packages("--shipping")
        self.assertTrue((self.builds / "0.1.0/Linux/FeloniousActivity.sh").is_file())
        self.assertIn("-clientconfig=Shipping", self.flags())
        self.assertIn("-nodebuginfo", self.flags())

    def test_the_file_to_hand_over_holds_the_game_and_can_be_run_once_unpacked(self):
        self.assert_packages("--shipping")
        unpacked = self.builds / "unpacked"
        with tarfile.open(self.builds / "0.1.0/FeloniousActivity-0.1.0-linux.tar.gz") as archive:
            self.assertEqual({name.split("/")[0] for name in archive.getnames()}, {"FeloniousActivity-0.1.0"})
            archive.extractall(unpacked, filter="data")
        game = unpacked / "FeloniousActivity-0.1.0"
        played = subprocess.run([game / "FeloniousActivity.sh"], capture_output=True, text=True)
        self.assertEqual(played.stdout, "playing\n")
        self.assertTrue((game / "build-info.txt").is_file())
        self.assertEqual((game / "Licenses/Inter-License.txt").read_text(encoding="utf-8"), "free to ship")
        self.assertRegex((game / "Licenses/Credits.txt").read_text(encoding="utf-8"),
                         r"^Copyright 1998 – 20\d\d, Epic Games, Inc\.\n$")
        self.assertEqual(list(unpacked.rglob("*.debug")) + list(unpacked.rglob("*.sym")), [])

    def test_a_shipping_build_keeps_the_files_that_make_a_crash_readable(self):
        self.assert_packages("--shipping")
        kept = {path.name for path in (self.builds / "0.1.0/Symbols").iterdir()}
        self.assertEqual(kept, {"FeloniousActivity-Linux-Shipping", "FeloniousActivity-Linux-Shipping.debug",
                                "FeloniousActivity-Linux-Shipping.sym"})

    def test_a_shipping_build_saves_in_the_home_folder(self):
        self.assert_packages("--shipping")
        self.assertIn("~/.config/Epic/FeloniousActivity/Saved/", self.output)

    def test_the_build_says_what_it_is(self):
        self.assert_packages("--shipping")
        info = (self.builds / "0.1.0/Linux/build-info.txt").read_text(encoding="utf-8")
        commit = subprocess.run(["git", "rev-parse", "HEAD"], cwd=self.repo.root, capture_output=True, text=True).stdout
        for words in ("0.1.0", "Shipping", commit.strip(), "5.9.2", "FileFormat 1, Heat 1, Plant 1"):
            self.assertIn(words, info)
        self.assertNotIn("uncommitted", info)

    def test_a_shipping_build_refuses_uncommitted_changes(self):
        self.repo.write("Data/Core/DT_GameRules.csv", "Name\n")
        self.assert_refuses("--shipping", naming=["Data/Core/DT_GameRules.csv"])

    def test_a_shipping_build_refuses_a_commit_that_is_not_on_github_yet(self):
        self.repo.git("update-ref", "refs/remotes/origin/main", "HEAD")
        self.repo.write("notes.md", "one more thing\n")
        self.repo.commit()
        self.arguments.unlink(missing_ok=True)
        self.assertNotEqual(self.package("--shipping", pushed=False), 0, self.output)
        self.assertFalse(self.arguments.exists(), "Unreal was started")
        self.assertIn("isn't on GitHub yet", self.output)
        self.assertIn("Sync Changes", self.output)

    def test_a_shipping_build_refuses_a_repository_that_was_never_pushed(self):
        self.arguments.unlink(missing_ok=True)
        self.assertNotEqual(self.package("--shipping", pushed=False), 0, self.output)
        self.assertFalse(self.arguments.exists(), "Unreal was started")
        self.assertIn("isn't on GitHub yet", self.output)

    def test_a_test_build_can_be_made_from_a_commit_that_is_not_pushed(self):
        self.assert_packages(pushed=False)

    def test_a_shipping_build_refuses_a_version_already_given_out(self):
        self.repo.git("tag", "v0.1.0")
        self.repo.commit()
        self.assert_refuses("--shipping", naming=["0.1.0", "0.1.1"])

    def test_a_shipping_build_never_replaces_another(self):
        self.assert_packages("--shipping")
        before = (self.builds / "0.1.0/Linux/build-info.txt").stat().st_mtime_ns
        self.assert_refuses("--shipping", naming=["0.1.0"])
        self.assertEqual((self.builds / "0.1.0/Linux/build-info.txt").stat().st_mtime_ns, before)

    # When something goes wrong

    def test_a_failed_build_says_where_its_log_is_and_can_be_tried_again(self):
        self.assertNotEqual(self.package("--shipping", UNREAL_DOES="fail"), 0)
        self.assertFalse((self.builds / "0.1.0").exists())
        log = next(self.builds.rglob("package.log"))
        self.assertIn(str(log), self.output)
        self.assertIn("ExitCode=25", log.read_text(encoding="utf-8"))
        self.assert_packages("--shipping")
        self.assertEqual(self.only_build().name, "0.1.0")

    def test_notices_when_unreal_says_yes_but_made_nothing(self):
        self.assertNotEqual(self.package(UNREAL_DOES="make nothing"), 0)
        self.assertIn("FeloniousActivity.sh", self.output)

    def test_notices_a_shipping_build_that_came_out_as_development(self):
        self.assertNotEqual(self.package("--shipping", UNREAL_DOES="make the wrong kind"), 0)
        self.assertIn("FeloniousActivity-Linux-Shipping", self.output)
        self.assertFalse((self.builds / "0.1.0").exists())

    def test_warns_while_the_editor_is_open_because_unsaved_work_is_left_out(self):
        editor = subprocess.Popen(["bash", "-c", "exec -a 'UnrealEditor /x/FeloniousActivity.uproject' sleep 60"])
        self.addCleanup(editor.wait)
        self.addCleanup(editor.terminate)
        self.assert_packages()
        self.assertIn("editor is open", self.output)

    def test_says_nothing_about_the_editor_while_it_is_closed(self):
        self.assert_packages()
        self.assertNotIn("editor is open", self.output)

    def test_never_packages_into_the_repository(self):
        self.assert_refuses(naming=["BUILDS_DIR"], BUILDS_DIR=str(self.repo.root / "Builds"))

    def test_explains_itself_when_asked_for_something_it_does_not_know(self):
        self.assert_refuses("--windows", naming=["--windows", "--shipping"])


if __name__ == "__main__":
    unittest.main()
