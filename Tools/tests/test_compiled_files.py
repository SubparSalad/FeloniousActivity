"""Tests for .github/actions/compiled-files/compiler.sh, which stands in for the compiler in GitHub's checks and
hands back a file that main compiled when nothing in it changed. A pretend compiler and a pretend ccache write
down what they are asked, so neither has to be installed.

Run them with: python3 -m unittest Tools/tests/test_compiled_files.py
"""

import os
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

SCRIPT = Path(__file__).resolve().parents[2] / ".github/actions/compiled-files/compiler.sh"

# Lists the files it would read as g++ does, over two lines, unless the code is broken.
COMPILER = """#!/usr/bin/env bash
echo "compiler $*" >> "$ASKED"
[[ " $* " != *" broken.cpp "* ]] || { echo "broken.cpp:1: error" >&2; exit 1; }
[[ " $* " != *" -MM "* ]] || printf 'Model.o: Private/Model.cpp \\\\\\n Public/Model.h \\\\\\n Public/Rules.h\\n'
"""
CCACHE = """#!/usr/bin/env bash
echo "ccache $*" >> "$ASKED"
echo "compares $CCACHE_EXTRAFILES" >> "$ASKED"
"""


class CompilerTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name)
        self.real = self.write("real/g++", COMPILER)
        self.write("bin/ccache", CCACHE)
        shutil.copy(SCRIPT, self.root / "bin/g++")
        self.write("bin/g++.real", f"{self.real}\n")
        self.asked = self.root / "asked.txt"

    def write(self, name, text):
        file = self.root / name
        file.parent.mkdir(exist_ok=True)
        file.write_text(text, encoding="utf-8")
        file.chmod(0o755)
        return file

    def run_it(self, *arguments):
        done = subprocess.run([self.root / "bin/g++", *arguments], capture_output=True, text=True,
                              env={**os.environ, "PATH": f"{self.root / 'bin'}:{os.environ['PATH']}", "ASKED": str(self.asked)})
        return done, self.asked.read_text(encoding="utf-8").splitlines()

    def test_a_file_and_its_headers_are_compared_as_they_are_written(self):
        done, asked = self.run_it("-O2", "-I", "Public", "-c", "Private/Model.cpp", "-o", "out/Model.o", "-MMD", "-MP")
        self.assertEqual(done.returncode, 0, done.stderr)
        self.assertEqual(asked, [
            "compiler -MM -O2 -I Public Private/Model.cpp",  # without -o, which it would write its list to
            f"ccache {self.real} -O2 -I Public -c Private/Model.cpp -o out/Model.o -MMD -MP",
            "compares Private/Model.cpp:Public/Model.h:Public/Rules.h"])

    def test_putting_the_program_together_goes_straight_to_the_compiler(self):
        done, asked = self.run_it("Model.o", "Main.o", "-o", "sim-tests")
        self.assertEqual((done.returncode, asked), (0, ["compiler Model.o Main.o -o sim-tests"]))

    def test_broken_code_still_fails_and_the_compiler_says_why(self):
        done, asked = self.run_it("-c", "broken.cpp", "-o", "broken.o")
        self.assertEqual(done.returncode, 1)
        self.assertEqual(done.stderr, "broken.cpp:1: error\n")
        self.assertEqual(asked[-1], "compiler -c broken.cpp -o broken.o")


if __name__ == "__main__":
    unittest.main()
