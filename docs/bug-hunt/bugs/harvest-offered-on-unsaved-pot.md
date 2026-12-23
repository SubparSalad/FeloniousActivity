A pot that has stopped saving (its saved plant couldn't be loaded, or a number in it got too big for a save) refused to be harvested, but Can Harvest still said yes, so a prompt built on it offered a cut that did nothing. The tray did the same: it showed its grams and gave none. Now Can Harvest says no for such a pot, on a guest's PC too, and the tray has Can Take Product to ask before offering its buds.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Commit: c3379042789d
Title: A pot that had stopped saving still offered its harvest
Page: saves-damaged

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
  bool UPlantGrowthComponent::CanHarvest() const
  {
-     if (!Look.bHasPlant)
      {
          return false;
      }
```

The words over a plant ask `CanHarvest` whether to offer a cut. `!` means "not", so this says no when there is no plant, and goes on to look for buds when there is one. Cutting asks one more question: is this pot still being saved? If it isn't, the cut is refused, or one plant could give two crops, one now and one from the save. `CanHarvest` never asked that. So the game offered the harvest, you pressed the key, and nothing happened.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+     // A pot that isn't being saved refuses the cut (Harvest Into says why), so don't offer one.
+     if (!Look.bHasPlant || Look.bNotBeingSaved)
      {
          return false;
      }
```

`||` means "or": no plant, or a pot that isn't being saved, and the answer is no.

```diff
@@ PlantGrowthComponent.cpp @@
+ void UPlantGrowthComponent::StopSaving()
+ {
+     // Only the server knows this, so it is sent with the look: a guest's PC has to know it too.
+     bKeepSaveUntouched = true;
+     Look.bNotBeingSaved = true;
```

`Look` is what every player's PC is told about the plant, such as its height and its buds. Saving happens on the host's PC only, so a guest's PC had no way to know that it had stopped. Now the look says so too. The tray had the same fault and got the same cure.
