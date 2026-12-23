A search adds up the cash it finds in the car, the bag and your pockets. With more in two places than the counter can hold together, the sum wrapped around to less than nothing, so the search found no cash at all. Now the sum stops at a ceiling far past any player's money. These are the traffic stops of stage 3, which aren't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/239
Commit: 4c7f1200bc26
Title: Two huge piles of cash counted as no cash at all
Page: money

## What was broken

```diff
@@ RoadModel.cpp @@
  if (Held.Cash > 0)
  {
      CashIn |= PlaceBit;
-     Cash += Held.Cash;
  }

! if (FoundIn != 0 || Cash > Data.Rules.CashQuestion)
```

This is how a search counts money. `+=` adds what is in one hiding place to a running total called `Cash`, and that total only has so much room. Two enormous piles together ran past the end of it. C++ makes no promise about what comes out then, and here it was a negative number. The last line keeps the money only when something else turned up, or when the cash alone is big enough to raise questions. A negative total is never big enough, so with nothing else to find, the search came up empty.

## What fixed it

```diff
@@ RoadModel.cpp @@
+ inline constexpr FCents MostCash = 100'000'000'000'000'000; …

+ Cash = std::min(MostCash, Cash + std::min(MostCash, Held.Cash));
```

`MostCash` is a ceiling far above anything a player could own. `std::min` picks the smaller of two numbers, so each pile is cut down to the ceiling, added, and the total cut down again. With both numbers held that low, their sum always fits. An automated test puts the biggest amount the counter can hold in the bag and again in the trunk, and checks that the cash is still found.
