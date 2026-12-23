STATUS: second round, one PR from branch claude/project-thread-y9h2z0. Testing after merging main; then Opus review.
Job: stop parallel branches colliding in the save lists and test-sim.sh. No behavior change.
Measured (77 merges replayed since 11:00 23 Dec): sim README 8 (counts, since removed), test-sim.sh 5 (old branches), SaveRanges 2, SavePlays 1, SaveCoverageLists 1.
Done: new save systems go in Tests/SaveSystems/, new range lines in Fixtures/SaveRanges/, column checks found by script.
No existing line in the save lists moved, so open branches merge over it. DT_GameRules.csv unchanged.
Faster checks: handed to "Speed up GitHub's checks" (commit 4269ef90, reverted on this branch); .github is theirs.
Done before: docs/status.md (PR 222), tools find their own files (sim-files.sh), newer pushes stop old checks (PR 226).
Next: 1. retest. 2. Opus review. 3. PR, checks, merge, tell "Speed up GitHub's checks" and "Fix the open save bugs".
Risk: a save test silently covering less. Guard: test count and numbers tried must equal main's.
