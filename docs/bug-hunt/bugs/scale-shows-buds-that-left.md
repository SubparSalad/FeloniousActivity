When a jar shrank to less than what was on the scale, through a burp, a day of drying or the other player's hands, the scale didn't notice. It went on saying 3.5 g, and the bag sealed lighter than that, or was filled from the next harvest. Now the scale drops to what is really left, and pressing seal on a reading that has gone makes no bag. Nothing you can play yet shrinks a jar like that.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/235
Commit: 2e4c2da816c8, ca06cf8b5637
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

`FPan` is the scale's pan, and `TrueGrams` is what sits on it. Those buds stay part of the jar's batch until the bag is sealed, so the pan should never hold more than the jar does. The pan's own grabs saw to that, but a burp, drying or the other player's hands shrank the batch without telling it. `SealBag` believed the old number, so the bag came out light, as `TakeGrams` gives no more than there is. If a new harvest had dried in the jar by then, the bag was filled from that instead.

## What fixed it

```diff
@@ CraftModel.cpp @@
+ float SettlePan(FPan& Pan, const PlantSim::FBatch& Batch)
+ {
+   const float On = … Positive(Pan.TrueGrams) …;
+   const float Have = Positive(PlantSim::WeightGrams(Batch));
+   Pan.TrueGrams = Smaller(On, Have);
+   return On - Pan.TrueGrams;
+ }
```

`SettlePan` is new: it lowers the pan to what the jar still has, with `Smaller` picking the lower of the two weights. Whatever draws the scale has to call it before showing a number.

```diff
@@ CraftModel.cpp @@
+ const float ShownBefore = ScaleReading(Pan.TrueGrams, …);
+ const float CameOff = SettlePan(Pan, Batch);
  …
+ if (CameOff > RoundingHairGrams && ScaleReading(…) < ShownBefore)
+ {
+   return false;
+ }
```

`SealBag` now notes what the scale showed, then settles the pan. `&&` means "and": if buds came off (`CameOff`) and the number dropped, `return false` leaves without making a bag, so you can see the new weight and decide. `RoundingHairGrams` is half a milligram, so a tiny rounding leftover doesn't count as buds. The automated tests play out the second player, the emptied jar and the drying jar.
