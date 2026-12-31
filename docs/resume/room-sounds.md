# Room sounds: resume

**Status (31 December 2026): done, waiting to be joined into the combined copy.** Local branch `claude/room-sounds`, on top of the combined copy with rent and sleep, not pushed. Every play test, the two-player run and all test suites pass.
**Decisions:** in [the choices to review](../to-review/room-sounds.md). One player on the game state of every PC, nothing sent. The settings job moves the volume groups' sliders and shows the captions; this job makes the groups and calls `ShowSound` from `URoomSoundsComponent::Note` once that function is joined.
**Done:** tables, take rules with tests, the player, sounds for every action, the bed and the closet, `Tools/build-sounds.py` (75 sounds, 5 volume groups), `Tools/wall-song.py`, the play test, the notes. Measured: a recorded evening minute has no gap and no click, averages -38.5 LUFS, and steps back under a buzz.
**Open questions:** none.
**Next:** 1. Join the branch into the combined copy. 2. Whoever joins second, the sounds or the settings, adds the line that shows a caption from `URoomSoundsComponent::Note`. 3. The first-ten-minutes job plays the `Yawn` row with its nudges.
**Risks:** nobody has listened yet. Loudness and taste need ears.
