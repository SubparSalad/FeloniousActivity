If the bills table was changed so that rent was due more than two million days away, or rents came that far apart, the run saved, but its cash and orders could never be loaded again. A big enough gap even overflowed the day counter. Now the game refuses a first rent day or a gap longer than a year when the run starts, the same limit the data check uses.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/224
Commit: 15357f38be2d
Title: A rent day set far off made the cash and orders impossible to load
Page: saves-damaged

## What was broken

```diff
@@ EconomyModel.cpp @@
- if (Bill.IntervalDays < 1)
  {
-     Problems.push_back(Where + "IntervalDays must be 1 or more");
  }
- if (Bill.FirstDueDay < 1)
  {
-     Problems.push_back(Where + "FirstDueDay must be 1 or later");
  }
```

Before a run starts, the game checks the bills table, `DT_Bills`, which says when each bill, such as rent, is first due (`FirstDueDay`) and how many days pass between payments (`IntervalDays`). `Problems.push_back` adds a complaint to a list, and the game won't start a run while the list has anything in it. Both checks only asked that the number wasn't too small, so rent first due on day 3,000,000 passed. That day number went into the save, but loading takes any day past two million for damage, so the cash and orders could never be loaded again.

```diff
@@ EconomyModel.cpp @@
! State.NextDueDay += std::max(1, Bill.IntervalDays);
```

Each time rent is paid, this line adds the gap to the next due day. With a gap close to the biggest number the counter holds, about two billion, the sum doesn't fit, which is called overflowing.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ constexpr int MostDays = 365;
+ if (Bill.IntervalDays < 1 || Bill.IntervalDays > MostDays)
  {
+     Problems.push_back(Where + "IntervalDays must be 1 to 365");
  }
+ if (Bill.FirstDueDay < 1 || Bill.FirstDueDay > MostDays)
  {
+     Problems.push_back(Where + "FirstDueDay must be 1 to 365");
  }
```

`MostDays` is a name for 365, the limit the project's data check, `Tools/check-data.py`, already held this table to. `||` means "or", so a number is now refused if it is under 1 or over 365. A table like that is now reported before the run begins, so no run saves a rent day it can't load. The automated tests try 365, which is accepted, and 366, which is reported.
