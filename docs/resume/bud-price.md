# Resume: the price follows the bud (grow cycle slice 1a)

**Status (23 December 2026):** price rule, preset and harvest memory built and pushed; all sim tests pass. Sweep, tests and review running as helpers.
**Decisions:** `bPriceFollowsScore` on the preset switches the price on; `AtScore` in `DT_GradePrices` holds the points. A weak bud gets one take-it-or-leave-it offer (`EconomySim::IsFinalOffer`). `WetMoisture` stays 0.12 until slice 2.
**Done:** `Core/PresetRows.h`, `GrowersCut` rows, `QualityPriceScale`, `FBatch` cut ripeness and worst trouble, saves. Nothing in `Tools/prototype`.
**Open:** none.
**Next 3:** bring in the helpers' sweep, tests and review; tune to the design's targets; open the PR and merge.
**Risks:** Unreal-only data loaders can't be compiled here. Feeding, drying and words threads build on this branch.
**1b needs:** play `GrowersCut`; `QualityPriceScale` and `IsFinalOffer`; `FQuality.CutRipeness`/`WorstTrouble`; a `Slice` filter in `World.h`.
