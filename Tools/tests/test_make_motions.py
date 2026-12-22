"""Tests for Tools/make-motions.py: the motions land where they should, when they should.

Run them from anywhere:  python3 -m unittest discover -s Tools/tests
"""

import importlib.util
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
SPEC = importlib.util.spec_from_file_location("make_motions", ROOT / "Tools/make-motions.py")
motions = importlib.util.module_from_spec(SPEC)
sys.modules["make_motions"] = motions       # dataclasses look their own module up here
SPEC.loader.exec_module(motions)

CATALOG = {motion.name: motion for motion in motions.catalog()}


def read(motion):
    """The file as Unreal reads it: a time and a value on every line, from the first line on."""
    lines = (ROOT / "SourceArt" / motion.path).read_text(encoding="utf-8").splitlines()
    return [tuple(float(cell) for cell in line.split(",")) for line in lines]


def value(keys, time):
    """Straight lines between the keys, as Unreal draws an imported curve."""
    for (t0, v0), (t1, v1) in zip(keys, keys[1:]):
        if t0 <= time <= t1:
            return v0 + (v1 - v0) * (time - t0) / (t1 - t0)
    return keys[-1][1]


class Files(unittest.TestCase):
    def test_the_files_are_what_the_script_makes(self):
        self.assertEqual(motions.check(motions.catalog()), [])

    def test_every_line_is_a_keyframe(self):
        # A heading line would become a wrong keyframe, and a third column a second curve.
        for motion in CATALOG.values():
            with self.subTest(motion.name):
                keys = read(motion)
                self.assertTrue(all(len(key) == 2 for key in keys))
                times = [time for time, _ in keys]
                self.assertEqual(times, sorted(set(times)))
                self.assertEqual(times[0], 0)
                self.assertAlmostEqual(times[-1], motion.seconds, places=3)

    def test_every_sound_exists(self):
        sounds = {path.stem for path in (ROOT / "SourceArt").rglob("SW_*.wav")}
        for motion in CATALOG.values():
            if motion.sound:
                self.assertIn(motion.sound, sounds, motion.name)


class Shapes(unittest.TestCase):
    def test_they_start_and_end_where_their_kind_says(self):
        for motion in CATALOG.values():
            with self.subTest(motion.name):
                keys = read(motion)
                self.assertEqual(keys[0][1], 0)
                self.assertEqual(keys[-1][1], 1 if motion.kind == "go" else 0)

    def test_nothing_flies_far_past_its_mark(self):
        for motion in CATALOG.values():
            with self.subTest(motion.name):
                values = [v for _, v in read(motion)]
                self.assertLessEqual(max(values), 1.35)
                self.assertGreaterEqual(min(values), -1.05)
                self.assertGreater(max(values), 0.6, "it should use the scale it has")

    def test_doors_never_pass_the_frame_or_the_chain(self):
        for name in ("Curve_FrontDoor_ToChain", "Curve_FrontDoor_Shut", "Curve_ClosetDoor_Swing", "Curve_ClosetDoor_Creak"):
            self.assertLessEqual(max(v for _, v in read(CATALOG[name])), 1, name)

    def test_a_knock_only_pushes_the_door_into_the_room(self):
        for name, motion in CATALOG.items():
            if "_Knock_" in name:
                self.assertGreaterEqual(min(v for _, v in read(motion)), 0, name)

    def test_dropped_things_land_and_stay_above_what_they_land_on(self):
        for name in ("Curve_Bud_Drop", "Curve_Drip_Fall"):
            self.assertLessEqual(max(v for _, v in read(CATALOG[name])), 1, name)


class Timing(unittest.TestCase):
    def test_hits_are_keyframes_at_a_peak(self):
        # The keys are 1/60 s apart, so a hit between two of them would be blunted without its own.
        for motion in CATALOG.values():
            for hit in motion.hits:
                with self.subTest(motion.name, hit=hit):
                    self.assertIn(round(hit, 4), [time for time, _ in read(motion)])

    def test_the_door_stops_on_the_clank_and_the_slab(self):
        for name, stop in (("Curve_FrontDoor_ToChain", 0.11), ("Curve_FrontDoor_Shut", 0.3), ("Curve_ClosetDoor_Swing", 1.26)):
            keys = read(CATALOG[name])
            self.assertAlmostEqual(value(keys, stop), 1, delta=0.002, msg=name)
            self.assertLess(value(keys, stop - 0.05), 1, name)

    def test_each_regular_knocks_in_their_own_time(self):
        knocks = motions.knock_times()
        self.assertLessEqual({"Lenny", "Kai", "Nadia", "Generic"}, set(knocks))
        for who, hits in knocks.items():
            keys = read(CATALOG[f"Curve_FrontDoor_Knock_{who}"])
            for at, strength in hits:
                with self.subTest(who, at=at):
                    # Within a fiftieth of a second of the sound, and as hard as the sound says.
                    peak = max((v, t) for t, v in keys if abs(t - at) < 0.05)
                    self.assertAlmostEqual(peak[0], strength, delta=0.01)
                    self.assertLess(abs(peak[1] - at), 0.025)

    def test_the_phone_buzzes_twice_with_a_rest_between(self):
        keys = read(CATALOG["Curve_Phone_Buzz"])

        def shaking(start, end):
            return max(abs(value(keys, start + (end - start) * i / 100)) for i in range(101))
        self.assertGreater(shaking(0.1, 0.4), 0.7)
        self.assertLess(shaking(0.55, 0.66), 0.05)
        self.assertGreater(shaking(0.75, 1.05), 0.7)


if __name__ == "__main__":
    unittest.main()
