Plant food or a drying speed in the trillions left the plant or the buds with a number that loading refuses, and the game wrote it down anyway: the pot or the tray was lost at the next start. Now the pot and the tray read their part of the save back before they write it. If it wouldn't load, they keep the last save, say so in red, and hand nothing on until Play is pressed again.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/240
Commit: 8fccc029015b
Title: The game saved numbers too big for it to load again
Page: saves-damaged

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
- Save->WriteSection(SaveSim::Section::Plant, GetSaveKey(), SaveSim::WritePlant(Pot), SaveRun);
@@ ProductBatchComponent.cpp @@
- Save->WriteSection(SaveSim::Section::Batch, GetSaveKey(), SaveSim::WriteBatch(Container), SaveRun);
```

`WriteSection` puts one part of the game into the save, here the pot or the drying tray. Each handed its numbers straight over without asking whether they could be read back. Loading does ask, and refuses any number past its limit, which is a trillion for numbers like these. So the huge numbers left by too much plant food or a huge drying speed were saved happily and turned down at the next start.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+ SaveSim::FSection Section = SaveSim::WritePlant(Pot);
  …
+ if (!SaveSim::ReadPlant(Section, ReadBack, Problem))
+ {
+     bKeepSaveUntouched = true;
+     …
+     return;
+ }
+ Save->WriteSection(SaveSim::Section::Plant, GetSaveKey(), MoveTemp(Section), SaveRun);
```

The pot now packs its numbers into a `Section` and reads it straight back with `ReadPlant`, the same function loading uses. If that fails, a red message appears and `return` leaves before anything is written, so the save keeps what it held. `bKeepSaveUntouched` is a yes-or-no note that means "leave this one's save alone", and the tray does the same with `ReadBatch`.

```diff
@@ PlantGrowthComponent.cpp @@
+ if (bKeepSaveUntouched)
+ {
+     …
+     return false;
+ }
@@ ProductBatchComponent.cpp @@
+ if (bKeepSaveUntouched)
+ {
+     …
+     return 0.f;
+ }
```

While that note is up, the pot can't be harvested and nothing can be taken from the tray. Without this, the save would still hold the plant or the buds you had taken, and the next load would give them to you a second time.
