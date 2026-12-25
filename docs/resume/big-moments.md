# Big moments (job 6): where it stands

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

Status: built, tested, reviewed. Merge, then update the private play page.
Done: web/bigmoments.js and .css (late-loaded), 11 pictures from Tools/browser-art/sill.py and hall.py, moments.js hooks, the sticker and first-bud flights.
Decisions: docs/to-review/big-moments.md.
Missing sounds (none added): no sound of its own for the first sale (uses cash and tally), the first harvest (uses the harvest sound) or a sticker landing. The end of the day uses its own day-end sound.
Not part of this job and still failing A4: the naming and trimming screens.
Risks: seen in Chromium on a server only, not on a real phone or in Safari.
Still failing: P4 (two sounds), P3 and M6 (only cash flies to a counting number; a counter is needed for bag, harvest, sticker, rent, day), A4.
Next: 1. pull request and merge. 2. play page.
