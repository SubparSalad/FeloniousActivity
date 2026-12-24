# GitHub's checks and merging sooner

Status: done, 23 December 2026. Merged: pull requests 295 (faster checks), 314 (browser tests by name, review pages without an index line, "How not to clash", Node's hang), 327 (faster Unreal check, memory checks compile less) and 332 (saved-number ranges in a file for each example).
Before (45 rounds, 23 Dec, 18:00 to 20:00 UTC): push to all green 11.1 min in the middle case, worst 16.4.
After (19 rounds, 23 Dec, 22:45 to 23:40 UTC): 3.6 min, worst 8.9. With every check running 4.5 min, with some skipped 3.0.
Decisions: no required checks and no "must be up to date" rule on main, so whole workflows are skipped by `paths:`. Merge queue needs an organization, so it's out. Main compiles from scratch once a day. Save section and field numbers stay in one file, because a clash there is a real mistake.
Open: when the speed-test job is done, put Tools/speed/models.csv in the order of the alphabet.
Idea, not done: in Private/Saving/SaveFields.cpp, setting memory aside once in BeginField cut the slowest memory check from 74 to 40 s. It's game code, so it needs its own pull request. The memory checks are the longest check now (4 to 7 min).
Risks: a branch that still changes SaveRanges.txt meets one clash; the page in Fixtures/SaveRanges says what to do.
