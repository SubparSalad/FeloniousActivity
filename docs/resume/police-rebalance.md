# Resume: rebalance stage two police after the warrant fix

**Status (23 December 2026):** paused by the director to free a place. Sweep and hiring "before" done; no table changed yet.
**Picks:** `docs/to-review/police-balance.md`, assumptions except the empty arrest. Numbers: `/mnt/project-files/police-rebalance/findings.md`.
**Pick (not applied):** `DT_CaseRules` (3 rows) `WhisperChancePerDay` 0.6, `RetryWarrantDays` 14; `DT_CaseWarrants` Search `FreshDays` 8.
**Check first:** `CaseModelTests.cpp:2576` (careless searched within 20 days) fails at a 14-day wait, so try 10. Also `:1302`, `:1328`, `CaseSaveTests.cpp:48`.
**Empty arrest (decided by the director, 23 December):** no charge, no arrest, on every path. Not built. `CaseSim::Arrest` holds on strength alone (`CaseModel.cpp:793`, `:1779`); no arrest warrant until there's a charge; then update the open question in `street-deputy.md`.
**Main moved:** it changed `DT_CaseEvidence` and `DT_CaseFeeds` and added a money investigator table, so bring main in and measure again first.
**Open questions:** none that block.
**Next 3:** 1. merge main, rerun the pick and the 10-day variant. 2. tables, tests, `bash Tools/long-game.sh`, hiring replay. 3. PR; the arrest rule as its own change.
**Risks:** money cheats, vehicle and delivery, and heat bug threads change nearby rules.
