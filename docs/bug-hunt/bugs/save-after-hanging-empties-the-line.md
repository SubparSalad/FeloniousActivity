Saving right after hanging the harvest, before an hour had passed, put the branches back in the basket for good after loading. Now they stay on the line.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Commit: d58df5be5831
Title: A save right after hanging put the branches back in the basket
Page: growing

## What was broken

```diff
@@ PlantModel.cpp @@
  Batch.bOnRail = bOnRail;
  Batch.Touching = Clamp01(TouchingShare);
! return true;
```

`HangBatch` hangs a harvest up to dry. The game tells a hung harvest from one in the basket by whether it has any drying time. Just after hanging it had none, so a save made then looked like it had never been hung.

## What fixed it

```diff
@@ PlantModel.cpp @@
+ if (!(Batch.DryingHours > 0.f))
+ {
+   Batch.DryingHours = 1e-20f;
+ }
```

`1e-20f` is a number with nineteen zeros after the decimal point before the 1. It is above zero, so the save knows the harvest was hung, but far too small to change how dry the buds are.
