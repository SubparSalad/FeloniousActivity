The `BondReady` phone call in `Data/Custody/DT_PhoneCalls.csv` could take more than 100 percent off the bail and pass
every repository check, and the game then refused to load the custody tables. The data check now names the row.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: 1311a338ea57
Title: A bondsman could take more than the whole bail off
Page: checks-and-scripts

## What was broken

```diff
@@ Tools/check-data.py @@
! def check_custody(rows_of):
```

This function checks the tables for life after an arrest. The amount on a phone call means different things for
different calls, so its column allowed large numbers. For `BondReady` it is a percentage, and nothing held it to 100.

## What fixed it

```diff
@@ Tools/check-data.py @@
+ def check_bond_discount(calls):
  …
+         if row.get("Effect") == "BondReady" and (num(row, "EffectAmount") or 0) > 100:
```

`row.get("Effect")` reads what the call does. `and` means both halves must be true: it is the bondsman's call, and the
number is over 100. `or 0` stands in zero when the cell is empty.
