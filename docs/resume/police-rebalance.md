# Resume: rebalance stage two police after the warrant fix

**Status (23 December 2026):** paused by the director to free a place. Sweep and hiring "before" done; no table changed yet.
**Picks and open choices:** `docs/to-review/police-balance.md`, all assumptions. Numbers: `/mnt/project-files/police-rebalance/findings.md`.
**Pick (not applied):** `DT_CaseRules` (3 rows) `WhisperChancePerDay` 0.6, `RetryWarrantDays` 14; `DT_CaseWarrants` Search `FreshDays` 8.
**Check first:** `CaseModelTests.cpp:2576` (careless searched within 20 days) fails at a 14-day wait, so try 10. Also `:1302`, `:1328`, `CaseSaveTests.cpp:48`.
**Empty arrest (assumption):** no charge, no arrest everywhere. A rule change of its own, not a balance number.
**Main moved:** it changed `DT_CaseEvidence` and `DT_CaseFeeds` and added a money investigator table, so bring main in and measure again first.
**Open questions:** none that block.
**Next 3:** 1. merge main, rerun the pick and the 10-day variant. 2. tables, tests, `bash Tools/long-game.sh`, hiring replay. 3. PR.
**Risks:** money cheats, vehicle and delivery, and heat bug threads change nearby rules.
