Buds still wet from the harvest can't be bagged any more, for demo version 4, not in the game yet. Fresh off the plant they weigh about three and a half times what they do once dried, so skipping the drying line was the best deal in the game: one Rent Party harvest sold wet made $560 with half of it still left over, against $286 dried. Versions one to three play exactly as before.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/146
Commit: d698fa4192ad
Title: Selling buds still wet paid far better than drying them
Page: growing

## What was broken

```diff
@@ CraftModel.cpp @@
  bool SealBag(FPan& Pan, PlantSim::FBatch& Batch, …
  …
  const PlantSim::FQuality Quality = PlantSim::GradeBatch(Batch, PlantRules);
! const float Taken = PlantSim::TakeGrams(Batch, Pan.TrueGrams);
```

`SealBag` turns what is on the scale into a bag. It first got a report card, `Quality`, which includes a yes or no called `bReadyToSell`, meaning dry enough to sell. Then it took the grams out of the harvest without ever reading that answer. In the full demo buds come off the plant three quarters water, so a wet bag was mostly water at the price of bud.

## What fixed it

```diff
@@ CraftModel.cpp @@
  const PlantSim::FQuality Quality = PlantSim::GradeBatch(Batch, PlantRules);
+ if (!Quality.bReadyToSell)
+ {
+   return false; // still wet: buyers pay by the gram, and most of these grams are water
+ }
```

`!` means "not", so if the buds are not ready to sell, `return false` stops here, before a gram moves. Ready means at most 15% water, and version one's buds come off the plant drier than that, so it plays as before. The automated tests try to bag after every hour of drying.
