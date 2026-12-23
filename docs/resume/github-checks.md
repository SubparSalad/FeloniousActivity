# GitHub's checks and merging sooner

Status: pull request 295 (faster checks) is merged. The file splits are ready on `claude/project-thread-p5xty8` and wait: merge them only when no other pull request is open (developer and coordinator, 23 Dec).
Before (45 rounds, 23 Dec, 18:00 to 20:00 UTC): push to all green 11.1 min, worst 16.4. Memory checks 485 s. Waiting for a machine 96 s, worst 10 min.
Decisions: no required checks and no "must be up to date" rule on main, so whole workflows are skipped by `paths:`. Merge queue needs an organization, so it's out. Main compiles from scratch once a day. Save section and field numbers stay in one file, because a clash there is a real mistake.
Done: SaveRanges in a file for each example, browser tests found by name, docs/to-review without index lines, models.csv by the alphabet, CONTRIBUTING.md "How not to clash", the browser check's hang (Node 24, run-node.sh).
Next: 1. the splits' pull request once the board is clear; if main's SaveRanges.txt changed by then, sort its new lines into the files by name. 2. faster Unreal check (helper's commits, local). 3. report before and after.
Risks: a branch that still changes SaveRanges.txt meets one clash; the page in Fixtures/SaveRanges says what to do.
