A harvest made while the level was still starting, before the drying tray had read its save, was taken anyway. A moment later the tray read its save and could put what was there back over the new buds, while the pot had already been saved as empty. Now a tray that saves refuses a harvest until it has started, and the plant stays in its pot. This is in the Unreal code, which hasn't been built yet, so no player met it.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/240
Commit: 8fccc029015b
Title: A harvest made as the level started could be wiped away
Page: saves-lost

## What was broken

```diff
@@ ProductBatchComponent.cpp @@
! if (!HasServerAuthority() || bHasBatch)
  …
  Model = Saved.Batch;
  bHasBatch = Saved.bHasBatch;
```

The things in a level start one by one, in no fixed order, and each gets its `BeginPlay` when its turn comes. The first line is the tray deciding whether to take a harvest. A tray that hasn't started yet looks empty, so it said yes. Then its `BeginPlay` read the save, and the last two lines put the saved contents in place of whatever it held, even when what was saved was an empty tray.

## What fixed it

```diff
@@ ProductBatchComponent.cpp @@
+ if (bSaveAndLoad && !HasBegunPlay())
+ {
+   ReportProblem(TEXT("a harvest came while this tray wasn't in play …"));
+   return false;
+ }
```

`HasBegunPlay` is Unreal's answer to "has this thing started yet?", and `!` means "not". A tray with `Save And Load` ticked now says no until it has. The pot hears `false` and keeps its plant, and a red message explains why.
