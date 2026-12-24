Emptying the room's layout table, the suggested-names table or the play-test targets table still ended the repository
check with "All clean", although nothing in them was checked. Now the data check names the emptied file.

Found: 2026-12-23
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: b8c11a157209
Title: An emptied planning table passed every check
Page: checks-and-scripts

## What was broken

```diff
@@ check-data.py @@
  place = row.get("Place", "")
! if place != "Room" and places:
```

The check looks up where each sound plays in the room's layout table. `and places` means "only if the table had any
rows", so an emptied table skipped the lookup instead of failing it. The other two tables were read the same way: a
check that walks through every row has nothing to complain about when there are no rows.

## What fixed it

```diff
@@ check-data.py @@
+ if not any(cell == value if value else cell for cell in cells):
+     problem(table, f"{lost}. {BRING_BACK}")
```

`cells` is one column of the table, read from top to bottom. `any` answers "is at least one of these what I need?".
For an emptied table the answer is no, and `not` turns that into a reported problem that says which check had nothing
to work with. The lesson: a check that loops over rows also has to ask whether there were any.
