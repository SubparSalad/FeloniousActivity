A bag offered with a grade that isn't one of the five could end up in the save, on an order still being haggled over or in what a regular remembered. While it was there, the cash, the orders and the regulars all refused to load. Only a debug call or a slip in a Blueprint could make such a bag. It is now refused at the door.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/240
Commit: 8fccc029015b
Title: A bag with a made-up grade stopped the cash and orders loading
Page: saves-damaged

## What was broken

```diff
@@ EconomyComponent.cpp @@
  if (!HasServerAuthority() || !bRowsLoaded)
  {
      return EEconomyOfferResult::NotAtDoor;
  }
  …
! const EconomySim::EOfferResult Result = EconomySim::OfferBag(Model, Setup, OrderId, Bag, Events);
```

Every bag offered to a customer goes through this code. The `!` line hands it on to the selling rules, and nothing above it looked at the bag's grade. While a customer haggles, their order keeps the bag, and from version 3 the regular who buys a bag also remembers its grade. So a grade outside the five could go into the save. Loading refuses such a grade as damage, and with it the whole cash and orders part.

## What fixed it

```diff
@@ EconomyComponent.cpp @@
+ const int32 Grade = static_cast<int32>(Bag.Grade);
+ if (Grade < 0 || Grade >= EconomySim::GradeCount)
+ {
+     ReportProblem(TEXT("a bag was offered with a grade that isn't one of the five (Shake to Exotic), …
+     return EEconomyOfferResult::NotAtDoor;
+ }
```

`static_cast<int32>` turns the grade into a plain number so it can be checked. `GradeCount` is 5, so anything below 0 or from 5 up is refused (`||` means "or"). A message says why, and `return` leaves before the order, the customer or the save is touched.
