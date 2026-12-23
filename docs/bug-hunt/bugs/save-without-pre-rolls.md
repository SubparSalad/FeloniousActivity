When pre-rolls were added, saves started carrying zeros for them, version one's too, though it has no pre-rolls. Nothing was lost, but a later feature is meant to leave version one's save exactly as it was, so this was put right before the pre-rolls change was merged. Now pre-rolls are only written down when there are some.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/140
Commit: 6f16afbb80a0
Title: Version one's save picked up zeros for pre-rolls
Page: saves-lost

## What was broken

```diff
@@ EconomySaveSections.cpp @@
! Object.WriteInt32(LedgerField::PreRollsSold, Ledger.PreRollsSold);

! Object.WriteInt32(OrderField::PreRolls, Order.PreRolls);
```

These lines write down how many pre-rolls were sold, in each day's tally and on each order. `WriteInt32` adds a whole number to the save, and these did it every time, even when the number was 0. Version one has no pre-rolls, so its save grew entries that said nothing.

## What fixed it

```diff
@@ EconomySaveSections.cpp @@
+ if (Ledger.PreRollsSold != 0) // …
+ {
+     Object.WriteInt32(LedgerField::PreRollsSold, Ledger.PreRollsSold);
+ }

+ if (Order.PreRolls != 0) // the same way
+ {
+     Object.WriteInt32(OrderField::PreRolls, Order.PreRolls);
+ }
```

`if` runs the lines between `{` and `}` only when its test is true, and `!=` means "is not". Now the number is written only when there is one to write. Loading a save without it leaves the number at 0, so nothing is lost.
