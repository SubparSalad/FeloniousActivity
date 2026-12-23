A front business's week could be pushed past the biggest amount a save may hold, and the save written after that was refused when it was loaded. The limit is a trillion dollars in one week, far past any real run, and a test is what found it. Now a full week takes no more money, so the next save still loads.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/169
Commit: dcad8d3ac484
Title: A full week at a front could make a save that wouldn't load
Page: saves-damaged

## What was broken

```diff
@@ LaunderingModel.cpp @@
  if (Amount <= 0)
  {
      return EResult::BadAmount;
  }
- Money.Fronts[static_cast<size_t>(Front)].ThisWeek.RealSales += Amount;
  return EResult::Done;
```

This code writes down what a front business took in during the week, and `+=` adds the new amount to that total. It only asked whether the amount was above zero, never whether the total would still fit. The save does ask that when it is loaded, and it refuses a week over the limit as damaged. So the game could add its way past the limit, save, and never load that save again. The two other places that add to a week had the same gap.

## What fixed it

```diff
@@ LaunderingModel.cpp @@
+ bool FitsInWeek(FCents Already, FCents Amount)
  {
+     return Amount <= MostInAWeek - Already;
  }
  …
+ FCents& Week = Money.Fronts[static_cast<size_t>(Front)].ThisWeek.RealSales;
+ if (!FitsInWeek(Week, Amount))
  {
+     return EResult::NoRoom;
  }
+ Week += Amount;
```

`FitsInWeek` asks whether the new amount fits in the room that is left. It takes away instead of adding, because adding a huge amount could overflow, which means going past the biggest number that kind of value can hold. `FCents&` makes `Week` the real total and not a copy of it. If the amount doesn't fit, the game answers `NoRoom` and adds nothing. The save now reads the same limit, `MostInAWeek`, so the two can't drift apart.
