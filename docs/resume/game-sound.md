# Resume: the browser game's sound

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

- **Status (23 December 2026):** all three parts are finished: hands and events (pull request 301), places (317) and music.
- **Decisions:** the director accepted the sounds, and no total limit on the download, as long as the start stays fast (picked 23 December, 21:15 UTC). The size check no longer holds 3 MB or 4 MB: it prints what loads later, and it fails when anything in `music/` is asked for before the title. Small choices are in docs/to-review/game-sound.md.
- **Where:** `web/sound.js` is all the title screen carries. It brings in `web/soundmix.js`, the engine, 2.5 seconds later or at the first touch. Numbers are in `web/sound-picks.js`, what a change in the game sounds like in `web/soundscene.js`, the sounds in `listen/make-sounds.py`.
- **Part 2, places:** `PLACES` (what runs on, by place and hour) and `ODDS` (what comes by itself) in `sound-picks.js`. `loudHere` and `oddOne` in `soundscene.js` choose, and the page's own drawing keeps the time, so there is no timer.
- **Part 3, music:** cut from the project's own songs by `listen/make-music.py` into `web/music/`. `web/soundmusic.js` chooses and plays the pieces: a spell, then quiet, one decoded at a time, fetched only when it is about to play. None on a phone that saves data or with the Music switch off. How loud: `MUSIC_LOUD` in `sound-picks.js`.
- **Open:** nobody has listened to the mix, and nothing was tried on a real phone.
- **Next 3:** hear what the director says; try it on a real phone; the line and jar screens' own sounds (`handsounds.js`) when they join the game.
- **Risks:** the start of the game is close to its 450 KB limit, so add nothing to it. Don't fetch from OpenGameArt, Freesound or BigSoundBank: all three turn AI visitors away. 4C's record is so low that a phone's speaker plays it only faintly.
