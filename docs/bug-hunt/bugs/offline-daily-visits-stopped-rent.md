Dropping in once a day stopped your rent from ever coming due, because less than a full day
away counted as no days of rent. Now rent keeps coming while you make short visits.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911
Title: Visiting once a day stopped the rent
Page: money

## What was broken

```diff
@@ AwayModel.cpp @@
- Back.BillDays = static_cast<int>(Absence.Business / SecondsPerDay);
  …
- Bill.NextDueDay = ReturnDay + std::max(… - LeftDay - BillDays, 0);
```

`BillDays` was how many days of rent ran while you were gone, and `PushBills` moved your rent later for the rest. Dividing whole numbers throws away the remainder, so 23 hours divided by a day is 0. Each daily visit then moved the rent along as if no time had passed, so its due day never arrived.

## What fixed it

```diff
@@ AwayModel.cpp @@
+ const int Least = std::max(Back.BusinessHours, 0) / 24;
+ const int Nights = std::clamp(… - Back.LeftDay, Least, Least + 1);
+ const int RanTo = Back.LeftDay + Nights;
  …
+ Bill.NextDueDay = std::max(…, ServerDay + std::max(… - RanTo, 0));
```

`BillDays` is gone. `PushBills` now looks at the crew's own game clock, `Economy.Minute`, and counts how many nights it passed while nobody was on. A 23 hour absence can cross a midnight, and that night now counts. `std::clamp` keeps the count between the smallest and biggest number of nights those hours could hold.
