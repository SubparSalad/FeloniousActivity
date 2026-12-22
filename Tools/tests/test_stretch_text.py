"""Tests for Tools/stretch-text.py: made-up text keeps what the game fills in, and a translator's file comes back whole.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(TOOLS))
stretch_text = importlib.import_module("stretch-text")

RENT = "Rent {Rent} is due in {DaysLeft} {DaysLeft}|plural(one=day,other=days), on {RentDay}"
# The way Unreal writes the file: a header with an empty msgid, then a comment, a key and the words of each text.
PO = '''msgid ""
msgstr ""
"Project-Id-Version: Game\\n"
"Content-Type: text/plain; charset=UTF-8\\n"

#. Key:\tVerb_Open_Text
msgctxt "DT_ScreenText,Verb_Open_Text"
msgid "Open"
msgstr ""

msgctxt "DT_Barks,Lenny_Line"
msgid "I wrote \\"plant money\\" on it. "
"In hindsight."
msgstr "old words"

msgctxt "DT_PackageSizes,Weight"
msgid "{Number} g"
msgstr ""
'''


class Stretching(unittest.TestCase):
    def test_a_short_word_grows_more_than_a_sentence(self):
        self.assertEqual(len(stretch_text.stretch("Accept")), 12)
        self.assertEqual(stretch_text.stretch("Accept"), "[Åççéþťéöüå]")
        sentence = "Good day. The cash jar is heavier and the hallway is quieter than you deserve."
        self.assertAlmostEqual(len(stretch_text.stretch(sentence)) / len(sentence), 1.3, delta=0.05)

    def test_one_word_stays_one_word(self):
        self.assertNotIn(" ", stretch_text.stretch("Settings"))

    def test_the_tokens_and_the_plural_stay(self):
        out = stretch_text.stretch(RENT)
        self.assertEqual(stretch_text.tokens(out), stretch_text.tokens(RENT))
        self.assertIn("{DaysLeft}|plural(one=day,other=days)", out)
        self.assertNotIn("due", out)

    def test_numbers_and_signs_are_left_alone(self):
        for text in ("3 / 24", "+{Money}", "{Number} g", "✓", ""):
            self.assertEqual(stretch_text.stretch(text), text)


class TheGermanDraft(unittest.TestCase):
    def test_says_what_it_is(self):
        self.assertIn("NotForRelease", stretch_text.GERMAN.read_text(encoding="utf-8").splitlines()[0])

    def test_has_no_row_twice(self):
        rows = [(row["Table"], row["Row"], row["Column"], row["English"] if not row["Row"] else "") for row in stretch_text.read_german()]
        self.assertEqual(len(rows), len(set(rows)))
        self.assertGreater(len(rows), 300)


class TheTranslatorsFile(unittest.TestCase):
    def test_every_text_is_filled_in_and_nothing_else_changes(self):
        content, filled = stretch_text.fill_po(PO, stretch_text.stretch)
        self.assertEqual(filled, 3)
        self.assertIn('msgid "Open"\nmsgstr "[Öþéñéö]"\n', content)
        self.assertIn('msgid "{Number} g"\nmsgstr "{Number} g"\n', content)
        self.assertIn('\\"þłåñť möñéý\\"', content)
        self.assertNotIn("old words", content)
        self.assertTrue(content.startswith(PO[:PO.index("#.")]), "the header changed")
        without = lambda text: re.sub(r'(?m)^msgstr .*$', "", text)
        self.assertEqual(without(content), without(PO))

    def test_a_file_keeps_its_line_ends_and_its_encoding(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "Game.po"
            path.write_bytes(PO.replace("\n", "\r\n").encode("utf-8-sig"))
            subprocess.run([sys.executable, str(TOOLS / "stretch-text.py"), str(path), "--german"], check=True, capture_output=True)
            raw = path.read_bytes()
            self.assertTrue(raw.startswith(b"\xef\xbb\xbf"))
            self.assertEqual(raw.count(b"\n"), raw.count(b"\r\n"))
            self.assertIn('msgstr "Öffnen"', raw.decode("utf-8-sig"))


if __name__ == "__main__":
    unittest.main()
