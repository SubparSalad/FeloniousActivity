# The save plan

- **Status:** the plan is on `main` (`docs/proposals/save-plan.md`, design version 1). Its two groundwork steps are being built as small pull requests: PC1 part 1 (this one), Web1, then PC1 part 2.
- **Decisions:** the rule is "add, never change", in seven parts, the same in the plugin and the browser game. Numbers come from the plan's tables. PC1 is split in two so the plugin's save files are free again quickly. The picks are in `docs/to-review/save-plan.md`.
- **Done:** the plan (pull request 345). PC1 part 1: `CheckVersions` refuses a section from 1000 to 1999 that the game doesn't know (`IsMustKnowSection` in `SaveSections.h`), one test in `Tests/SaveTests.cpp`, the plan's reserved numbers as comments in `SaveSections.h`, and the plan notes the numbers taken the old way on 24 December.
- **Checked how:** `bash Tools/test-sim.sh`, 1,596 of 1,596 tests; `Tools/check-repo.sh`; one review of the change.
- **Next 3 actions:** 1. Web1: the browser page carries sections it doesn't read (written and tested on a local branch: `GameSave.cpp`, one line in `Game.h`, `build/carried.test.mjs`, two frozen saves). 2. PC1 part 2: `Tools/check-saves.py` (a value number used twice, a kind not in the plan, a kind with no old save, the browser's own kinds), one frozen save for kinds 26, 33, 63 to 67 and 70, `SaveFixtureTests.cpp` finds its folders itself, the stress tool learns the blocks, `fa.Look` counts carried sections. 3. Tell the coordinator when each merges.
- **Open questions:** none for the person.
- **Risks:** PC1 part 2 changes the folder list in `Tests/SaveFixtureTests.cpp`, which a job that adds a frozen save also edits. The browser game compiles the same check, so from this pull request on it also refuses an unknown section from 1000 to 1999.
