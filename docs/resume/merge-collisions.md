STATUS: second round in progress (branch claude/project-thread-y9h2z0, one PR). Two helpers working.
Job: stop parallel branches colliding in the save lists, test-sim.sh and GitHub's checks. No behavior change.
Measured (77 merges replayed since 11:00 23 Dec): sim README 8 (counts, since removed), test-sim.sh 5 (old branches), SaveRanges 2, SavePlays 1, SaveCoverageLists 1.
Decisions: no existing line in the save lists moves, so open branches merge over it. New lines and new systems get own files, found by script.
DT_GameRules.csv stays as it is (its header only collides when two branches add a rule column; a split changes the data table).
Checks (round 2): every job stays, only faster. Memory checks take 600 s, script tests 193 s, queues about 6 s.
Done before: docs/status.md (PR 222), tools find their own files (sim-files.sh), newer pushes stop old checks (PR 226).
Next: 1. take the helpers' commits. 2. Opus review. 3. PR, checks, merge.
Risk: a save test silently covering less. Guard: test count and numbers tried must not change.
