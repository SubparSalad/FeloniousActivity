# Resume: everything answers a touch

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

**Status (24 December 2026):** both parts built and scored: what answers a touch (pull request 344), and the things that still moved nothing (`moments.js`).
**Decisions:** one layer that listens to the page and watches where cards appear, so no other file knows about it. Only `translate`, `scale` and opacity move. It loads at the first touch from `juice.js`; `main.js` wasn't changed. The choices are in [the review list](../to-review/answers-to-a-touch.md).
**Done:** `web/motion.js`, `web/motion.css`, `build/motion.test.mjs`. `web/moments.js`, `build/moments.test.mjs`. Lines T1, M3 and M4 of [the quality page](../browser/mobile-quality.md) pass. The scoring scripts are in the project's files, `aaa-polish/scripts/touch/`.
**Measured:** 158 of 158 things look pressed (44 of 156 before), 26 of 26 arrivals and exits are smooth (0 before), 40 of 40 actions move something (30 before), a press shows in 26 ms on a processor slowed four times, a resting room costs the same as before.
**Open questions for the owner:** none that block work.
**Next 3 actions:** 1. a new rendered place adds `data-touch` to the boxes of its things. 2. a place that gets rendered pictures brings its own movements and takes its old ones out of `moments.js`. 3. somebody tries it on a real phone.
**Risks:** Chromium only, never a real iPhone. A Safari older than 18 takes a closed card away at once, as before.
