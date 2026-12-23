# Resume: move demo logic out of the prototype
**Status (23 December 2026):** pull request 234 is open, second read done (OK to merge, four small notes, three fixed), waits for GitHub's checks.
**Decisions:**
- One new model, `Day/DayModel.h` (namespace `DaySim`), plain C++. The prototype's `Game.cpp` calls it; `FToday` there is `DaySim::FDay` plus the nudge flags, so the save holds what it held.
- The check of a typed name stays out: that is `NameSim` in pull request 219. Here is only when a bag waits for a name.
- "Re-buzz" is the phone buzzing again for an unread text, not somebody at the door.
- The jar's "careful grower" numbers (a 0.8 pour within 0.05 of thirsty) are constants in the header, as the prototype had them.
**Done:** model, save section 3 for the day's notes and the phone (the repository's save check asks for it), 28 tests, prototype switched over, `fa.Look` lines, guides for weeks 11, 13, 14 and 20, readiness page job 4.
**Checked:** the prototype answers all 54,414 robot lines of main's test the same, byte for byte; 86 deliberate breaks of the model, 84 noticed by the tests (the other 2 change nothing). After main came in: the PC build answers the same as main's on all seven robot weeks, 1,231 of 1,231 simulation tests pass.
**Next:** 1. Merge when checks pass on the final commit. 2. Tell the coordinator about the jar numbers. 3. Resolve the thread.
**Risks:** main was brought in on 23 December (after pull requests 219, 224, 231 and 232); `WeekPlaythroughTests.cpp` still has its own copy of the jar, which a later pull request can point at `DaySim::StartingJar`. **Open:** the jar's three numbers (`JarWaterMargin`, `JarPourShare`, `JarGrowDaysMax`) belong in `DT_GameRules`; left for the thread that holds that table, because moving them here would change what the browser page is sent.
