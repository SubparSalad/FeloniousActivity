"""Tests for Tools/check-private.py, which keeps personal information out of the repository.

The made-up details are put together from pieces, so the check doesn't report this file.
"""

import importlib
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
private = importlib.import_module("check-private")

HOME = "/ho" + "me/"
NAME = "jordan"
ADDRESS = "jordan@" + "mail-host.net"
LINK = "https://claude" + ".ai/artifact/" + "AbCdEf123456"


def kinds(text, name="README.md"):
    return [kind for _, kind in private.look_in_text(name, text)]


class CheckPrivateTest(unittest.TestCase):
    def test_reports_each_kind(self):
        self.assertEqual(kinds(f"saved in {HOME}{NAME}/Games"), ["a home folder path"])
        self.assertEqual(kinds("C:\\" + "Users\\" + NAME + "\\Desktop"), ["a home folder path"])
        self.assertEqual(kinds(f"write to {ADDRESS}"), ["an email address"])
        self.assertEqual(kinds(f"see [the plan]({LINK})"), ["a private claude.ai link"])

    def test_lets_made_up_and_public_ones_pass(self):
        fine = (f"{HOME}you/Dev {HOME}user/repo ~/Dev/Game a@example.com b@pretend.example icon@2x.png "
                "noreply@anthropic.com 1+Name@users.noreply.github.com https://claude.ai/install.sh "
                "https://example.com/Users/list")
        self.assertEqual(kinds(fine), [])
        self.assertEqual(kinds(f"by {ADDRESS}", name="fonts/Some-License.txt"), [])

    def test_blanks_a_name_in_an_asset_without_moving_anything(self):
        path = f"{HOME}{NAME}/art/wood.png"
        asset = b"\x00\x01head" + path.encode() + b"\x00wide" + path.encode("utf-16-le") + b"\x00tail"
        blanked = private.blank(asset, list(private.names_in_binary(asset)))
        self.assertEqual(len(blanked), len(asset))
        self.assertIn(f"{HOME}xxxxxx/art".encode(), blanked)
        self.assertIn(f"{HOME}xxxxxx/art".encode("utf-16-le"), blanked)
        self.assertNotIn(NAME.encode(), blanked)
        self.assertEqual(list(private.names_in_binary(blanked)), [])


if __name__ == "__main__":
    unittest.main()
