# Resume: real sounds in the browser game

**Status (23 December 2026):** pull request 251 open, waiting on its checks. Listening page is up: https://claude.ai/artifact/LUT1qk6dGECA8jvtAN28mZ
**Done:** 26 CC0 clips (`web/sounds/`, credits there and in the asset log), recommended ones wired (`web/sound-picks.js`, `web/samples.js`), listening page `Tools/prototype/listen/`. Built game tested: `test-prototype.sh` matches.
**Decisions:** tones kept for the scale beep and money counting up. Clips sit level with the tones they replace (measured above 200 Hz).
**Open for d:** which sounds to keep (the page's **Copy my choices**). Nothing has been heard by ear.
**Next 3 actions:** 1. merge 251 once checks pass. 2. build from main, update the private game page (KLX8QZreUabJNdqifxfs9Z) over its live version (it matched main at b5cb1c6). 3. apply d's choices in `sound-picks.js` and republish both pages.
**Risks:** "Build the next mobile step" and "Polish the game on small phones" also edit `web/`. Not tried on a real iPhone. `kenney.nl` refuses scripts, so Kenney's packs come from his own uploads on OpenGameArt.
