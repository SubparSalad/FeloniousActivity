# Resume: the browser game's sound

- **Status (23 December 2026):** part 1, hands and events (pull request 301), and part 2, places, are finished. Part 3, music, is next, as its own pull request.
- **Decisions:** the director accepted the sounds, and no total limit on the download, as long as the start stays fast (picked 23 December, 21:15 UTC). The size check still holds 3 MB of pictures and sound and 4 MB of music until it is changed. Small choices are in docs/to-review/game-sound.md.
- **Where:** `web/sound.js` is all the title screen carries. It brings in `web/soundmix.js`, the engine, 2.5 seconds later or at the first touch. Numbers are in `web/sound-picks.js`, what a change in the game sounds like in `web/soundscene.js`, the sounds in `listen/make-sounds.py`.
- **Part 2, places:** `PLACES` (what runs on, by place and hour) and `ODDS` (what comes by itself) in `sound-picks.js`. `loudHere` and `oddOne` in `soundscene.js` choose, and the page's own drawing keeps the time, so there is no timer.
- **Part 3, music:** cut from the project's own songs by `listen/make-music.py` into `web/music/`. `web/soundmusic.js` chooses and plays the pieces: a spell, then quiet, one decoded at a time. None on a phone that saves data. Still to do: join it to `soundmix.js` and give Settings a Music switch (line S5 of docs/mobile-quality.md).
- **Open:** nobody has listened to the mix, and nothing was tried on a real phone.
- **Next 3:** join the music; the Music switch; hear what the director says of the places.
- **Risks:** the start of the game is close to its 450 KB limit, so add nothing to it. Don't fetch from OpenGameArt, Freesound or BigSoundBank: all three turn AI visitors away.
