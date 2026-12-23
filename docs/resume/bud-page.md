# Resume: the bud tells its story (grow cycle slice 1b, the browser half)

**Status (23 December 2026):** on top of main, reviewed and checked twice, all findings fixed with tests. PR open, merges once CI passes.
**Decisions:** new runs play `GrowersCut`, a save keeps its own preset (`Presets`, `NewRunPreset` in `World.h`). `Day/BudStory.h` holds a harvest against the best one the same lamp could give; steps always add up. A mistake is named from `BudRemarkPoints` (1.5) on. No feeding in the browser yet, so a washed-out pot is told as too much water. The drawing loads after the title.
**Done:** `Day/BudStory`, `core/BudTalk.cpp`, `web/bud.js`, `web/receipt.js`, `build/bud.test.mjs`, an old save with a harvest, `interface.md`.
**Open:** none.
**Next 3:** publish the page after the merge (artifact KLX8QZreUabJNdqifxfs9Z, `git lfs pull` first); ask d to sell one rough and one careful harvest; the parts of `docs/first-ten-minutes.md` for slice 1 that belong on this page, as a small PR.
**Risks:** drying, feeding and shorter days add causes and presets: extend `EBudCause` and `Presets`, and give `KINDS` in `receipt.js` the words.
