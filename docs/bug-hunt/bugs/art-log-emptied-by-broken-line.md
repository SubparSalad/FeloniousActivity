One broken line in the list of made art (`SourceArt/asset-log.csv`), such as a note with a comma and no quotes round it, made the icon script crash and cut the list short, and made the motion, gray box and sound scripts quietly drop the end of that note. Stopping any of them while it wrote could also leave the list empty or cut short. Now each script reads the whole list before it makes anything, names a broken line and writes nothing, and swaps in the new list in one step.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: d74f8472595d
Title: One stray comma could cut the list of made art short
Page: checks-and-scripts

## What was broken

```diff
@@ make-icons.py @@
- with LOG.open("w", newline="", encoding="utf-8") as f:
-     writer = csv.DictWriter(f, fieldnames=LOG_FIELDS, lineterminator="\n")
-     writer.writeheader()
-     writer.writerows(sorted(existing + rows, key=lambda r: r["File"]))
```

The list is a CSV file: one row per line, with commas between the cells. `open` with `"w"` means "open for writing", and it empties the file at that very moment, before any row is written back. A comma typed into a note with no quotes round it makes one cell too many, and `writerows` stopped with an error when it reached that row. Only the rows written before it were left.

```diff
@@ soundkit.py @@
- for row in merged:
-     writer.writerow({k: row.get(k, "") for k in LOG_FIELDS})
```

The sound script copied each row back one named column at a time. The words after a stray comma belonged to no column, so they were dropped without a word. The motion and gray box scripts did the same.

## What fixed it

```diff
@@ assetlog.py @@
+ if len(cells) != len(FIELDS):
+     hint = "A comma inside a cell needs double quotes round the whole cell. " …
+     sys.exit(f"  ✗ {name}:{reader.line_num}  this row has {len(cells)} cells, …
+              "Nothing was written.")
```

All these scripts now read the list through one new file, `assetlog.py`. `len` counts things and `!=` means "is not the same as". For a row with too many or too few cells, `sys.exit` now stops the script with a message that gives the line's number.

```diff
@@ assetlog.py @@
+ beside = log.with_name(f".{log.name}.writing~")
+ try:
+     beside.write_text(text, encoding="utf-8", newline="")
+     os.replace(beside, log)
```

The new list is first written to a second file next to the old one. `os.replace` then moves it into place in one step, so a script stopped at any moment leaves either the old list or the new one.

```diff
@@ make-icons.py @@
+ others = [row for row in assetlog.read_rows() if …     # stops here if the log can't be read
```

Each script also reads the list before it makes any art, so a bad row stops it with nothing half done. Here `others` holds the rows that aren't this script's own, ready to go into the new list.
