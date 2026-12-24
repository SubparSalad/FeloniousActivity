A bill that was moved because you were away could still be counted as late. Now a bill that
wasn't late when you left isn't late when you get back.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: b8c18cdaf803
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
+ std::vector<bool> bWaited(Economy.Bills.size(), false);
  …
+ bWaited[Index] = … || Economy.Bills[Index].NextDueDay >= Back.LeftDay;
  …
+ if (bWaited[Index])
  …
+ Economy.Bills[Index].DaysLate = 0; // due the day you're back, and not late
```

The function that moves bills is now `BringEconomyBack`. Before anything moves, it writes down which bills weren't late when you left. `std::vector<bool>` is a list of yes-or-no answers, one for each bill. `>=` means "is at least", so a bill due on the day you left or later gets a yes. Once the crew's clock has caught up, every bill with a yes has its late count set back to 0.

A bill that was already late when you left gets a no, and the nights that ran while you were away count against it. The first fix took those nights off again. A later review changed that rule, so that leaving can't be a way to never pay.
