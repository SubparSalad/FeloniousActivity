# Resume: the open heat bugs

Status: stopped on 23 December 2026 before any fix, to free room for other work. Nothing in the game changed.
Decisions: fix only the known bugs, no new hunting. Each fix starts with a failing test. One pull request, Opus read before merge. No engine work. Heat is version two, so version one and the browser game must play the same.
Done: found the open heat bugs in docs/bug-hunt/bugs/.
To fix: level-change-missing-from-hour-report, heat-sags-when-marks-fill, highest-heat-level-too-high, inspection-ordered-with-heat-off, flyer-before-inspection-notice, noise-sign-at-exactly-the-limit.
Leave out: heat-started-late-thinks-day-one belongs to the open save bugs work.
Open questions: none.
Next 1: read those six bug files and their Where: lines.
Next 2: split them between two helpers so they share no files.
Next 3: for each, a failing test, the fix, a Fixed: line and a note in docs/changes/.
Risks: the stage-two police rebalance tunes nearby numbers, so take in main before starting.
