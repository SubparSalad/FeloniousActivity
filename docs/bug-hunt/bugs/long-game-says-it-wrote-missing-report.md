The long game script said it wrote the tables in `docs/balance/long-game.md` when that page wasn't there. Now it says the page is missing and that only the numbers were written.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: e85b74085169
Title: The long game said it had written a page that wasn't there
Page: balance-tools

## What was broken

```diff
@@ long-game.py @@
  if REPORT.is_file():
      fill_report(numbers)
- print(f"Wrote … and the tables in {REPORT.relative_to(REPO)}")
```

The script saves its numbers to a file, and then fills in the tables on the report page, if there is one. In Python, the spaces at the start of a line say what belongs to an `if`. The message sat further left than `fill_report`, outside the `if`, so it was printed whether or not any table had been written.

## What fixed it

```diff
@@ long-game.py @@
  if REPORT.is_file():
      fill_report(numbers)
+     print(f"Wrote … and the tables in {REPORT.relative_to(REPO)}")
+ else:
+     print(f"Wrote … {REPORT.relative_to(REPO)} isn't there, …
```

The message moved in under the `if`, so it only shows when the tables were filled in. `else` covers the other case: the page isn't there, and the script says that its tables were not written.
