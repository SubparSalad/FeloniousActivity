A plant past its best got the same line on the end-of-day card as one that had just turned ripe: "The plant
looks finished. Tomorrow it's inventory." It said so every night while the buds got worse. Now it gets a line
of its own that says to cut it now.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Commit: fce2af0a5b5b
Title: An overripe plant was promised for tomorrow
Page: growing

## What was broken

```diff
@@ DayModel.cpp @@
- if (Plant.Stage == PlantSim::EStage::Ripe || Plant.Stage == PlantSim::EStage::Overripe)
  {
      return EPlantLine::PlantReady;
```

`||` means "or", so a ripe plant and an overripe one were treated as the same thing and got the same words. Those
words were written for the day a plant turns ripe, when waiting until tomorrow is fine.

## What fixed it

```diff
@@ DayModel.cpp @@
+ if (Plant.Stage == PlantSim::EStage::Overripe)
+ {
+     return EPlantLine::PlantPastBest;
```

`Ripe` keeps the old line. `Overripe` now has its own answer, `PlantPastBest`, and a new row in the dialogue
table holds what the narrator says for it.
