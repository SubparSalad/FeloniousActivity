"""The ring of songs in Tools/wall-song.py."""

import importlib.util
import pathlib
import unittest

try:
    import numpy as np
except ImportError:
    np = None

ROOT = pathlib.Path(__file__).resolve().parents[2]


@unittest.skipUnless(np, "needs numpy")
class WallSongTest(unittest.TestCase):
    def setUp(self):
        spec = importlib.util.spec_from_file_location("wall_song", ROOT / "Tools/wall-song.py")
        self.wall_song = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.wall_song)

    def test_the_ring_has_no_gap_and_no_jump(self):
        noise = np.random.default_rng(3)
        songs = [noise.normal(0, 0.1, self.wall_song.soundkit.samples(10)) for _ in range(2)]
        ring = self.wall_song.ring(songs, join_s=2.0)
        self.assertEqual(len(ring), sum(map(len, songs)) - 2 * self.wall_song.soundkit.samples(2.0))
        # Equally loud all the way round, the joins and the seam too.
        tenth = len(ring) // 10
        loudness = [np.sqrt(np.mean(np.roll(ring, tenth // 2)[i * tenth:(i + 1) * tenth] ** 2)) for i in range(10)]
        self.assertLess(max(loudness) / min(loudness), 1.1)


if __name__ == "__main__":
    unittest.main()
