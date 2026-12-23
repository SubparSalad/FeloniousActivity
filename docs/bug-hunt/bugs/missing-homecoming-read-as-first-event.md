If the `HomeAgain` row was missing from `Data/Custody/DT_CustodyEvents.csv`, the game didn't notice. It took the first
event in the table to be the day you come home. It now refuses the table and says which row it needs. Not tried in Unreal.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: a048f8d54513
Title: A missing homecoming was taken to be the first event
Page: police

## What was broken

```diff
@@ Custody/CustodyModel.h @@
- int Calendar[CalendarCount] = { -1, -1, -1 }; // index into Events
```

This is a row of four numbered places, one for each day the game acts on by itself. Each holds which event it is, and
-1 means none. Only three values were written for four places, and C++ fills the rest with 0. 0 isn't "none": it is
the first event, so the check for a missing row found one.

## What fixed it

```diff
@@ Custody/CustodyModel.h @@
+ int Calendar[CalendarCount] = { -1, -1, -1, -1 }; // index into Events, -1 for a row that is missing
```

All four places now start at -1. The check that was already there sees the empty one and refuses the table.
