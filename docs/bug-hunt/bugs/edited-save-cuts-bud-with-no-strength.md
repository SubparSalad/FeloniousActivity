A save edited by hand with impossible totals for the flowering weeks cut a harvest whose strength was not a number,
so the bag had no real grade. The averages are now held between nothing and full before they are used.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Commit: 2521b6e4630c
Title: An edited save could cut bud with no strength number
Page: saves-damaged

## What was broken

```diff
@@ PlantModel.cpp @@
- const float AverageStress = bHasStats ? Plant.FlowerStressSum / Plant.FlowerStatHours : Plant.Stress;
- const float AverageLight = bHasStats ? Plant.FlowerLightSum / Plant.FlowerStatHours : Plant.LastDailyLight;
```

While a plant flowers, the game adds up how stressed it was and how much light it got, hour by hour. At the cut it
divides each total by the hours to get an average between 0 and 1. A file could hold totals so wrong that the
division gave "infinity", and the strength sum after it then had no answer.

## What fixed it

```diff
@@ PlantModel.cpp @@
+ const float AverageStress = bHasStats ? Clamp01(Plant.FlowerStressSum / Plant.FlowerStatHours) : Plant.Stress;
+ const float AverageLight = bHasStats ? Clamp01(Plant.FlowerLightSum / Plant.FlowerStatHours) : Plant.LastDailyLight;
```

`Clamp01` squeezes each average into the range 0 to 1, which is where every real average already is.
