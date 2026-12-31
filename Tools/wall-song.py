#!/usr/bin/env python3
"""Turns recorded songs into 4C's record, as you hear it through the wall.

The songs are recordings, so they stay on this computer in LocalAudio/Room/, and so does what this makes:
SW_Music_Neighbor4C_Loop.wav, which the game then plays in place of the code-made one.

    python3 Tools/wall-song.py                     # SW_Music_4C_Source_*.wav, one after the other, round and round
    python3 Tools/wall-song.py song.wav other.wav  # these songs instead
"""

import argparse
import importlib.util
import pathlib
import sys
import wave

import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "Tools"))
import soundkit  # noqa: E402

ROOM = ROOT / "LocalAudio/Room"
JOIN_SECONDS = 3.0


def read(path):
    with wave.open(str(path), "rb") as file:
        assert (file.getsampwidth(), file.getframerate()) == (2, soundkit.SR), f"{path.name}: needs 16 bits at {soundkit.SR} Hz"
        song = np.frombuffer(file.readframes(file.getnframes()), "<i2").astype(float) / 32768
        return song.reshape(-1, file.getnchannels()).mean(axis=1)


def ring(songs, join_s=JOIN_SECONDS):
    """The songs in a ring: each one fades into the next, and the last into the first, so there is no end to hear."""
    join = soundkit.samples(join_s)
    songs = [soundkit.trim_silence(song) for song in songs]
    assert all(len(song) > 2 * join for song in songs), "a song is too short to fade in and out"
    up = np.sin(np.linspace(0, np.pi / 2, join))
    whole = np.zeros(sum(len(song) - join for song in songs))
    at = 0
    for song in songs:
        song = song.copy()
        song[:join] *= up
        song[-join:] *= up[::-1]
        whole[(at + np.arange(len(song))) % len(whole)] += song
        at += len(song) - join
    return whole


def main(paths):
    spec = importlib.util.spec_from_file_location("make_music", ROOT / "Tools/make-music.py")
    music = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(music)
    paths = [pathlib.Path(path) for path in paths] or sorted(ROOM.glob("SW_Music_4C_Source_*.wav"))
    if not paths:
        sys.exit(f"No songs in {ROOM.relative_to(ROOT)}. They only exist on a computer that has the recordings.")
    # Songs come out of a studio at different levels, and 4C doesn't touch the knob between them.
    songs = [soundkit.level(read(path), average=True)[0] for path in paths]
    heard = music.behind_the_wall(soundkit.even(ring(songs)), np.random.default_rng(1))
    loud, lufs, peak, _ = soundkit.level(heard, loop=True, average=True)
    soundkit.write_wav(ROOM / "SW_Music_Neighbor4C_Loop.wav", loud)
    print(f"SW_Music_Neighbor4C_Loop.wav: {len(loud) / soundkit.SR:.0f} s, {lufs:.1f} LUFS, peak {peak:.1f} dB, "
          f"jump at the seam {soundkit.seam_jump(loud):.2f}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Turns recorded songs into 4C's record, as you hear it through the wall.")
    parser.add_argument("songs", nargs="*", help="WAV files to ring together; none means SW_Music_4C_Source_*.wav in LocalAudio/Room")
    main(parser.parse_args().songs)
