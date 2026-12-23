STATUS: third small pull request open (the test script finds its files). PRs 219 and 223 are in it. It merges once its checks pass.
Job: stop open pull requests from conflicting with each other. Branch claude/project-thread-19i1bn, one PR.
Found (merges replayed with git merge-tree): docs/status.md conflicted most since the changelog fix, then the test count in the sim README.
Decision: pull requests don't commit docs/status.md. `Tools/status.py --check` passes a page that is only behind (still main's copy)
and fails a page a branch changed and left wrong. The daily checks run `python3 Tools/status.py` and commit the page.
Same approach as the bug page in PR 216. The test count is left to PR 190.
Done: status.py, 5 new tests in Tools/tests/test_status.py, CLAUDE.md, CONTRIBUTING.md, README.md, check-repo.sh comments.
Open question: none for the developer.
Next: 1. the daily checks' instructions must include `python3 Tools/status.py` (coordinator). 2. Open pull requests take main's copy of the page.
3. Done since: checks stop when a newer push replaces them (PR 226). Tools/sim-files.sh finds models and test files for
Tools/test-sim.sh, Tools/sim-speed.sh and Tools/stress-saves/Makefile (which read the old lists and broke), with a guard that every SIM_TEST written was built.
Not fixed, no small fix: the own model lists in Tools/balance-sweep.sh, replay-session.sh and long-game.sh (they could use
sim_models), the ColumnsCheck lines in test-sim.sh, the header row of Data/Core/DT_GameRules.csv, and the tails of
Tests/SavePlays.h, SaveSamples.h, SaveRanges.txt and Tools/stress-saves/exercise.h (each would need one file per system).
Risk: if no daily check runs, the page on main stays behind. Nothing fails; the check prints how many lines behind it is.
