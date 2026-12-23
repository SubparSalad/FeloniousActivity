"""Tests that the checks say in plain words what is wrong, where they used to end in a Python error."""

import importlib
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
check_docs = importlib.import_module("check-docs")
status = importlib.import_module("status")


class WithoutGitTest(unittest.TestCase):
    def test_a_copy_git_cannot_read_is_named_as_the_problem(self):
        """A copy downloaded as a zip has no .git folder. Here Git is pointed at an empty folder, which fails the same way."""
        with tempfile.TemporaryDirectory() as empty:
            for tool in (["status.py", "--check"], ["versions.py"], ["check-docs.py"]):
                with self.subTest(tool=tool[0]):
                    done = subprocess.run([sys.executable, str(TOOLS / tool[0]), *tool[1:]], env=dict(os.environ, GIT_DIR=empty),
                                          capture_output=True, text=True)
                    self.assertEqual(done.returncode, 1, done.stdout + done.stderr)
                    self.assertNotIn("Traceback", done.stderr)
                    self.assertIn("Git can't read this repository", done.stderr)


class NotUtf8Test(unittest.TestCase):
    """A page saved as UTF-16 by another editor is a problem to report, with the page's name."""

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        (self.root / "pages").mkdir()
        (self.root / "pages" / "notes.md").write_bytes("# Notes\n".encode("utf-16"))
        (self.root / "pages" / "plan.md").write_text("# Plan\n", encoding="utf-8")
        for module in (check_docs, status):
            self.addCleanup(setattr, module, "ROOT", module.ROOT)
            self.addCleanup(setattr, module, "problems", module.problems)
            module.ROOT, module.problems = self.root, []

    def test_the_docs_check_reports_the_page(self):
        texts = check_docs.read_texts(["pages/notes.md", "pages/plan.md"])
        self.assertEqual(texts, {"pages/plan.md": "# Plan\n"})
        self.assertEqual(len(check_docs.problems), 1)
        self.assertIn("pages/notes.md", check_docs.problems[0])
        self.assertIn("UTF-8", check_docs.problems[0])

    def test_the_status_page_reports_the_page(self):
        repository = status.Repository.__new__(status.Repository)   # without asking Git for the list of files
        repository.texts = {}
        self.assertEqual(repository.text("pages/plan.md"), "# Plan\n")
        self.assertEqual(repository.text("pages/notes.md"), "")
        self.assertEqual(repository.text("pages/notes.md"), "")
        self.assertEqual(len(status.problems), 1, status.problems)
        self.assertIn("pages/notes.md", status.problems[0])
        self.assertIn("UTF-8", status.problems[0])


if __name__ == "__main__":
    unittest.main()
