# GitHub's checks and merging sooner

Status: merged are pull requests 295 (faster checks), 314 (browser tests by name, review pages without an index line, "How not to clash", Node's hang) and 327 (faster Unreal check, memory checks compile less). Last one: the saved-number ranges in a file for each example, from `claude/project-thread-p5xty8`, after the police pull request (330).
Before (45 rounds, 23 Dec, 18:00 to 20:00 UTC): push to all green 11.1 min, worst 16.4.
After (23 Dec, 23:00 UTC): 4.5 min (314) and 4.4 min (327) with all nine checks, 3.1 min when only the browser game changed. The Unreal check went from about 2.8 to 1.2 min.
Decisions: no required checks and no "must be up to date" rule on main, so whole workflows are skipped by `paths:`. Merge queue needs an organization, so it's out. Main compiles from scratch once a day. Save section and field numbers stay in one file, because a clash there is a real mistake.
Next: 1. merge the split. 2. when the speed-test job is done, put Tools/speed/models.csv in the order of the alphabet. 3. a round that changes the simulation's core hasn't been timed.
Idea, not done: in Private/Saving/SaveFields.cpp, setting memory aside once in BeginField cut the slowest memory check from 74 to 40 s. It's game code, so it needs its own pull request.
Risks: a branch that still changes SaveRanges.txt meets one clash; the page in Fixtures/SaveRanges says what to do.
