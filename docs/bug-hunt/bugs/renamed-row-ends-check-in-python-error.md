Renaming a row that the repository's scripts look up by name, such as `PayInFull`, `PublicDefender` or `KeepYourSide`,
got past the data check, and a later check then stopped with a Python error or said only that something couldn't be read.
The data check now says which table needs which row. A sweep renamed every row of every table to find them all.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: 1311a338ea57, a048f8d54513
Title: Renaming a row broke a later check without saying which row
Page: checks-and-scripts

## What was broken

```diff
@@ Tools/check-data.py @@
! LOOKED_UP = {
!     "Deputy/DT_DeputyRules.csv": {"TestHour": "the one-hour deputy test plays by it"},
```

`LOOKED_UP` is the data check's list of rows that code finds by their name. A name in quotes in a script is a promise
that the table has that row. Many such rows weren't on the list, so nothing noticed when one was renamed, and the
script that wanted it was the first to find out.

## What fixed it

```diff
@@ Tools/check-data.py @@
+ "Custody/DT_Lawyers.csv": {"PublicDefender": "it's the lawyer everybody gets", "Retained": "it's the lawyer you pay for"},
+ "Rivals/DT_RivalDeals.csv": {"KeepYourSide": "the rival crews and their story play by it"},
```

Each entry is a table, the row it needs, and why. These are two of them. If a listed row is missing, the data check
says so before any other script runs, and the scripts that play with those numbers wait.
