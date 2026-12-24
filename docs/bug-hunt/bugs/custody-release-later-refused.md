Putting a custody row off to a later version, with `Later` in its `Release` column, passed the data check, and the
game's custody loader then refused the tables. Now the data check reports it, in every custody table the loader reads.

Found: 2026-12-23
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: b8c11a157209
Title: The check allowed a custody release the game refuses
Page: checks-and-scripts

## What was broken

```diff
@@ check-data.py @@
  "Custody/DT_Lawyers.csv": {
-     "Release": RELEASE,
```

This line says what may be typed in the `Release` column. `RELEASE` is the list most tables use, and it includes
`Later`. The custody loader in the game uses the case file's shorter list, which has no `Later`, so the check said
yes to a word the game says no to.

## What fixed it

```diff
@@ check-data.py @@
  "Custody/DT_Lawyers.csv": {
+     "Release": ("enum", CASE_RELEASES),
```

`CASE_RELEASES` is the shorter list, and `"enum"` means "only one of these words". The same change is made for each
of the 11 custody tables the loader reads. The other three keep `Later`, because nothing refuses it there. A check in
front of a loader has to allow exactly what the loader allows.
