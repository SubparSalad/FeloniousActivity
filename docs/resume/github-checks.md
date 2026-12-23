# GitHub's checks and merging sooner

Status: pull request 295 (faster checks) is merged. Now two more from `claude/project-thread-p5xty8`: first what doesn't touch the save files, then the split of the saved-number ranges once the police job (branch 3hu1vo) has merged.
Before (45 rounds, 23 Dec, 18:00 to 20:00 UTC): push to all green 11.1 min, worst 16.4. Memory checks 485 s. Waiting for a machine 96 s, worst 10 min.
After (first look, 21:00 UTC): a browser-only change 3.1 min; on main, memory checks 6.0 to 6.6 min, clang++ 1.4 to 1.8 min, half to nearly all files reused.
Decisions: no required checks and no "must be up to date" rule on main, so whole workflows are skipped by `paths:`. Merge queue needs an organization, so it's out. Main compiles from scratch once a day. Save section and field numbers stay in one file, because a clash there is a real mistake.
First: browser tests found by name, docs/to-review without index lines, CONTRIBUTING.md "How not to clash", the browser check's hang (Node 24, run-node.sh).
Second: SaveRanges.txt in a file for each example, models.csv by the alphabet, the simulation page's status one thing to a line. Ready in commits c840eca8 and 5bcdc0b2; the split itself is remade from main's list.
Next: 1. merge both. 2. faster Unreal check (a bundle in the project's files, checks/). 3. report before and after.
Risks: a branch that still changes SaveRanges.txt meets one clash after the second.
