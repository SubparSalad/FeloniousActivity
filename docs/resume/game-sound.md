# Resume: the browser game's sound

- **Status (23 December 2026):** part 1 of 3, hands and events, is finished (pull request 301). The director then stopped all new work to end the round. Parts 2 (places) and 3 (music) wait until the coordinator opens the next one.
- **Decisions:** the director accepted the sounds, and no total limit on the download, as long as the start stays fast (picked 23 December, 21:15 UTC). The size check still holds 3 MB of pictures and sound and 4 MB of music until it is changed. Small choices are in docs/to-review/game-sound.md.
- **Where:** `web/sound.js` is all the title screen carries. It brings in `web/soundmix.js`, the engine, 2.5 seconds later or at the first touch. Numbers are in `web/sound-picks.js`, what a change in the game sounds like in `web/soundscene.js`, the sounds in `listen/make-sounds.py`.
- **Part 2, half made:** `game-sound/part-2-places.patch` in the project's files adds the fridge, hall, street and random house sounds to make-sounds.py. Apply it, copy `fridge`, `neighbors-wall`, `night-room`, `siren-far` and `steps-hallway` (.ogg) from `asset-match/ready/sounds-hands-and-room.zip` into `SourceArt/Audio/Recorded/`, and run the script. How loud each is per place and hour isn't written yet.
- **Part 3, music:** files go in `web/music/`, asked for only after the first touch and after the room's sounds, the day's piece first. None on a phone that saves data. Settings needs a Music switch (line S5 of docs/mobile-quality.md).
- **Open:** nobody has listened to the mix, and nothing was tried on a real phone.
- **Next 3:** hear what the director says of part 1; places; music.
- **Risks:** the start of the game is close to its 450 KB limit, so add nothing to it. Don't fetch from OpenGameArt, Freesound or BigSoundBank: all three turn AI visitors away.
