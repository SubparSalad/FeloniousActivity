If something that reacts to the plant's news put a different lamp over the pot in the middle of a skip of many hours, the plant went on growing under the old one until the skip was over. Moving the lamp or switching it off did count. Now the pot looks at its lamp every hour, so a long skip comes out the same as that many single hours.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/240
Commit: 8fccc029015b
Title: A lamp swapped during a long skip wasn't noticed
Page: growing

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
- const PlantSim::FLamp ModelLamp{ Lamp.LightOutput, Lamp.BestDistanceCm, Lamp.BurnDistanceCm };
- for (int32 Hour = 0; Hour < Hours; ++Hour)
```

Before running the hours, the pot copied its lamp's strength and distances into `ModelLamp`. That line sits above the `for` line. `for` repeats only the block of code under it, once for each hour, so the copy was made once and every hour of the skip used it. When something swapped the lamp partway, the real `Lamp` changed and the copy didn't. The lamp's height and on switch were read fresh each hour, which is why moving or switching it still counted.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+ for (int32 Hour = 0; Hour < Hours && bHasPlant; ++Hour)
  {
+     // The lamp is looked at again every hour, because a listener may have changed it in the hour
+     // before. A skip of many hours then comes out as that many single hours would.
+     const PlantSim::FLamp ModelLamp{ Lamp.LightOutput, Lamp.BestDistanceCm, Lamp.BurnDistanceCm };
```

The copy moved inside the loop, under the `for` line, so a new one is made at the start of every hour. A lamp swapped during one hour is used from the next. The `bHasPlant` in the first line is the fix for a different bug, a pot that kept growing after its harvest.
