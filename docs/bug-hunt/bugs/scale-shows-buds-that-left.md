Buds left on the scale stayed there in numbers while their jar shrank: a burp, a day of drying, or the other player's hands in the same jar. The scale went on saying 3.5 g, and the bag sealed lighter than that, or was filled from the next harvest. Now the scale drops to what is really left, and pressing seal on a reading that has gone makes no bag.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/235
Commit: 2e4c2da816c8
Title: The scale showed buds that had already left the jar
Page: growing

## What was broken

```diff
@@ CraftModel.h @@
  struct FPan
  {
!   float TrueGrams = 0.f;
  };
@@ CraftModel.cpp @@
  bool SealBag(FPan& Pan, PlantSim::FBatch& Batch, …
  …
! if (!(Pan.TrueGrams > 0.f))
  …
! const float Taken = PlantSim::TakeGrams(Batch, Pan.TrueGrams);
```

`FPan` is the scale's pan, and `TrueGrams` is what sits on it. Those buds stay part of the jar's batch until the bag is sealed, so the pan has to keep in step with the jar. The pan's own grabs did, but a burp, drying or the other player's hands shrank the batch without telling it. `SealBag` believed the old number, and since `TakeGrams` gives no more than there is, the bag came out light or was filled from the next harvest.

## What fixed it

```diff
@@ CraftModel.cpp @@
+ float SettlePan(FPan& Pan, const PlantSim::FBatch& Batch)
+ {
+   const float On = Positive(Pan.TrueGrams);
+   const float Have = Positive(PlantSim::WeightGrams(Batch));
+   Pan.TrueGrams = Smaller(On, Have);
+   return On - Pan.TrueGrams;
+ }
```

`SettlePan` is new: it lowers the pan to what the jar still has, with `Smaller` picking the lower of the two weights. Whatever draws the scale has to call it before showing a number.

```diff
@@ CraftModel.cpp @@
+ const float ShownBefore = ScaleReading(Pan.TrueGrams, ScaleStepGrams, ScaleDriftGrams);
+ SettlePan(Pan, Batch);
  …
+ if (ShownBefore - ScaleReading(Pan.TrueGrams, …) > ReadingNoiseGrams)
+ {
+   return false;
+ }
```

`SealBag` now settles the pan first and compares what the scale showed before with what it shows now. If the number dropped, `return false` leaves without making a bag, so you can see the new weight and decide. `ReadingNoiseGrams` is half a milligram, so a tiny rounding leftover doesn't count as a drop. The automated tests play out the second player, the emptied jar and the drying jar.
