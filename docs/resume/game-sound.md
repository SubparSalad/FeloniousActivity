# Resume: the browser game's sound

- **Status (23 December 2026):** part 1 of 3, hands and events, is in review. Then part 2, places. Then part 3, music, loaded last.
- **Decisions:** the director accepted the sounds, and up to about 7 MB for the whole download: 3 MB of pictures and sound, and 4 MB of music that loads last. Small choices are in docs/to-review/game-sound.md.
- **Done:** the sound engine, 45 sounds in takes, the mix, mute and fades, `sound.test.mjs`, `sound-check.mjs`, the listening page.
- **Where:** numbers in `web/sound-picks.js`, what a change in the game sounds like in `web/soundscene.js`, the sounds in `listen/make-sounds.py`.
- **Open:** nobody has listened, and nothing was tried on a real phone.
- **Next 3:** the fridge, hall and street for each place; music; update the private play page and the listening page.
- **Risks:** pull requests 284 and 291 also change `main.js` and `settings.js`, in other lines. Don't fetch from OpenGameArt, Freesound or BigSoundBank: all three turn AI visitors away.
