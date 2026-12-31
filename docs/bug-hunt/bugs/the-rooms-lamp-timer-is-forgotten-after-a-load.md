The PC room's lamp timer lived only while the game was open. Pots are not saved yet, so nobody could meet this,
but once they are, a Maui Wowie loaded from a save would have had no timer, and left on, its lamp would have made
it seed itself. Now the timer counts from sowing by the plant's own age, which the save keeps, and a loaded pot
gets back its soil, its lamp's height and its switch.

Found: 2026-12-30
Fixed: 2026-12-30
Where: saves
Commit: 74632056b37f
Title: A loaded plant would have had no lamp timer
Page: saves-lost

## What was broken

```diff
@@ PottedPlant.cpp @@
- bOnTimer = false;
- bOnTimer = Strain && Strain->FloweringType == EPlantFloweringType::Photoperiod;
```

`bOnTimer` said whether this pot's lamp ran on a timer. It was set only at the moment of sowing and written
nowhere, so a game that was closed and opened again started with it off.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+ return bHasPlant && ModelRules.BiologySpeed > 0.f ? FMath::RoundToInt32(Model.AgeHours / ModelRules.BiologySpeed) : 0;
@@ PottedPlant.cpp @@
+ PickUpWhereItWas();
```

Nothing new has to be saved. The first line works out how many game hours the plant has lived from its age, which
the save already holds, and the timer counts those. The second runs when the level opens and puts back what the
player sees.
