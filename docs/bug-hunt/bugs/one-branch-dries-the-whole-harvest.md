Hanging a single branch dried the whole harvest, the branches still in the basket too. Now a harvest dries only by the share of its branches that are out of the basket.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Commit: d58df5be5831
Title: Hanging one branch dried the whole harvest
Page: growing

## What was broken

```diff
@@ Drying.cpp @@
- PlantSim::AdvanceBatchGameHour(Tray.Batch, *W.PlantRules, 1.f);
- Log(SessionSim::TrayHours(Tray.Key, 1, 1.f), Now(), 0);
```

Each game hour this moves a harvest's drying on. The `1.f` is how much of an hour's drying it gets: all of it. It never asked how many branches had left the basket.

## What fixed it

```diff
@@ Drying.cpp @@
+ const float Share = bHung ? static_cast<float>(Out) / static_cast<float>(Sprigs.size()) : 1.f;
+ PlantSim::AdvanceBatchGameHour(Tray.Batch, *W.PlantRules, Share);
+ Log(SessionSim::TrayHours(Tray.Key, 1, Share), Now(), 0);
```

`Out` counts the branches that aren't in the basket. Dividing by all the branches gives a share: one of four is 0.25, so a quarter of an hour's drying. The record written by `Log` carries the share, so a replay dries the same way.
