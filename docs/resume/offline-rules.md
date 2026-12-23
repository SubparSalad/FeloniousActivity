# Offline and vacation rules (queue job 6)
STATUS: stopped on 23 Dec 2026 because d asked to free workers; restart later. No PR, not merged. Branch claude/project-thread-hmzuf0.
Done: Away/AwayModel.{h,cpp}, AwayModelColumns.h, Data/Away/DT_AwayRules.csv, Tests/AwayData.h and AwayModelTests.cpp.
Tests: 1282 of 1283 pass. The failure is a real bug: ServeWhileAway runs before the raid is due (pass it Now, check SearchWaits).
Decisions: always-on servers only (Update 4), solo and co-op still stop; an hour away is an hour, 7 days at most, police too; off until the game sets bEnabled.
Assumptions to tell d: signed while somebody was on = full search, not paper; $500 and 2 bags always stay; regulars drift 10% a day to 50%; 14 days between vacations.
Open: L15, L26 and O22 are still Pending in the design docs. L17 (prison time while offline) isn't built.
Next 1: fix that test, then save section 67 (AwaySaveSections, SaveCoverageLists, samples, stress save).
Next 2: check-data.py, row-structs.md, Data/README, docs/mechanics/13-while-youre-away.md, docs/changes, Tools/status/systems.toml, sim README.
Next 3: two Sonnet helpers (tests and balance; exploits), Opus read with save and load, one PR, merge when checks pass.
Risks: call Step after every case hour, and run the hours from TakeBusinessHours/TakePoliceHours before Joined. check-repo fails until Next 1 and 2.
