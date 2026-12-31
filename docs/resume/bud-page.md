# Resume: the bud tells its story (grow cycle slice 1b, the browser half)

**The browser game was closed on 24 December 2026:** its next steps below won't be done.

**Status (23 December 2026):** slice 1's browser half merged in PR 285. This change adds the strip's two lessons (`look`, `price`), the jar labels and the plain first remarks.
**Decisions:** new runs play `GrowersCut`, a save keeps its own preset (`Presets`, `NewRunPreset` in `World.h`). `Day/BudStory.h` holds a harvest against the best one the same lamp could give; steps always add up. A mistake is named from `BudRemarkPoints` (1.5) on. No feeding in the browser yet, so a washed-out pot is told as too much water. The drawing loads after the title.
**Done (24 December, second change):** `BudUnderpriced` (`RemarkUnderpriced`, [choices](../to-review/underpriced-remark.md)) and the cut day on the sealed bag.
**Done:** `Day/BudStory`, `core/BudTalk.cpp`, `core/Lessons.cpp`, `web/bud.js`, `web/receipt.js`, `web/goals.js`, `build/bud.test.mjs`, an old save with a harvest, `interface.md`.
**Not built:** everything from slice 2 on ([the table](../browser/mobile-game.md#the-strip-in-the-growers-cut)).
**Review (Opus, 23 December):** saves clean, five findings fixed with tests.
**Next 3:** publish the page after the merge (artifact KLX8QZreUabJNdqifxfs9Z, `git lfs pull` first); ask the developer to sell one rough and one careful harvest; watch whether a first-timer follows the two lessons.
**Risks:** drying, feeding and shorter days add causes and presets: extend `EBudCause` and `Presets`, and give `KINDS` in `receipt.js` the words.
