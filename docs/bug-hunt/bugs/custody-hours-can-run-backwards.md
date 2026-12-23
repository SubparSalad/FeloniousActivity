A bail condition in `Data/Custody/DT_Conditions.csv` could start at or after the hour it ends and pass every
repository check, and the game then wouldn't load the custody tables. The data check now names the row.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: 1311a338ea57
Title: Bail hours could run backwards and pass the data check
Page: checks-and-scripts

## What was broken

```diff
@@ Tools/check-data.py @@
! def check_custody(rows_of):
```

This function holds the data check's rules for what happens after an arrest. It never compared the two hours of the
phone calls or the deputy's visits. Each hour was fine on its own, so a row that ended before it started went through,
and only the game's own loader refused it.

## What fixed it

```diff
@@ Tools/check-data.py @@
+ def check_condition_hours(conditions):
+     for name in ("BondCalls", "DeputyVisits"):
  …
+         if None not in (start, end) and not start < end:
```

`for` runs the lines below it once for each of the two names. `start < end` is true when the first hour is earlier,
and `not` turns that around, so the message appears exactly when it isn't. `None` means a cell that couldn't be
read, which another rule already reports.
