STATUS: done. Merged in PR 222. The checks queue fix (a newer push stops the older run, never on main) is a second small PR.
Job: stop open pull requests from conflicting with each other. Branch claude/project-thread-19i1bn, one PR.
Found (merges replayed with git merge-tree): docs/status.md conflicted most since the changelog fix, then the test count in the sim README.
Decision: pull requests don't commit docs/status.md. `Tools/status.py --check` passes a page that is only behind (still main's copy)
and fails a page a branch changed and left wrong. The daily checks run `python3 Tools/status.py` and commit the page.
Same approach as the bug page in PR 216. The test count is left to PR 190.
Done: status.py, 5 new tests in Tools/tests/test_status.py, CLAUDE.md, CONTRIBUTING.md, README.md, check-repo.sh comments.
Open question: none for the developer.
Next: 1. the daily checks' instructions must include `python3 Tools/status.py` (coordinator). 2. Open pull requests take main's copy of the page.
3. Later collision points, not fixed here: the one-line lists in Tools/test-sim.sh (38 conflicts in two days), the header row of
Data/Core/DT_GameRules.csv, and the tails of Tests/SavePlays.h, SaveSamples.h, SaveRanges.txt and Tools/stress-saves/exercise.h.
Risk: if no daily check runs, the page on main stays behind. Nothing fails; the check prints how many lines behind it is.
