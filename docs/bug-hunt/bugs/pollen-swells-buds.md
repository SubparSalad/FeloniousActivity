The hour pollen reached a flowering plant, its buds swelled by half on the spot, though pollen is meant to leave them lighter. Very young buds also looked fuller to gray mold than they were. Now the buds keep their size and only fill out more slowly from then on, for demo version 4, which is not in the game yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/154
Commit: d81f2014a9d4
Title: Pollen made a plant's buds swell by half on the spot
Page: growing

## What was broken

```diff
@@ StrainGenetics.cpp @@
  else if (Genes.bSeeded)
  {
    …
-   Out.MaxDryYieldGrams *= 1.f - Clamp01(Rules.SeededYieldLoss);
@@ PlantModel.cpp @@
! Look.BudFill = … ? Plant.BudGrams / Strain.MaxDryYieldGrams : 0.f;
```

`MaxDryYieldGrams` is the plant's full yield: about how much dry bud it has by the time it ripens, after perfect care. For a pollinated plant (`bSeeded`) the demo's numbers shrank it by 35%, the part that goes into seeds. But `BudFill`, how full the buds look, is the grams on the plant now divided by that same number. Dividing by a smaller number gives a bigger answer, so the buds jumped by half without gaining a gram. The rules for gray mold measure buds the same way and read the bigger number too, though that only mattered for buds under a tenth full.

## What fixed it

```diff
@@ StrainGenetics.cpp @@
+ Out.BudGrowthShare = 1.f - Clamp01(Rules.SeededYieldLoss);
@@ PlantModel.h @@
+ float BudGrowthShare = 1.f; // share of the bud growth that ends up as buds; …
@@ PlantModel.cpp @@
+ Plant.BudGrams += Strain.MaxDryYieldGrams * Strain.BudGrowthShare * …
```

The full yield now stays as it was, and a new number, `BudGrowthShare`, says how much of the new growth turns into bud. It starts at 1, meaning all of it, and drops to 0.65 for a pollinated plant in the demo. The `+=` adds each hour's growth to the buds, now multiplied by that share. The automated tests check that the buds look the same right before and right after pollen arrives, and stay smaller than on a plant with no seeds.
