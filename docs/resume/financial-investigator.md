# Resume: the financial investigator (queue job 7, law design L31)

**Status (23 December 2026):** picked back up. Helper findings fixed and pushed to `claude/project-thread-e80d45`, no pull request yet. 44 investigator and save tests pass.
**Done:** `Investigator/` model, save section 67, `DT_InvestigatorRules` (accountant share 40 to 30), evidence `NetWorthAnalysis`, tests (model, attack, balance, save), five helpers' findings.
**Decisions:** LaunderingModel and MoneySignals.h untouched. Records, then a letter, then a finding; accountant or settlement can answer. TaxEvasion still needs only NetWorthGap.
**Open (developer's call):** should going quiet for a while make a letter go away (it takes months, not days)?
**Next:** 1. second round: Fable attacker, tester, final review. 2. merge main, check section 67, full tests, check-repo. 3. one pull request, merge when green.
**Stage 3 wiring:** call `LockedUp` from CaughtKeeps, `Advance` each hour, both answers as one action with money and case.
**Risks:** balance numbers are first guesses. Cash taken out and spent counts twice (open bug file). No Unreal wiring until stage 3.
