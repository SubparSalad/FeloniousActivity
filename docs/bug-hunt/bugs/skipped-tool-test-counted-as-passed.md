A tool test that was skipped was counted as passed. The font test is skipped when the font files haven't been downloaded, which is how GitHub runs the tool tests, so it could never fail there. Now, when nothing fails, the summary says how many tests were skipped, names each one with its reason, and says they checked nothing.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: d74f8472595d
Title: A skipped tool test was counted as passed
Page: checks-and-scripts

## What was broken

```diff
@@ test-tools.py @@
-     return result.testsRun, wrong
  …
!     print(f"  ✓ All {ran} tests of the scripts in Tools passed in {seconds} seconds.")
```

`test-tools.py` runs the tests of the project's scripts and adds up the results. A test can skip itself, for example when a file it needs isn't there, and `testsRun` still counts it. The script never asked which tests had skipped, so they all ended up under "All passed".

## What fixed it

```diff
@@ test-tools.py @@
+     return result.testsRun, wrong, [f"{case.id()}: {reason}" for case, reason in result.skipped]
  …
+     if skipped:
+         passed = ran - len(skipped)
  …
+         for skip in skipped:
+             print(f"      - {skip}")
```

Each test now also hands back what it skipped, with the reason. If anything was skipped and nothing failed, the summary counts it apart from the passes, says it checked nothing, and lists each one.
