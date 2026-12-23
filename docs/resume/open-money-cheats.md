# Resume: closing the four open money cheats

**Status (23 December 2026):** done. Merged into main as pull request 256. All four cheats are fixed for later updates; version one and the browser game did not change. Nothing was run in Unreal.
**Decisions (assumptions the developer can reverse):** a bank report grows with the day's deposits (cap 30); a lock-up holds a notice's days, at least two after a booking; payroll counts only for a week with no cash; the world and you roll separate dice.
**Done:** payroll, dice, deposits, lock-ups, each with tests; three new open bug files (payroll record, clean-file deposit, broken house arrest).
**Open questions:** should a huge deposit open a case on a clean file? Is it right that the investigator now writes to a big depositor about twice as often (about $297k against $123k in the balance test's run)?
**Next 3 actions:** none, unless the developer picks one of the open questions.
**Risks:** the investigator's balance numbers moved with the bigger bank reports.
