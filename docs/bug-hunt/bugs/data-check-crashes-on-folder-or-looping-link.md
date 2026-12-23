If a data table's place was taken by a folder, or by a link that points to itself, the data check ended in a Python
error. It now says which file it is, that it is not a table, and how to bring it back.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: 1311a338ea57
Title: A folder where a table belongs stopped the data check with a Python error
Page: checks-and-scripts

## What was broken

```diff
@@ Tools/check-data.py @@
! if relative not in on_disk:
!     problem(where, f"is missing. {BRING_BACK}")
! elif relative not in TABLES:
```

The data check makes a list of everything under `Data/` that ends in `.csv`, then reads each one. It only asked
whether a name was on the list, and a folder can have that name too. Reading a folder as if it were a file makes
Python stop with its own long error, which doesn't say what to do.

## What fixed it

```diff
@@ Tools/check-data.py @@
+ elif relative in TABLES and not on_disk[relative].is_file():
+     problem(where, f"is a folder or a broken link, not a table. Delete it, then bring the table back. {BRING_BACK}")
```

`is_file()` asks "is this really a file?". It answers no for a folder, and for a link that leads nowhere or back to
itself. The check then adds one plain message to its list and goes on to the next table.
