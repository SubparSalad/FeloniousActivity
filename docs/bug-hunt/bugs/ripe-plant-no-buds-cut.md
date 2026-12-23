A plant too tough to die in the dark could ripen with no buds on it and still be cut, for a batch that weighed nothing. The game's strains, exactly as their table lists them, die in the dark before they ripen. From demo version 4, where each seed grows a little differently, a few of their plants could have been that tough. Now a plant with no buds can't be cut, ripe or not, and the cut prompt follows the same rule.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/223
Commit: 4d64a9031d65, 58a3cae9cf93
Title: A ripe plant with no buds could be cut for an empty batch
Page: growing

## What was broken

```diff
@@ PlantModel.cpp @@
  bool CanHarvest(const FPlant& Plant)
  {
-   return (Plant.Stage == EStage::Flowering && Plant.BudGrams > 0.f)
-     || Plant.Stage == EStage::Ripe
-     || Plant.Stage == EStage::Overripe;
  }
@@ PlantGrowthComponent.cpp @@
- return (Look.Stage == EPlantStage::Flowering && Look.BudFill > 0.f)
-   || Look.Stage == EPlantStage::Ripe
-   || Look.Stage == EPlantStage::Overripe;
```

`CanHarvest` answers yes or no to whether a plant can be cut. `&&` means "and" and `||` means "or", so only a flowering plant was asked whether it had any bud, while a ripe or overripe one was always a yes. A plant in the dark grows no buds, and a tough enough one still lives long enough to ripen. The last three lines are the cut prompt, which had the same gap.

## What fixed it

```diff
@@ PlantModel.cpp @@
+ // Ripe counts too: a plant kept in the dark can ripen with no buds on it.
+ return IsFloweringStage(Plant.Stage) && Plant.BudGrams > 0.f;
@@ PlantGrowthComponent.cpp @@
+ return Look.BudFill > 0.f
+   && (Look.Stage == EPlantStage::Flowering || … || Look.Stage == EPlantStage::Overripe);
```

`IsFloweringStage` is yes for a flowering, ripe or overripe plant, so all three now need bud on them. The prompt asks the same of `BudFill`, which is how full the buds look. The automated tests now ripen a tough plant in the dark and check that it can't be cut.
