A pour, plant food or lamp setting that wasn't a real number ("not a number" or infinity, from a bug or a modified game) could break the plant for the rest of the run and stop its pot from loading. Now the game refuses it and leaves the plant as it was. Odd trim scores and drying speeds are caught too.

Found: 2026-12-21
Fixed: 2026-12-21
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/40
Commit: 5224d3cdf8aa
Title: One impossible number could ruin the plant and its save
Page: growing

## What was broken

```diff
@@ PlantModel.cpp @@
  float AtLeast(float Value, float Floor)
  {
!     return Value < Floor ? Floor : Value;
  }

!     const float Poured = AtLeast(PotShare, 0.f);
      float NewWater = Plant.Water + Poured;
```

`AtLeast` stops a number going below a floor: if `Value` is under `Floor` it gives back `Floor`, and otherwise `Value`. That made a pour below zero count as nothing. But "not a number" isn't smaller than anything, so the test was false and it went straight through into the pot's water. Every sum with it comes out "not a number" too, so the water was broken for good, and a save holding it wouldn't load.

## What fixed it

```diff
@@ PlantModel.cpp @@
+ bool IsReal(float Value)
+ {
+     return std::isfinite(Value);
+ }

+ if (!IsReal(PotShare))
+ {
+     return;
+ }
@@ PlantGrowthComponent.cpp @@
+ if (!FMath::IsFinite(PotShare))
+ {
+     // The model refuses it too; this says where it came from.
+     ReportProblem(TEXT("Add Water was given a pour that isn't a real number, …"));
```

`std::isfinite` is true for a real number and false for "not a number" and infinity, and `!` means "not". The pot now turns a bad pour away with a message on screen, and the plant rules underneath refuse it too. `return` leaves at once, so the water is never touched. Plant food, lamp numbers, trim scores and drying speed got the same kind of check, and the automated tests throw all three kinds of impossible number at the rules.
