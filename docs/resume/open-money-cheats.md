# Resume: closing the four open money cheats

**Status (23 December 2026):** started. Later updates only; version one and the browser game must not change. Branch `claude/project-thread-09upgx`.
**Decisions (assumptions the developer can reverse):** a bank report grows with the day's deposits; a lock-up stops a notice's count instead of starting it again; a week with any cash in the pay is a cash week; the world and the player get a row of dice each.
**Done:** nothing yet.
**Who does what:** me: deposits (`LaunderingModel.cpp`) and lock-ups (`PropertyModel.cpp`). Helper 1: payroll (crew). Helper 2: dice (fronts, rivals).
**Open questions:** none.
**Next 3 actions:** 1. a failing test, then the fix, for each. 2. Opus review, save and load included. 3. one pull request, merge when checks pass.
**Risks:** old saves must still open; the investigator thread works in laundering too (told what I touch).
