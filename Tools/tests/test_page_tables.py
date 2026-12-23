"""Tests for the tool that picks which tables a phone downloads with the browser prototype."""

import importlib.util
import tempfile
import unittest
from pathlib import Path

TOOL = Path(__file__).resolve().parent.parent / "prototype" / "build" / "page-tables.py"
spec = importlib.util.spec_from_file_location("page_tables", TOOL)
tool = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tool)


class PageTablesTest(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.made = Path(folder.name) / "made"
        repo = tool.REPO
        self.addCleanup(setattr, tool, "REPO", repo)
        tool.REPO = Path(folder.name) / "My Game"
        self.write("Tools/prototype/core/World.h", 'constexpr const char* Presets[] = { "VersionOne", "GrowersCut" };')
        self.write("Data/Core/DT_GameRules.csv", "Name,DemoVersion,Slices\nVersionOne,1,\nGrowersCut,1,GrowersCut + Loupe\nVersionTwo,2,Later\n")

    def write(self, name, text):
        path = tool.REPO / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(text.encode())
        return path

    def pack(self):
        """Runs the tool on a program made from two files, in a folder with a space in its name."""
        for name, text in {"World.h": 'Read("DT_Barks.csv", "DT_Recipes.csv")', "Game.cpp": '#include "World.h"', "Unused.h": '"DT_RadioLines.csv"'}.items():
            self.write(f"Source/{name}", text)
        self.write("Tools/prototype/core/numbers.js", "table('Tools/balance/levers.csv')")
        self.write("Tools/balance/levers.csv", "Lever,Table\nRent,Data/Economy/DT_Bills.csv\n")
        source = str(tool.REPO / "Source").replace(" ", "\\ ")
        notes = self.write("objects/Game.d", f"/tmp/objects/Game.o: {source}/Game.cpp \\\n  {source}/World.h\n")
        tool.main(self.made, notes.parent)
        return sorted(str(path.relative_to(self.made)) for path in self.made.rglob("*") if path.is_file())

    def test_the_page_gets_the_tables_its_code_and_its_sliders_name(self):
        for name in ("Data/Crafting/DT_Recipes.csv", "Data/Economy/DT_Bills.csv", "Data/Radio/DT_RadioLines.csv"):
            self.write(name, "Name,Cost\nA,1\n")
        self.assertEqual(self.pack(), ["Data/Crafting/DT_Recipes.csv", "Data/Economy/DT_Bills.csv", "Tools/balance/levers.csv"])

    def test_lines_of_later_versions_stay_out_of_the_story_and_the_rest_is_word_for_word(self):
        header, now, later = "Name,Line,Version\r\n", 'Hi,"Yo, ""Ash""",1\r\n', "Bye,See you,2\r\n"
        self.write("Data/Story/DT_Barks.csv", header + now + later + now)
        self.write("Data/Crafting/DT_Recipes.csv", header + later)
        self.pack()
        self.assertEqual((self.made / "Data/Story/DT_Barks.csv").read_bytes().decode(), header + now + now)
        self.assertEqual((self.made / "Data/Crafting/DT_Recipes.csv").read_bytes().decode(), header + later)

    def test_a_line_of_a_slice_that_a_preset_plays_comes_along_whatever_its_version(self):
        header, now, cut, later = "Name,Version,Slice\n", "Hi,1,\n", "Leafy,4,GrowersCut\n", "Bye,4,\nSoon,4,Later\n"
        self.write("Data/Story/DT_Barks.csv", header + now + later + cut)
        self.pack()
        self.assertEqual((self.made / "Data/Story/DT_Barks.csv").read_text(), header + now + cut)


if __name__ == "__main__":
    unittest.main()
