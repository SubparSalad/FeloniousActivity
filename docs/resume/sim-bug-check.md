# Resume: daily simulation bug check

**Status (23 December 2026):** run 1 is done and its pull request fixes four bugs in the people at the door and in heat. The thread "Check the simulation for bugs daily" runs every day at 16:36 UTC through the scheduled task "Daily simulation bug check". It is one of ten bug hunters: money and trades, two-player games and nonsense data belong to others. **Last checked commit on main:** `b54f451`. The next run starts with what merged after it.

**Decisions:** a finding counts only when a small program shows it going wrong. One pull request per run, each fix with a test that fails first, a `fixed-` change file and a bug file. Runs are explorative: a new angle and new seeds each time. Every run refreshes `docs/status.md` and the bug page.

**Covered closely (23 December):** `Hallway`, `Heat` with its save section, and `Nerve`: read in full and fuzzed. Proof programs are in the project files, `sim-bug-check/2026-12-23/`.

**Open bugs from run 1, each with a file in `docs/bug-hunt/bugs/`:** night-heat-missing-from-summary and deputy-on-the-floor-who-hides (both need the developer's choice), heat-sags-when-marks-fill, flyer-before-inspection-notice, level-change-missing-from-hour-report, heat-started-late-thinks-day-one, highest-heat-level-too-high, inspection-ordered-with-heat-off, noise-sign-at-exactly-the-limit, visit-check-misses-midnight, moldy-samples-all-taken.

**Suspected, not proven:** eight one-hour `Sleep` calls restore more Nerve than one eight-hour call; a second extra visitor plans a second knock from Doreen; the neighbor's comment comes with nothing a neighbor noticed; a haggler left to time out isn't remembered as sent away; `BagTooLight` opens the door before it refuses.

**Next 3 actions:** 1. Fix heat-sags-when-marks-fill and highest-heat-level-too-high, which need no choice. 2. Check the two selling suspicions above. 3. Next parts, the demo first: the stash, pre-rolls and cash bricks, crafting and the notebook, gear, skills, grow problems, strains, the grow room, regulars' memory, the session log, then the later stages and the save store.

**Risks:** main takes dozens of merges a day in this plugin, so use helpers for the reading and keep only conclusions in the thread. The README's test count changes in every pull request that adds tests, so bring in main right before merging.
