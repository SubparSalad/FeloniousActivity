When a saved plant couldn't be loaded, because its strain had been renamed in the table, the pot showed a stand-in seed and kept the real plant in the save. The stand-in could be grown and harvested, and its buds were saved. Once the table was put right, one plant had given two crops. Now a pot that isn't being saved refuses a harvest and says why.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/240
Commit: 8fccc029015b
Title: A stand-in plant could be harvested for a second crop
Page: saves-lost

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
      if (!LoadRows())
      {
          bKeepSaveUntouched = true;
  …
! if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant || Batch == nullptr || Batch->HasProduct())
  {
      return false;
  }
```

When the saved strain isn't in the table, the pot sets `bKeepSaveUntouched`, a yes or no note that means "leave the saved plant alone", and a new seed shows in its place. The other lines are from `HarvestInto`, which cuts the plant, and they list its reasons to refuse (`||` means "or", `!` in front of a name means "not"). That note wasn't one of them. So the stand-in could be cut into the tray, which saved its buds, while the save kept the real plant.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+ if (bKeepSaveUntouched)
+ {

+     ReportProblem(TEXT("this pot isn't being saved … so its plant can't be harvested: …"));
+     return false;
+ }
```

Now `HarvestInto` also looks at the note before it cuts. `ReportProblem` shows a message in red that says why, and `return false` leaves with a "no" before anything is cut.
