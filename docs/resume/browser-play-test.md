# Resume: play testing the browser prototype

**Status (23 December 2026):** second play test done (pull requests 217 and its storage follow-up). Its worst findings are now fixed on `claude/project-thread-jw4090`, page code only: a warning at Accept, one at Hand over for a wrong-size bag, "no seeds left" said in three places.

**Done:** `canFill` and the `noseeds` line in `web/goals.js`, the order card in `web/phone.js` (buttons stack on a small phone), the gap's warning in `web/door.js`, `plantStands` in `web/morning.js`, tests in `build/goals.test.mjs` and `build/morning.test.mjs`.

**Decisions:** a warning, never a refusal: a ripe plant can still be cut before the knock, and a light bag can still be handed over. The warning reads bag sizes as marked, never true weights. A heavy bag still sells at the ordered size's price, as designed: the customer texts about it later. No new system for the quiet mid-week: passed to "Design the demo's full grow cycle". The rest of the findings are taste, left for the developer.

**Open for the developer:** `prototype-checks/play-test-2/findings.md` in the project folder, points 2, 4, 5, 8, 9 and 11 to 22.

**Next 3 actions:** 1. second read done and acted on (one open bug: the haggled bag); merge once checks pass. 2. build from main and update the private page over its live version. 3. ask how the warnings feel.

**Risks:** the layout and touch scripts are scratch files in the project folder, not tests in the repository. "Build the next mobile step" also edits `web/`.
