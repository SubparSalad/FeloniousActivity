"""Tests for Tools/check-repo.sh, in small repositories where the other checks are stand-ins that always pass.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import os
import re
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from test_versions import GIT, TOOLS

BINARY = b"\x00\x01\x02\xff" * 64
CHECKER = (TOOLS / "check-repo.sh").read_text(encoding="utf-8")


class CheckRepoTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        # No settings from this PC's own Git, so Git LFS is only on where a test switches it on.
        self.environment = {**os.environ, "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_SYSTEM": os.devnull}
        self.git("init", "-q")
        for script in set(re.findall(r"python3 (Tools/[\w-]+\.py)", CHECKER)):
            self.write(script, b"")
        shutil.copy(TOOLS / "check-repo.sh", self.root / "Tools/check-repo.sh")
        self.write(".gitattributes", (TOOLS.parent / ".gitattributes").read_bytes())
        self.write("Data/README.md", b"tables\n")

    def git(self, *arguments):
        return subprocess.run([*GIT, *arguments], cwd=self.root, env=self.environment, check=True,
                              capture_output=True, text=True).stdout

    def write(self, name, content):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(content)

    def commit(self):
        self.git("add", "-A", "-f")
        self.git("commit", "-q", "--allow-empty", "-m", "a change")

    def check(self, **environment):
        done = subprocess.run(["bash", "Tools/check-repo.sh"], cwd=self.root, capture_output=True, text=True,
                              env={**self.environment, **environment})
        self.output = done.stdout + done.stderr
        return done.returncode

    def assert_clean(self):
        self.assertEqual(self.check(), 0, self.output)
        self.assertIn("All clean", self.output)

    def assert_reports(self, *words, **environment):
        self.assertEqual(self.check(**environment), 1, self.output)
        self.assertNotIn("All clean", self.output)
        for word in words:
            self.assertIn(word, self.output)

    # --- The other checks ---

    def test_any_check_that_fails_stops_the_push(self):
        self.commit()
        scripts = sorted(set(re.findall(r"python3 (Tools/[\w-]+\.py)", CHECKER)))
        for page in ("make-storyboard", "make-style-sheet", "story"):       # each has a page or a table to keep up to date
            self.assertIn(f"Tools/{page}.py", scripts)
        for script in scripts:
            with self.subTest(script):
                self.write(script, b"raise SystemExit(1)\n")
                self.assert_reports("Found 1 problem(s)")
                self.write(script, b"")

    # --- Big files ---

    def test_an_ordinary_commit_is_clean(self):
        self.write("docs/README.md", "Smörgåsbord, “quotes” and 日本語 are text.\n".encode())
        self.commit()
        self.assert_clean()

    def test_an_image_in_git_lfs_is_clean(self):
        self.git("lfs", "install", "--local", "--skip-repo")
        self.write("Content/picture.png", BINARY)
        self.commit()
        self.assert_clean()

    def test_an_image_outside_git_lfs_is_reported(self):
        self.write("Content/picture.png", BINARY)
        self.commit()
        self.assert_reports("Content/picture.png should be stored in Git LFS but isn't")

    def test_an_empty_image_is_clean(self):
        """Git LFS leaves empty files alone, so no fix could satisfy the check."""
        self.git("lfs", "install", "--local", "--skip-repo")
        self.write("Content/nothing yet.png", b"")
        self.commit()
        self.assert_clean()

    def test_a_small_binary_file_of_an_unknown_type_is_reported(self):
        self.write("Content/New type.weird", BINARY)
        self.commit()
        self.assert_reports("Content/New type.weird is a binary file", "Add *.weird to .gitattributes")

    def test_a_binary_file_without_an_ending_is_reported(self):
        self.write("Content.v2/program", BINARY)
        self.commit()
        self.assert_reports("Content.v2/program is a binary file", "Add Content.v2/program to .gitattributes")

    def test_an_ending_in_capitals_is_told_to_use_small_letters(self):
        self.git("lfs", "install", "--local", "--skip-repo")
        self.write("Content/Screenshot.PNG", BINARY)
        self.commit()
        self.assert_reports("Content/Screenshot.PNG", "small letters", 'git mv "Content/Screenshot.PNG" "Content/Screenshot.png"')

    def test_a_big_text_file_is_reported_once(self):
        self.write("Content/huge.txt", b"words and words\n" * 700_000)
        self.commit()
        self.assert_reports("Content/huge.txt is 10 MB and not in Git LFS", "Found 1 problem(s)")

    # --- Generated folders ---

    def test_a_folder_unreal_makes_is_reported_once(self):
        self.write("Saved/Logs/one.log", b"a\n")
        self.write("Saved/Logs/two.log", b"b\n")
        self.commit()
        self.assert_reports("Saved/ is a folder Unreal generates", "Found 1 problem(s)")

    # --- Secrets ---

    def test_files_that_hold_keys_are_reported(self):
        secrets = (".env", ".env.local", ".envrc", "prod.env", ".env/keys.txt", "server.pem", "server.PEM", "server.key",
                   "id_rsa", "ssh/id_ed25519", "id_ecdsa", "windows.pfx", "cert.p12", "putty.ppk", "release.jks",
                   "release.keystore", ".netrc", ".git-credentials", "credentials.json")
        for name in secrets:
            path = f"Tools/{secrets.index(name)}/{name}"
            self.write(path, b"not a real one\n")
        self.commit()
        self.assert_reports(f"Found {len(secrets)} problem(s)")
        for name in secrets:
            self.assertIn(f"Tools/{secrets.index(name)}/{name} looks like a secret file", self.output)

    def test_files_about_keys_are_clean(self):
        for name in ("Content/keys.md", "Source/KeyBindings.h", "Source/Environment.cpp", "Content/id_rsa.md", "Content/DT_Keys.csv",
                     "Content/keyboard.txt"):
            self.write(name, b"words\n")
        self.commit()
        self.assert_clean()

    def test_a_secret_that_was_removed_but_not_pushed_yet_is_reported(self):
        """Pushing sends every commit, so removing the file in a second commit isn't enough."""
        self.write(".env", b"not a real one\n")
        self.commit()
        (self.root / ".env").unlink()
        self.commit()
        self.assert_reports(".env", "earlier commit", "Don't push")

    def test_a_secret_that_was_pushed_and_removed_long_ago_is_clean(self):
        self.write(".env", b"not a real one\n")
        self.commit()
        (self.root / ".env").unlink()
        self.commit()
        self.git("update-ref", "refs/remotes/origin/main", "HEAD")
        self.commit()
        self.assert_clean()

    # --- Checks that can't run ---

    def test_a_missing_data_folder_is_reported(self):
        shutil.rmtree(self.root / "Data")
        self.write("docs/README.md", b"words\n")
        self.commit()
        self.assert_reports("The Data folder is missing")

    def test_a_pc_without_python_is_told_to_install_it(self):
        self.commit()
        programs = self.root.parent / f"{self.root.name}-programs"
        programs.mkdir()
        self.addCleanup(shutil.rmtree, programs)
        for folder in os.environ["PATH"].split(os.pathsep):
            for program in Path(folder).glob("*") if Path(folder).is_dir() else ():
                link = programs / program.name
                if not program.name.startswith("python") and not link.is_symlink():
                    link.symlink_to(program)
        self.assert_reports("Python 3 is not installed", "sudo pacman -S python", PATH=str(programs))

    def test_a_failing_check_is_counted(self):
        self.write("Tools/check-docs.py", b"raise SystemExit(1)\n")
        self.commit()
        self.assert_reports("Found 1 problem(s)")

    # --- Started where Git can't see the repository ---

    def check_from(self, folder):
        done = subprocess.run(["bash", str(self.root / "Tools/check-repo.sh")], cwd=folder, capture_output=True, text=True,
                              env=self.environment)
        self.output = done.stdout + done.stderr
        return done.returncode

    def test_started_from_another_folder_it_checks_its_own_repository(self):
        self.write(".env", b"KEY=1\n")
        self.commit()
        elsewhere = tempfile.TemporaryDirectory()
        self.addCleanup(elsewhere.cleanup)
        self.assertEqual(self.check_from(elsewhere.name), 1, self.output)
        self.assertIn(".env", self.output)
        self.assertNotIn("nothing to check", self.output)

    def test_started_from_a_folder_inside_it_checks_the_whole_repository(self):
        self.write(".env", b"KEY=1\n")
        self.commit()
        self.assertEqual(self.check_from(self.root / "Data"), 1, self.output)
        self.assertIn(".env", self.output)

    def test_a_copy_without_git_is_not_called_clean(self):
        self.write(".env", b"KEY=1\n")
        self.commit()
        shutil.rmtree(self.root / ".git")
        self.assertEqual(self.check_from(self.root), 1, self.output)
        self.assertIn("nothing was checked", self.output)
        self.assertNotIn("No commits yet", self.output)
        self.assertNotIn("All clean", self.output)

    def test_a_new_repository_without_commits_has_nothing_to_check(self):
        self.assertEqual(self.check_from(self.root), 0, self.output)
        self.assertIn("No commits yet", self.output)


if __name__ == "__main__":
    unittest.main()
