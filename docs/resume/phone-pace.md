# Resume: phone pace for the browser game

**Status (23 December 2026):** built as step 6 of [the phone-game plan](../mobile-game.md#the-phones-pace), in [PR 284](https://github.com/SubparSalad/FeloniousActivity/pull/284), fitted onto the grower's cut. Not merged yet, and nobody has played it on a phone.

**Decisions:** the browser game plays a row of its own, `Phone` in `DT_GameRules`. `Phone` is `GrowersCut`, the new runs' rules, and `Tools/check-data.py` lets only three columns differ. The PC demo's `VersionOne` is untouched. The day is 12 minutes and no shorter, because the grow cycle needs room. `DoorWaitMinutes` 150 keeps the wait at the door at 75 real seconds. Only the run's first customer comes early (`FirstVisitHoursAfterText` 2), their text waits until evening, and a late yes gives an hour's notice; moving every knock was turned down, because it cost players who go to bed early $39 to $77 a week. It is on by default: **Settings, Controls, Phone pace** turns it off for the next new run, and a run keeps the pace it started with.

**Done:** the row and its new column, the selling model, the data check, the game core (`new <seed> <tester> phone`, and a save that brings its own rules back), the setting, the Sandbox's sliders by row, a robot week and four scenarios in `Tools/test-prototype.sh`, the docs and `docs/changes/added-phone-pace.md`.

**Measured:** the first sale comes at 3.1 minutes (careful) and 3.3 (casual) instead of 7.7 and 7.8, inside 4 minutes in 100% and 98% of runs. The first harvest and the money after rent didn't move. Every table, and what was tried first, is in the section linked above.

**Open questions for the owner:** is about one minute between the first text and the knock enough on a real phone, or should the 2 be a 3? A Sandbox slider for it would let you feel both. Which pace do playtests that judge the PC demo's week use? Does the grow cycle's preset get a phone row of its own?

**Next 3 actions:** 1. Review and merge: step 6 changes rules, so it gets a review and the balance sweep first. 2. Build `main` for the private page and play a first run beside a real clock, with the watch list at the end of the section. 3. Once the grow cycle's first slices are in, count the real actions of a cutting day and check the 12 again.

**Risks:** the 72 and 30 actions a day are assumptions, and the grow cycle's windows were sized for a 15-minute day. Day 1 has no evening knock any more. The playtest report still measures a phone run against the PC demo's target times and simulated players.
