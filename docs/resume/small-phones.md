# Resume: polish the browser game on small phones

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

**Status (23 December 2026):** play-test-2 points 2, 12, 13, 15 (a note only), 16 to 22 and the haggled-bag bug are fixed on `claude/project-thread-aqcirv` . Two rounds of independent testing are worked in.

**Decisions:** page code only, plus `bag` on the caller in the page's view. No save format change. A later harvest keeps the one product name (the design), and says so. The hand bar takes its own room under the drawing, spare room on a tall screen is kept for it (`roomy`, `--hand-keep` in `room.js`), and the haggle card lies over the room. Sideways shows a "turn upright" card on phone-sized touch screens.

**Done:** `web/cover.js`, `web/drafts.js`, tab ownership in `core/core.js`, hand bar in `style.css` and `room.js`, closet, trays, piles, Tab, end-of-day words, tests in `build/goals.test.mjs`.

**Open questions:** should the second harvest ask for a new name? It changes the shared rules and the save.

**Next 3 actions:** 1. pull request, merge when checks pass. 2. publish `main`'s build to the private page (artifact KLX8QZreUabJNdqifxfs9Z) over its live version. 3. mark the fixed points in the project folder's `play-test-2/findings.md`.

**Risks:** the screen checks are scratch scripts, not tests in the repository. If the kept place misbehaves, removing the `keep` observer in `room.js` leaves the plain bar. At 320 by 480 with the largest text, the goal strip covers the top of the room while something is held. Other threads edit `web/`: merge `main` first.
