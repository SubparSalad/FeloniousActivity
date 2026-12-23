If something harvested the plant the moment the pot said it was ripe, in the middle of a skip of many hours, the empty pot went on growing through the rest of the skip and told of new stages for a plant that was no longer there. Now the skip ends when the pot is emptied.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/240
Commit: 8fccc029015b
Title: An empty pot went on growing after the harvest
Page: growing

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
- for (int32 Hour = 0; Hour < Hours; ++Hour)
  {

!     OnStageChanged.Broadcast(static_cast<EPlantStage>(Model.Stage));
```

This loop runs the plant forward through a skip, such as a night's sleep, and `for` repeats it once for each hour. `Broadcast` announces news, such as a new stage, and whatever is listening can act right then, for instance by harvesting the plant. The loop only counted hours and never asked whether there was still a plant. So it carried on running the emptied pot, which could announce new stages of its own.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+ // Whatever listens to the news below may harvest the plant there and then. The hours that are
+ // left then have no plant to pass over, so the skip ends instead of growing an empty pot.
+ for (int32 Hour = 0; Hour < Hours && bHasPlant; ++Hour)
```

The middle part of a `for` line is a test it has to pass before each round, and `&&` means "and". A round now needs hours left and a plant in the pot. `bHasPlant` is the pot's note that something is planted, and a harvest sets it to `false`, so the skip stops there.
