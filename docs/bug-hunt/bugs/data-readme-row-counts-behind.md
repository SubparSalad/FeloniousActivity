The list of data tables gave row counts that were a row or more behind for six tables, such as 3 soundscape rows for version six where there are 4. The numbers are right again. For tables that mark each row with a demo version, the docs check now compares the list's counts with the rows, so a count left behind makes the check fail.

Found: 2026-12-23
Fixed: 2026-12-23
Where: guides
Link: https://github.com/SubparSalad/FeloniousActivity/pull/228
Commit: 03a77dbe8ed0
Title: The list of data tables had fallen behind the tables
Page: guides-and-art

## What was broken

```diff
@@ Data/README.md @@
- | [Audio/DT_Soundscape.csv](Audio/DT_Soundscape.csv) | … | 15 rows (optional, except the lamp hum) | 11 in v2, 14 in v5, 3 in v6 |
- | [Hallway/DT_HallVisits.csv](Hallway/DT_HallVisits.csv) | … | none | 17 in v2, 1 in v4 |
```

This page lists the data tables and says how many rows each has for version one and for the later versions. The numbers were typed in by hand. Adding a row to a table changed nothing on this page, and nothing compared the two, so the numbers for six tables fell behind. The second line had also left out version 5's rows altogether.

## What fixed it

```diff
@@ Data/README.md @@
+ | [Audio/DT_Soundscape.csv](Audio/DT_Soundscape.csv) | … | 15 rows (optional, except the lamp hum) | 11 in v2, 14 in v5, 4 in v6 |
+ | [Hallway/DT_HallVisits.csv](Hallway/DT_HallVisits.csv) | … | none | 17 in v2, 2 in v4, 4 in v5 |
```

```diff
@@ check-docs.py @@
+ versions = Counter(row.get("Version") for row in csv.DictReader(file))
  …
+ if int(one.group(1)) != versions[version]:
+     problem(where, f'it says "{piece}", but {table} has {rows(versions[version])} with Version {version} now.')
```

The numbers are corrected, and the docs check, which GitHub runs on every pull request, now does the counting. Many tables have a `Version` column saying which version a row arrives in, and `Counter` tallies the rows for each. `!=` means "is not equal to": when the page's number and the count differ, `problem` writes it down and the check fails. A table without that column, such as `DT_CaseEvidence`, one of the six, is still not counted.
