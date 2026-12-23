# Resume: the bud tells its story (grow cycle slice 1b, the browser half)

**Status (23 December 2026):** built on the pricing branch (PR 271) and main, played by touch at phone sizes, checks run. PR opens once 271 is merged.
**Decisions:** new runs play `GrowersCut`, a save keeps its own preset (`Presets`, `NewRunPreset` in `World.h`). `Day/BudStory.h` holds a harvest against the best one the same lamp could give; steps always add up. A mistake is named from `BudRemarkPoints` (1.5) on. No feeding in the browser yet, so a washed-out pot is told as too much water. The drawing loads after the title.
**Done:** `Day/BudStory`, `core/BudTalk.cpp`, `web/bud.js`, `web/receipt.js`, `build/bud.test.mjs`, an old save with a harvest, `interface.md`.
**Open:** none.
**Next 3:** merge after review and CI; publish the page (artifact KLX8QZreUabJNdqifxfs9Z, `git lfs pull` first); ask d to sell one rough and one careful harvest.
**Risks:** drying, feeding and shorter days add causes and presets: extend `EBudCause` and `Presets`, and give `KINDS` in `receipt.js` the words.
