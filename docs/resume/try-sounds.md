# Resume: real sounds in the browser game

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

**Status (23 December 2026):** pull request 251 carries d's choices; merge it when its checks pass. Listening page: https://claude.ai/artifact/LUT1qk6dGECA8jvtAN28mZ
**Done:** 26 CC0 clips (`web/sounds/`, credits there and in the asset log), wired through `web/sound-picks.js` and `web/samples.js`, listening page `Tools/prototype/listen/`. Built game tested: `test-prototype.sh` matches.
**Decisions:** d chose every pick except the scissors, which stay on the old tone. Scale beep and money counting up stay on tones. d: "These will be adjusted later, but they'll do for now."
**Open for d:** nothing now. Nothing tried on a real iPhone.
**Next 3 actions:** 1. merge 251. 2. build from main, update the private game page (KLX8QZreUabJNdqifxfs9Z) over its live version (it matched main at b5cb1c6). 3. later sound changes: edit `sound-picks.js`, republish both pages.
**Risks:** "Build the next mobile step" and "Polish the game on small phones" also edit `web/`. `kenney.nl` refuses scripts, so Kenney's packs come from his own uploads on OpenGameArt.
