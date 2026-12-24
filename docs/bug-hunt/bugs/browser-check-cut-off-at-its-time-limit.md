GitHub cancelled the check "Browser and PC agree" at its 15-minute limit, even on a run where every check had
passed. The run showed as cancelled, so nobody could tell from the list that the change was fine.

Found: 2026-12-24
Fixed: 2026-12-24
Where: tools
Commit: 81f865564440
Title: The browser check was cut off after passing
Page: checks-and-scripts

## What was broken

```diff
@@ prototype-tests.yml @@
     runs-on: ubuntu-latest
-    timeout-minutes: 15
```

This file tells GitHub how to run one of the automatic checks. `timeout-minutes` is how long GitHub lets it run
before stopping it. The tests had grown until a run took 10 to 15 minutes or more, so on a slower machine a good
change ran out of time and was marked cancelled.

## What fixed it

```diff
@@ prototype-tests.yml @@
     runs-on: ubuntu-latest
+    timeout-minutes: 25
```

The limit is now 25 minutes. It still stops a run that hangs, and leaves room for a slow machine.
