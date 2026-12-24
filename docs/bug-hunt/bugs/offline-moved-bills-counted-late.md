A bill that was moved because you were away could still be counted as late. Now a moved bill
isn't treated as late for the time you were gone.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911
Title: A moved bill could still count as late
Page: money

## What was broken

```diff
@@ AwayModel.cpp @@
- if (Bill.NextDueDay >= LeftDay)
- Bill.NextDueDay = ReturnDay + …
```

A bill keeps two numbers: the day it is next due, and `DaysLate`, how many nights it has gone unpaid. While you were away the game clock ran and `DaysLate` went up. This code moved the due day and never touched `DaysLate`. So a bill could be due in the future and still be marked late.

## What fixed it

```diff
@@ AwayModel.cpp @@
+ if (Bill.NextDueDay >= Back.LeftDay)
  …
+ Bill.DaysLate = 0;
  …
+ else
  …
+ Bill.DaysLate = std::max(Bill.DaysLate - Nights, 0);
```

A bill that wasn't late when you left has its late count set back to 0. `else` covers the other case, a bill that was already late. It keeps the lateness it had, and only the nights that ran while you were away are taken off. `std::max(…, 0)` stops the count going below zero.
