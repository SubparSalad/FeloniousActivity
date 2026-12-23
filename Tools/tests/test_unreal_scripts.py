"""Tests for the small scripts that start Unreal (open-editor.sh, build-editor.sh, generate-project-files.sh and
install-desktop-launcher.sh) and for Tools/unreal-env.sh, which they all read first. Unreal is a stand-in that only
writes down how it was started: what Unreal does with that can only be tested on a PC that has it.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

from test_versions import GIT, TOOLS

SCRIPTS = ("open-editor.sh", "build-editor.sh", "generate-project-files.sh", "install-desktop-launcher.sh")
WRITES_DOWN = '#!/usr/bin/env bash\nprintf \'%s\\n\' "$0" "$@" >> "$STARTED"\n'


class UnrealScriptsTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.base = Path(folder.name)
        self.repo, self.home, self.started = self.base / "game", self.base / "home", self.base / "started"
        self.unreal = self.base / "Unreal 100% $HOME"       # a space, a percent sign and a dollar sign: all three need care
        (self.repo / "Tools").mkdir(parents=True)
        self.home.mkdir()
        for name in (*SCRIPTS, "unreal-env.sh"):
            shutil.copy(TOOLS / name, self.repo / "Tools" / name)
        (self.repo / "FeloniousActivity.uproject").write_text("{}", encoding="utf-8")
        subprocess.run([*GIT, "init", "-q"], cwd=self.repo, check=True, capture_output=True)
        for program in ("Engine/Binaries/Linux/UnrealEditor", "Engine/Build/BatchFiles/Linux/Build.sh",
                        "Engine/Build/BatchFiles/Linux/GenerateProjectFiles.sh"):
            path = self.unreal / program
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(WRITES_DOWN, encoding="utf-8")
            path.chmod(0o755)
        self.environment = {"PATH": os.environ["PATH"], "HOME": str(self.home), "UE_ROOT": str(self.unreal), "STARTED": str(self.started)}

    def run_it(self, script, folder=None, without=(), **environment):
        settings = {name: value for name, value in {**self.environment, **environment}.items() if name not in without}
        done = subprocess.run(["bash", str(script)], cwd=folder or self.repo, capture_output=True, text=True, env=settings)
        self.output = done.stdout + done.stderr
        return done.returncode

    def launcher(self):
        return self.home / ".local/share/applications/felonious-activity-editor.desktop"

    def link_to(self, name):
        """A link to the script in another folder, the way a launcher or a ~/bin folder holds one."""
        links = self.base / "links"
        links.mkdir(exist_ok=True)
        link = links / name.removesuffix(".sh")
        link.symlink_to(self.repo / "Tools" / name)
        return link

    # --- Started the ordinary way ---

    def test_each_script_starts_unreal_with_the_project(self):
        for name in SCRIPTS[:3]:
            self.started.unlink(missing_ok=True)
            self.assertEqual(self.run_it(f"Tools/{name}"), 0, self.output)
            self.assertIn(str(self.repo / "FeloniousActivity.uproject"), self.started.read_text(encoding="utf-8"), name)

    # --- Started through a link ---

    def test_through_a_link_each_script_still_finds_the_project(self):
        for name in SCRIPTS[:3]:
            self.started.unlink(missing_ok=True)
            self.assertEqual(self.run_it(self.link_to(name), folder=self.base), 0, f"{name}: {self.output}")
            self.assertIn(str(self.repo / "FeloniousActivity.uproject"), self.started.read_text(encoding="utf-8"), name)

    def test_through_a_link_the_launcher_names_the_real_folders(self):
        self.assertEqual(self.run_it(self.link_to("install-desktop-launcher.sh"), folder=self.base), 0, self.output)
        text = self.launcher().read_text(encoding="utf-8")
        self.assertIn(f"{self.repo}/Tools/open-editor.sh", text)
        self.assertNotIn('"UE_ROOT="', text)

    def test_a_script_whose_setup_cannot_be_read_stops_at_once(self):
        (self.repo / "Tools/unreal-env.sh").unlink()
        for name in SCRIPTS:
            self.started.unlink(missing_ok=True)
            self.assertNotEqual(self.run_it(f"Tools/{name}"), 0, name)
            self.assertFalse(self.started.exists(), f"{name} started Unreal without its setup")
            self.assertFalse(self.launcher().exists(), f"{name} wrote a launcher without its setup")
            self.assertFalse((self.repo / "Saved").exists(), name)

    # --- Without HOME ---

    def test_without_home_and_unreal_named_it_works(self):
        self.assertEqual(self.run_it("Tools/open-editor.sh", without=("HOME",)), 0, self.output)

    def test_without_home_or_a_named_unreal_it_says_what_to_set(self):
        for name in SCRIPTS:
            self.assertNotEqual(self.run_it(f"Tools/{name}", without=("HOME", "UE_ROOT")), 0, name)
            self.assertNotIn("unbound variable", self.output, name)
            self.assertIn("UE_ROOT", self.output, name)

    def test_the_launcher_without_home_says_where_it_cannot_go(self):
        self.assertNotEqual(self.run_it("Tools/install-desktop-launcher.sh", without=("HOME",)), 0)
        self.assertNotIn("unbound variable", self.output)
        self.assertIn("HOME", self.output)

    # --- The launcher ---

    def test_the_launcher_escapes_what_a_launcher_reads_as_a_code(self):
        self.assertEqual(self.run_it("Tools/install-desktop-launcher.sh"), 0, self.output)
        line = next(line for line in self.launcher().read_text(encoding="utf-8").splitlines() if line.startswith("Exec="))
        self.assertIn("Unreal 100%% \\\\$HOME", line)
        self.assertNotIn("100% ", line)

    @unittest.skipUnless(shutil.which("gio"), "needs gio, which starts a launcher the way the desktop does")
    def test_the_desktop_can_start_the_launcher(self):
        self.assertEqual(self.run_it("Tools/install-desktop-launcher.sh"), 0, self.output)
        done = subprocess.run(["gio", "launch", str(self.launcher())], capture_output=True, text=True, env=self.environment, timeout=60)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        for _ in range(100):
            if self.started.exists() and "FeloniousActivity.uproject" in self.started.read_text(encoding="utf-8"):
                break
            subprocess.run(["sleep", "0.1"])
        self.assertIn(str(self.repo / "FeloniousActivity.uproject"), self.started.read_text(encoding="utf-8"))

    def test_a_data_folder_that_is_not_a_whole_path_is_not_used(self):
        self.assertEqual(self.run_it("install-desktop-launcher.sh", folder=self.repo / "Tools", XDG_DATA_HOME="share"), 0, self.output)
        self.assertFalse((self.repo / "Tools" / "share").exists(), "it wrote the launcher into the repository")
        self.assertTrue(self.launcher().is_file())

    def test_a_data_folder_given_as_a_whole_path_is_used(self):
        elsewhere = self.base / "data"
        self.assertEqual(self.run_it("Tools/install-desktop-launcher.sh", XDG_DATA_HOME=str(elsewhere)), 0, self.output)
        self.assertTrue((elsewhere / "applications/felonious-activity-editor.desktop").is_file())


if __name__ == "__main__":
    unittest.main()
