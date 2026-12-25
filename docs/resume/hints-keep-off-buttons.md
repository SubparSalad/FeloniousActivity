# Resume: hints and messages off the buttons (quality line R5)

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

Status: pull request 434, to merge when checks pass.
Done: hints move to the nearest clear spot beside their thing (web/chips.js, room.js); the bottom message
misses buttons (web/parts/toast.js); the quality score's robot dries its harvest (build/quality/stages.mjs).
Decisions: docs/to-review/hints-and-messages.md.
Test: node Tools/prototype/build/chips.test.mjs; node Tools/prototype/build/quality.mjs --only R5.
Open: bug harvest-warning-runs-off-a-small-screen (320 wide, largest text). Not checked on a real phone.
Risk: a new thing with no clear spot nearby keeps the least covered one; R5 in the score shows it.
