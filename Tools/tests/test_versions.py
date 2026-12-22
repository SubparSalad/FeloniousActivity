"""Tests for Tools/versions.py, in small repositories made for each test.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
SAVING = "Plugins/FeloniousSim/Source/FeloniousSim"
# No settings from this PC's own Git, such as signed commits or hooks.
GIT = ["git", "-c", "user.name=Test", "-c", "user.email=test@example.com", "-c", "commit.gpgsign=false",
       "-c", "tag.gpgsign=false", "-c", "core.hooksPath=/dev/null", "-c", "init.defaultBranch=main"]


class Repository:
    """A repository with only what versions.py reads: the settings, the save code and the release tags."""

    def __init__(self, folder):
        self.root = Path(folder)
        self.write("Tools/versions.py", (TOOLS / "versions.py").read_text(encoding="utf-8"))
        self.git("init", "-q")

    def write(self, name, text, encoding="utf-8"):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding=encoding)

    def git(self, *arguments):
        subprocess.run([*GIT, *arguments], cwd=self.root, check=True, capture_output=True, text=True)

    def game_version(self, version, encoding="utf-8"):
        self.write("Config/DefaultGame.ini",
                   "[/Script/Other.Settings]\nProjectVersion=9.9.9\n\n"
                   "[/Script/EngineSettings.GeneralProjectSettings]\nProjectID=ABC\n"
                   + (f"ProjectVersion={version}\n" if version else "")
                   + "Description=\u201cRent is due\u201d\n\n[StartupActions]\nbAddPacks=True\n", encoding)

    def saves(self, unknown=(), **versions):
        """The save code with these version numbers. `unknown` ones are missing from CurrentVersionOf."""
        store = versions.pop("FileFormat", 1)
        self.write(f"{SAVING}/Public/Saving/SaveStore.h",
                   f"\tinline constexpr std::uint16_t FileFormatVersion = {store};\n"
                   "\tstruct FSection\n\t{\n\t\tstd::uint16_t Version = 0;\n\t};\n")
        self.write(f"{SAVING}/Public/Saving/SaveSections.h", "".join(
            f"\tinline constexpr std::uint16_t {name}Version = {number}; // what it holds\n"
            for name, number in versions.items()))
        cases = "".join(f"\t\tcase Section::{name}:\n\t\t\treturn {name}Version;\n"
                        for name in versions if name not in unknown)
        self.write(f"{SAVING}/Private/Saving/SaveSections.cpp",
                   "\tstd::uint16_t CurrentVersionOf(std::uint16_t Type)\n\t{\n\t\tswitch (Type)\n\t\t{\n"
                   f"{cases}\t\tdefault:\n\t\t\treturn 0;\n\t\t}}\n\t}}\n")

    def commit(self, tag=None):
        self.git("add", "-A")
        self.git("commit", "-q", "--allow-empty", "-m", "a change")
        if tag:
            self.git("tag", tag)

    def run(self, *arguments):
        done = subprocess.run([sys.executable, "Tools/versions.py", *arguments],
                              cwd=self.root, capture_output=True, text=True)
        self.output = done.stdout + done.stderr
        return done.returncode


class VersionsTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.repo = Repository(folder.name)
        self.repo.saves(Plant=1, Heat=1)

    def release(self, version, **saves):
        """Gives out a build: this version, with these save versions, tagged as GitHub does it."""
        self.repo.game_version(version)
        if saves:
            self.repo.saves(**saves)
        self.repo.commit(tag=f"v{version}")

    def assert_passes(self, *arguments):
        self.assertEqual(self.repo.run(*arguments), 0, self.repo.output)

    def assert_fails(self, *arguments, naming):
        self.assertEqual(self.repo.run(*arguments), 1, self.repo.output)
        for words in naming:
            self.assertIn(words, self.repo.output)

    # Before anything is given out

    def test_passes_before_the_unreal_project_exists(self):
        self.repo.commit()
        self.assert_passes("--check")

    def test_fails_when_the_save_code_has_moved_so_the_check_cannot_go_blind(self):
        (self.repo.root / SAVING / "Public/Saving/SaveStore.h").unlink()
        (self.repo.root / SAVING / "Public/Saving/SaveSections.h").unlink()
        self.repo.commit()
        self.assert_fails("--check", naming=[f"{SAVING}/Public/Saving"])

    def test_fails_when_an_older_build_would_not_notice_a_newer_section(self):
        self.repo.saves(Plant=1, Player=1, unknown=("Player",))
        self.repo.commit()
        self.assert_fails("--check", naming=["PlayerVersion", "CurrentVersionOf"])

    def test_the_games_version_is_three_numbers(self):
        self.repo.game_version("1.0.0.0")
        self.assert_fails("--check", naming=["1.0.0.0"])

    # The rule: only a build that ends in .0 may change how the game saves

    def test_a_fix_build_with_the_same_save_passes(self):
        self.release("0.1.0")
        self.repo.game_version("0.1.1")
        self.assert_passes("--check")

    def test_a_fix_build_that_changes_the_save_fails(self):
        self.release("0.1.0")
        self.repo.game_version("0.1.1")
        self.repo.saves(Plant=1, Heat=2)
        self.assert_fails("--check", naming=["HeatVersion", "0.2.0"])

    def test_a_fix_build_that_changes_the_file_format_fails(self):
        self.release("0.1.0")
        self.repo.game_version("0.1.1")
        self.repo.saves(FileFormat=2, Plant=1, Heat=1)
        self.assert_fails("--check", naming=["FileFormatVersion", "0.2.0"])

    def test_changing_the_save_after_a_build_needs_a_new_version_at_once(self):
        self.release("0.1.0")
        self.repo.saves(Plant=1, Heat=2)
        self.assert_fails("--check", naming=["HeatVersion", "0.2.0"])

    def test_a_new_playable_build_may_change_the_save(self):
        self.release("0.1.0")
        self.repo.game_version("0.2.0")
        self.repo.saves(Plant=1, Heat=2)
        self.assert_passes("--check")

    def test_a_new_section_is_fine_in_a_fix_build(self):
        self.release("0.1.0")
        self.repo.game_version("0.1.1")
        self.repo.saves(Plant=1, Heat=1, Player=1)
        self.assert_passes("--check")

    def test_a_save_version_never_goes_down(self):
        self.release("0.1.0", Plant=1, Heat=2)
        self.repo.game_version("0.2.0")
        self.repo.saves(Plant=1, Heat=1)
        self.assert_fails("--check", naming=["HeatVersion", "0.1.0"])

    def test_a_save_version_never_disappears(self):
        self.release("0.1.0")
        self.repo.game_version("0.2.0")
        self.repo.saves(Plant=1)
        self.assert_fails("--check", naming=["HeatVersion", "0.1.0"])

    def test_a_fix_for_an_older_build_is_compared_with_that_build(self):
        self.release("0.1.0")
        self.release("0.2.0", Plant=1, Heat=2)
        self.repo.git("checkout", "-q", "v0.1.0")
        self.repo.game_version("0.1.1")
        self.assert_passes("--check")
        self.repo.saves(Plant=1, Heat=2)
        self.assert_fails("--check", naming=["HeatVersion"])

    def test_versions_are_compared_as_numbers(self):
        self.release("0.9.0")
        self.release("0.10.0", Plant=1, Heat=2)
        self.repo.game_version("0.10.1")
        self.assert_passes("--check")

    # Is this version ready to give to somebody?

    def test_a_first_build_can_be_given_out(self):
        self.repo.game_version("0.1.0")
        self.repo.commit()
        self.assert_passes("--release")

    def test_a_build_needs_a_version_to_be_given_out(self):
        self.repo.game_version(None)
        self.repo.commit()
        self.assert_passes("--check")
        self.assert_fails("--release", naming=["Project Version"])

    def test_a_version_is_given_out_once(self):
        self.release("0.1.0")
        self.repo.commit()
        self.assert_passes("--check")
        self.assert_fails("--release", naming=["0.1.0", "0.1.1", "0.2.0"])

    def test_the_very_same_build_can_be_made_again(self):
        self.release("0.1.0")
        self.assert_passes("--release")

    def test_a_version_never_goes_back(self):
        self.release("0.1.2")
        self.repo.game_version("0.1.1")
        self.repo.commit()
        self.assert_fails("--release", naming=["0.1.1", "0.1.2"])

    def test_a_new_playable_build_comes_after_the_last_one(self):
        self.release("0.1.0")
        self.release("0.3.0")
        self.repo.game_version("0.2.0")
        self.repo.commit()
        self.assert_fails("--release", naming=["0.2.0", "0.3.0", "0.4.0"])

    def test_a_tag_typed_without_its_v_counts_too(self):
        self.repo.game_version("0.1.0")
        self.repo.commit(tag="0.1.0")
        self.repo.saves(Plant=1, Heat=2)
        self.repo.commit()
        self.assert_fails("--check", naming=["HeatVersion", "0.2.0"])

    # What the packaging script asks for

    def test_prints_the_version_alone(self):
        self.repo.game_version("0.1.0")
        self.assert_passes("--version")
        self.assertEqual(self.repo.output, "0.1.0\n")

    def test_reads_settings_the_editor_saved_as_utf_16(self):
        self.repo.game_version("0.3.0", encoding="utf-16")
        self.assert_passes("--version")
        self.assertEqual(self.repo.output, "0.3.0\n")

    def test_prints_the_save_versions_alone(self):
        self.repo.saves(FileFormat=3, Plant=1, Heat=2)
        self.assert_passes("--saves")
        self.assertEqual(self.repo.output, "FileFormat 3, Heat 2, Plant 1\n")

    def test_says_what_the_next_build_can_be_called(self):
        self.release("0.1.0")
        self.assert_passes()
        self.assertIn("0.1.1", self.repo.output)
        self.assertIn("0.2.0", self.repo.output)


class ThisRepositoryTest(unittest.TestCase):
    def test_reads_the_real_save_code(self):
        done = subprocess.run([sys.executable, TOOLS / "versions.py", "--saves"], capture_output=True, text=True)
        self.assertEqual(done.returncode, 0, done.stderr)
        for name in ("FileFormat", "RunInfo", "Clock", "Plant", "Money", "Heat"):
            self.assertRegex(done.stdout, rf"\b{name} \d+")


if __name__ == "__main__":
    unittest.main()
