# Lift the pot (browser game)

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

Status: built and checked; open as a pull request, merging when checks are green.
Done: `Tools/prototype/web/parts/potlift.js` and `.css`, `build/potlift.test.mjs`.
Decisions: docs/to-review/lift-the-pot.md. The Lift chip sits under the pot, the one spot free at 320x568 with the food bottle and stash jar out.
Next: nothing. A second pot needs its own Lift chip under it (`heft(pot)` already takes one pot).
Risk: it moves the closet's `.pot` and `.plant-spot` elements (CSS only); a renamed class stops the pot rising, the words still show.
