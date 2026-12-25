# Resume: phone pace for the browser game

**The browser game was closed on 24 December 2026:** its next steps below won't be done. **Status (23 December 2026):** done and merged ([PR 284](https://github.com/SubparSalad/FeloniousActivity/pull/284), follow-up [PR 298](https://github.com/SubparSalad/FeloniousActivity/pull/298)), step 6 of [the phone-game plan](../browser/mobile-game.md#the-phones-pace), and on the private play page. Nobody has played it on a phone yet.

**Decisions:** the browser game plays a row of its own, `Phone` in `DT_GameRules`. `Phone` is `GrowersCut`, the new runs' rules, and `Tools/check-data.py` lets only three columns differ. The PC demo's `VersionOne` is untouched. The day is 12 minutes and no shorter, because the grow cycle needs room. `DoorWaitMinutes` 150 keeps the wait at the door at 75 real seconds. Only the run's first customer comes early (`FirstVisitHoursAfterText` 2), their text waits until evening, and a late yes gives an hour's notice; moving every knock was turned down, because it cost players who go to bed early $39 to $77 a week. It is on by default: **Settings, Controls, Phone pace** turns it off for the next new run, and a run keeps the pace it started with.

**Done:** the row and its new column, the selling model, the data check, the game core (`new <seed> <tester> phone`, and a save that brings its own rules back), the setting, the Sandbox's sliders by row, a robot week and four scenarios in `Tools/test-prototype.sh`, the docs and the change note.

**Measured:** the first sale comes at 3.1 minutes (careful) and 3.3 (casual) instead of 7.7 and 7.8, inside 4 minutes in 100% and 98% of runs. The first harvest and the money after rent didn't move. Every table, and what was tried first, is in the section linked above.

**Open questions for the owner:** is about one minute between the first text and the knock enough on a real phone, or should the 2 be a 3? A Sandbox slider for it would let you feel both. Which pace do playtests that judge the PC demo's week use? Does the grow cycle's preset get a phone row of its own?

**Next 3 actions:** 1. The owner starts a **New run** on the play page beside a real clock, with the watch list at the end of the section. 2. If a minute from text to knock feels wrong, change `FirstVisitHoursAfterText` in the `Phone` row. 3. As more of the grower's cut lands, count the real actions of a cutting day and check the 12 again.

**Risks:** the 72 and 30 actions a day are assumptions, and the grow cycle's windows were sized for a 15-minute day. Day 1 has no evening knock any more. The playtest report still measures a phone run against the PC demo's target times and simulated players.
