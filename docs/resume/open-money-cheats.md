# Resume: closing the four open money cheats

**Status (23 December 2026, 17:50 UTC):** paused by the coordinator. All four are fixed, reviewed (save and load too) and pushed on `claude/project-thread-09upgx`. 1,271 of 1,271 tests and `check-repo.sh` pass. No pull request yet, nothing run in Unreal.
**Decisions (assumptions the developer can reverse):** a bank report grows with the day's deposits (cap 30); a lock-up holds a notice's days, at least two after a booking; payroll counts only for a week with no cash; the world and you roll separate dice.
**Done:** payroll, dice, deposits, lock-ups; three new open bug files (payroll record, clean-file deposit, broken house arrest).
**Open questions:** none. A huge deposit on a clean file opens no case, the developer decided on 23 December 2026.
**Next 3 actions:** 1. merge `origin/main` into the branch and rerun the tests. 2. open the pull request. 3. merge when its checks pass.
**Risks:** the investigator thread works in laundering too (told what I touch, no answer). The last fixes (house arrest, two test expectations, one rival test) had no second review.
