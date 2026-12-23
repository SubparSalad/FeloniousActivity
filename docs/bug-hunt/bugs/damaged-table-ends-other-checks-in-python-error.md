A damaged table could stop the other repository checks with a Python error: a folder or a looping link where one of the
cast, style or play-test tables belongs, a table saved as something other than text, or a single cell hundreds of
thousands of letters long. Each now gets a message that names the file.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: a048f8d54513
Title: A damaged table could stop other checks with a Python error
Page: checks-and-scripts

## What was broken

```diff
@@ Tools/tablekit.py @@
! with path.open(encoding="utf-8-sig", newline="") as file:
```

Several scripts open a table and read it straight away. That works for a healthy file. For a folder, a link that
leads back to itself or a file that isn't text, Python stops and prints where in the script it was, which says nothing
useful about the table.

## What fixed it

```diff
@@ Tools/tablekit.py @@
+ def reading(path: Path):
  …
+     except (OSError, UnicodeError, csv.Error, KeyError):
```

`reading` is a wrapper the scripts now put around that opening. `try` and `except` mean "attempt this, and if it fails
in one of these ways, do this instead": here, print one line with the file's name and stop. A cell is also limited to
10,000 letters, far more than any real one.
