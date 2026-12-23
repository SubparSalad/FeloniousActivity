# Resume: the price follows the bud (grow cycle slice 1a)

**Status (23 December 2026):** rules PR 271 merged. The week sweep and its tuning are in a second PR; merge once its checks pass.
**Decisions:** `bPriceFollowsScore` on the preset switches the price on; `AtScore` in `DT_GradePrices` holds the points. A weak bud gets one take-it-or-leave-it offer (`EconomySim::IsFinalOffer`). Troubles count from flowering on; `CutRipeness` 1 is anywhere in the ripe window. `WetMoisture` stays 0.12 until slice 2.
**Done:** `Core/PresetRows.h`, `GrowersCut` rows, `QualityPriceScale`, `FBatch` cut ripeness and worst trouble, saves. Nothing in `Tools/prototype`.
**Open:** none.
**Next 3:** merge the sweep PR; hand the coordinator what 1b needs; resolve the thread.
**Risks:** Unreal-only data loaders can't be compiled here.
**1b needs:** play `GrowersCut`; `QualityPriceScale` and `IsFinalOffer`; `FQuality.CutRipeness`/`WorstTrouble`; a `Slice` filter in `World.h`.
