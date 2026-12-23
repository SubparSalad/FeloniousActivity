# GitHub's checks and merging sooner

Status: first pull request (compiled files reused, checks skipped by file list, script tests in halves) on `claude/project-thread-p5xty8`.
Before (45 rounds, 23 Dec, 18:00 to 20:00 UTC): push to all green 11.1 min, worst 16.4. Memory checks 485 s. Waiting for a machine 96 s, worst 10 min.
Decisions: no required checks and no "must be up to date" rule on main, so whole workflows are skipped by `paths:`. Merge queue needs an organization, so it's out. Main compiles from scratch once a day.
Done: file lists traced and proven; 6 of 14 re-checks after pulling in main had no clash to fix.
Next: 1. measure after the merge. 2. second pull request: faster Unreal check (local commits, helper's), flaky test_stopping.py, fewer clashes in the hot files. 3. report before and after.
Hot files: SaveRanges.txt, docs/README.md, the plugin's README.md, test-prototype.sh, DT_Barks.csv, Tools/prototype/core.
Risks: a list that lacks a file fails the check in the pull request that needs it; add the file to both copies.
