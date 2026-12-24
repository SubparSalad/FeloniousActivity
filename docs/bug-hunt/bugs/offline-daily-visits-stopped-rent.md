Dropping in once a day stopped your rent from ever coming due, because less than a full day
away counted as no days of rent. Now rent keeps coming while you make short visits.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: b8c18cdaf803
Title: Visiting once a day stopped the rent
Page: money

## What was broken

```diff
@@ AwayModel.cpp @@
- Back.BillDays = static_cast<int>(Absence.Business / SecondsPerDay);
  …
- Bill.NextDueDay = ReturnDay + std::max(… - LeftDay - BillDays, 0);
```

`BillDays` was how many days of rent ran while you were gone, and a function called `PushBills` moved your rent later for the rest. Dividing whole numbers throws away the remainder, so 23 hours divided by a day is 0. Each daily visit then moved the rent along as if no time had passed, so its due day never arrived.

## What fixed it

```diff
@@ AwayModel.cpp @@
+ const std::int64_t Behind = ServerMinute - Economy.Minute;
  …
+ const int Days = … Behind / EconomySim::MinutesPerDay, MaxDay)) : 0;
+ Economy.Minute += Days * EconomySim::MinutesPerDay;
  …
+ Bill.NextDueDay = … Bill.NextDueDay) + Days, MaxDay));
  …
+ if (Economy.Minute < ServerMinute)
  …
+ EconomySim::AdvanceTo(Economy, …, ServerMinute, OutEvents);
```

`PushBills` is gone. When you join, `BringEconomyBack` compares the crew's game clock with the server's, and `Behind` is the minutes between them. The whole days in it are skipped, and every bill's due day moves by the same number, so those days cost nothing. This division throws away the remainder too, but now the rest of the day isn't lost: `AdvanceTo` plays the crew's world through it, midnight and all. The hours your crew's world ran while you were gone are never taken back, so the due day gets nearer even if you drop in every day.
