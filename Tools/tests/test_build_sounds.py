"""The list of sounds that Tools/build-sounds.py imports."""

import importlib.util
import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("build_sounds", ROOT / "Tools/build-sounds.py")
build_sounds = importlib.util.module_from_spec(spec)
spec.loader.exec_module(build_sounds)


class BuildSoundsTest(unittest.TestCase):
    def test_a_sound_with_takes_is_one_file_for_each(self):
        self.assertEqual(build_sounds.files_of("/Game/FeloniousActivity/Growing/MS_Snip.MS_Snip", 3),
                         ("/Game/FeloniousActivity/Growing", ["SW_Snip_01", "SW_Snip_02", "SW_Snip_03"]))
        self.assertEqual(build_sounds.files_of("/Game/FeloniousActivity/Growing/SW_CanDrip.SW_CanDrip", 1),
                         ("/Game/FeloniousActivity/Growing", ["SW_CanDrip"]))

    def test_every_sound_of_version_one_has_its_file(self):
        found = build_sounds.wanted()
        self.assertIn("SW_Amb_RoomTone_Loop", found)
        self.assertIn("SW_Snip_03", found)
        for name in found:
            self.assertEqual(build_sounds.source_of(name).stem, name)

    def test_every_sound_has_a_volume_group(self):
        groups = {group for _, group in build_sounds.wanted(version=6).values()}
        self.assertLessEqual(groups, set(build_sounds.GROUPS))

    def test_later_sounds_stay_out_of_version_one(self):
        self.assertLess(len(build_sounds.wanted(version=1)), len(build_sounds.wanted(version=6)))


if __name__ == "__main__":
    unittest.main()
