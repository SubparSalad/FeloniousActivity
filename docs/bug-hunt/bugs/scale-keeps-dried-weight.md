When the jar dried out or was burped while buds sat on the scale, adding or taking a pinch worked from the old weight, so the pan could show more than there was. Now the scale catches up with the jar before every pinch.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/255
Commit: 370afc405caf
Title: A pinch on the scale counted buds the jar no longer had
Page: growing

## What was broken

```diff
@@ CraftModel.cpp @@
  float AddToPan(FPan& Pan, const PlantSim::FBatch& Batch, …
  …
! const float Added = Smaller(GrabSize(Rules, Grab, Random), GramsLeftOffPan(Batch, Pan));
  …
- float TakeFromPan(FPan& Pan, const FRules& Rules, EGrab Grab, FRandom& Random)
  …
  const float Taken = Smaller(GrabSize(Rules, Grab, Random), Positive(Pan.TrueGrams));
```

The buds on the scale's pan still belong to the jar, and drying or a burp makes the jar lighter without touching the pan. `AddToPan` asked how much of the jar was left off the pan, which is nothing once the pan shows more than the jar holds, but it left the too-heavy pan as it was. `TakeFromPan` was never even shown the jar (`Batch`), so it took its pinch off the old number.

## What fixed it

```diff
@@ CraftModel.cpp @@
  float AddToPan(FPan& Pan, const PlantSim::FBatch& Batch, …
  {
+   SettlePan(Pan, Batch);
  …
+ float TakeFromPan(FPan& Pan, const PlantSim::FBatch& Batch, const FRules& Rules, …
  {
+   SettlePan(Pan, Batch);
```

`SettlePan` lowers the pan to what the jar still holds. Adding and taking now both call it before they do anything else, and `TakeFromPan` is handed the jar so that it can. A new `ReadPan` does the same before it reads the scale. An automated test puts more on the pan than its jar holds, then adds, takes and reads.
