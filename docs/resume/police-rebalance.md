# Resume: rebalance stage two police after the warrant fix

**Status (23 December 2026):** paused by the director to free a place. Sweep and hiring "before" done; no table changed yet.
**Pick (not applied):** `DT_CaseRules` Stage2/Stage3/Update2 `WhisperChancePerDay` 0.4 to 0.6 and `RetryWarrantDays` 3 to 14; `DT_CaseWarrants` Search `FreshDays` 7 to 8.
**Result at 480 games:** searched (steady/hustler/casual) 23/29/25% now, 21/28/30% with the pick; first arrests day 64/45/72; hustler keeps 51% of steady.
**Misses:** casual searched 30% (target 25% or less); car day 55 for steady and casual (new-caller warnings alone hold it near 48).
**Breaks:** `CaseModelTests.cpp:1302`, `:1328`, `:2576`, `CaseSaveTests.cpp:48`; `weeks-44-47.md:297` quotes a changed number.
**Hiring:** on today's tables no crew pays for anyone; the long-game doc's claims are stale.
**Left alone:** an arrest with nothing to charge empties the case file (`docs/street-deputy.md`): the director's call.
**Details and replay script:** `/mnt/project-files/police-rebalance/findings.md`.
**Open questions:** none.
**Next 3:** 1. apply the pick, fix the four tests. 2. `bash Tools/long-game.sh`, replay hiring. 3. bring in main, measure again, PR.
**Risks:** money cheats, vehicle and delivery, and heat bug threads change nearby rules.
