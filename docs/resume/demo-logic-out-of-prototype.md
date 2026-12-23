# Resume: move demo logic out of the prototype
**Status (23 December 2026):** done on the branch, pull request open, waits for checks and a second read (game logic).
**Decisions:**
- One new model, `Day/DayModel.h` (namespace `DaySim`), plain C++. The prototype's `Game.cpp` calls it; `FToday` there is `DaySim::FDay` plus the nudge flags, so the save holds what it held.
- The check of a typed name stays out: that is `NameSim` in pull request 219. Here is only when a bag waits for a name.
- "Re-buzz" is the phone buzzing again for an unread text, not somebody at the door.
- The jar's "careful grower" numbers (a 0.8 pour within 0.05 of thirsty) are constants in the header, as the prototype had them.
**Done:** model, save section 3 for the day's notes and the phone (the repository's save check asks for it), 27 tests, prototype switched over, `fa.Look` lines, guides for weeks 11, 13, 14 and 20, readiness page job 4.
**Checked:** the prototype answers all 54,414 robot lines of main's test the same, byte for byte; 86 deliberate breaks of the model, 84 noticed by the tests (the other 2 change nothing).
**Next:** 1. Second read. 2. Bring in main once, fix the test count in the plugin README. 3. Merge when checks pass.
**Risks:** pull request 219 edits the same lines of `Tools/test-sim.sh`, the plugin README and weeks-10-13.md; `WeekPlaythroughTests.cpp` still has its own copy of the jar (held by pull requests 218 and 224).
