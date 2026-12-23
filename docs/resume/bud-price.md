# Resume: the price follows the bud (grow cycle slice 1a)

**Status (23 December 2026):** main merged in (through PR 257), review findings fixed, checks pass. The check of the fixes found no blockers. Rules PR open; merge once CI passes.
**Decisions:** `bPriceFollowsScore` on the preset switches the price on; `AtScore` in `DT_GradePrices` holds the points. A weak bud gets one take-it-or-leave-it offer (`EconomySim::IsFinalOffer`). Troubles count from flowering on; `CutRipeness` 1 is anywhere in the ripe window. `WetMoisture` stays 0.12 until slice 2.
**Done:** `Core/PresetRows.h`, `GrowersCut` rows, `QualityPriceScale`, `FBatch` cut ripeness and worst trouble, saves. Nothing in `Tools/prototype`.
**Open:** none.
**Next 3:** open and merge the rules PR; then the week sweep and its tuning (branch `helper/cut-sweep`: `09cc2bf5`, `1efbebff`) as a second small PR; tell the drying, feeding, day-length, words and page threads.
**Risks:** Unreal-only data loaders can't be compiled here. Feeding, drying and words threads build on this branch.
**1b needs:** play `GrowersCut`; `QualityPriceScale` and `IsFinalOffer`; `FQuality.CutRipeness`/`WorstTrouble`; a `Slice` filter in `World.h`.
