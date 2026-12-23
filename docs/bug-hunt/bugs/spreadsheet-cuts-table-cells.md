A table opened in LibreOffice Calc with **Semicolon** ticked came back with cells cut in two at their semicolons, and the data check said to delete a comma in the first line, which fixes nothing. Nine tables could be hit. Now the check says a spreadsheet cut the cells, names the first row it happened in and says how to bring the table back, and the guide on changing numbers spells out the clicks for opening and saving a table.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/228
Commit: 61ad02c9a3b0
Title: A spreadsheet cut cells in two and the check blamed a comma
Page: checks-and-scripts

## What was broken

```diff
@@ check-data.py @@
  for index, cell in enumerate(rest):
      …
!     elif not cell.text.strip():
!         wrong(cell, "there is a comma too many between the column names. Delete the comma in front of this.")
```

This part of the data check reads a table's first line, the column names. When a spreadsheet cuts a cell in two, that row gets longer, and the file is saved with empty names on the end of the first line to match. The check saw an empty name and blamed a comma. Following that advice still left the cell in two pieces.

```diff
@@ changing-numbers.md @@
- - **VS Code is the safest place to edit.** … If you use one, pick **Keep Current Format** when it asks, …
```

The guide said what to pick when saving. It said nothing about the window that comes up when the file is opened, which is where the cells get cut.

## What fixed it

```diff
@@ check-data.py @@
+ named = max((index + 1 for index, cell in enumerate(header) if cell.text.strip()), default=0)
+ if named == len(header) or any(len(line.cells) != len(header) for line in lines):
+     return []
+ return [line.cells[0].text for line in lines if any(cell.text.strip() for cell in line.cells[named:])]
```

The check now looks for what a spreadsheet leaves behind, and `named` is where the last real column name is. If the first line ends in empty names, every line is the same length and some rows have text under those empty names, it hands back the names of those rows. The message then says what happened, and the advice about a comma is left out.

```diff
@@ changing-numbers.md @@
+ 2. … Under **Separator Options**, leave **Detected (,)** picked. … tick **Comma** and untick **Tab** and **Semicolon**. …
```

The guide now goes through the opening window step by step, including what to tick in an older LibreOffice.
