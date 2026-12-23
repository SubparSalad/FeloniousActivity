Something that reacted the moment the drying tray filled could ask the pot for the same harvest again, for a second tray, and would have got it: one plant, two full trays. A seed planted at that same moment would have been thrown away when the harvest finished. Now the pot is emptied before the tray is told, so a second cut is refused and the new seed stays. Nothing in the game reacts to a full tray like that yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/240
Commit: 8fccc029015b
Title: One plant could fill two drying trays
Page: growing

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
! if (!Batch->ReceiveHarvest(Cut, Rules))
  {
    return false;
  }

- Model = PlantSim::FPlant();
- bHasPlant = false;
  PublishLook();
```

`HarvestInto` is the pot's harvest step: it cuts the plant and hands the buds to a drying tray. The tray fills and tells whatever is listening right away, before the pot's next line runs. At that moment `bHasPlant`, the pot's note that a plant is standing in it, still said yes. So a listener could get the same harvest again with a second tray, or plant a new seed that the two `-` lines then wiped out.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+ const PlantSim::FPlant Standing = Model;
+ const FPlantLook StandingLook = Look;
+ Model = PlantSim::FPlant();
+ bHasPlant = false;
+ Look = FPlantLook();
  if (!Batch->ReceiveHarvest(Cut, Rules))
  {
+   Model = Standing;
+   bHasPlant = true;
+   Look = StandingLook;
    return false;
  }
```

Now the pot is emptied first and the tray is filled second. `Standing` and `StandingLook` are spare copies of the plant and of how it looks, kept in case the tray says no. Anything that reacts to the full tray finds an empty pot, so a second cut is refused and a new seed stays. The `!` means "not", so if the tray does not take the buds, the spares go back into the pot.
