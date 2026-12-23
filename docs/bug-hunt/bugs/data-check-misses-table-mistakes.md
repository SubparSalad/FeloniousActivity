The data check, which looks through the game's tables for mistakes, passed about 20 kinds that the game itself would refuse, such as an emptied table, a missing rules row or an invisible letter in a name. It even passed with the whole `Data` folder gone. Now it catches them and says what to put right.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/155
Commit: b419e1122de9
Title: The data check passed tables the game would refuse
Page: checks-and-scripts

## What was broken

```diff
@@ check-data.py @@
  if not DATA.is_dir():
-     print("No Data/ folder, nothing to check.")
-     return 0
```

A script ends by handing back a number. 0 means "all good" and anything else means "something is wrong". With every table gone, the check said there was nothing to check and handed back 0, so whatever had run it thought all was well.

```diff
@@ check-data.py @@
- NUMBER = re.compile(r"^-?\d+(\.\d+)?$")
- WHOLE = re.compile(r"^-?\d+$")
```

These are patterns that say what a number looks like. `\d` stands for "a digit", and Python counts the digits of other alphabets too. The game only reads 0 to 9, so a number made of other digits passed the check and could not be read by the game.

```diff
@@ check-data.py @@
      table.rows[name] = dict(zip(header, (cell.text for cell in line.cells)))
      table.places[name] = {**dict(zip(header, line.cells)), "": start}
! return table
```

This is the end of the code that reads one table, row by row. A table with its column names and no rows gave it nothing to do, and the empty table was handed back as if all was fine.

## What fixed it

```diff
@@ check-data.py @@
  if not DATA.is_dir():
+     print(f"  ✗ The Data folder is missing, with every table in it. {BRING_BACK}")
+     return 1
```

A missing folder is now a failure, because `return 1` means "something is wrong".

```diff
@@ check-data.py @@
+ NUMBER = re.compile(r"^-?\d+(\.\d+)?$", re.ASCII)     # Unreal reads 0 to 9 …
+ WHOLE = re.compile(r"^-?\d+$", re.ASCII)
```

`re.ASCII` narrows `\d` down to the plain 0 to 9.

```diff
@@ check-data.py @@
+ if not lines[1:]:
+     table.unread = True     # everything that points at it would seem wrong too
+     wrong(top, f"has its column names and no rows, so the game would find nothing in it. …
```

`lines[1:]` is every line after the first, which holds the column names. With none left, the check now says so. The same change adds checks for missing rows that the game looks up by name, for invisible or garbled letters, and for numbers that don't agree with each other, such as a crew that could end up more than 100 percent careful.
