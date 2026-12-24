Some lists put a comma before the last "or" or "and" and most didn't: the controls card, a haggle hint and Step through a run had one. None of them does now.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 4e4ea99d3ca7, aa6ba09a90f0
Title: Some lists had a comma the others didn't
Page: browser-controls

## What was broken

```diff
@@ goals.js @@
-  push: 'Hold, meet halfway, or give in',
@@ cards.js @@
-  ['Tap', 'Pick up, open, put down, or use what you hold'],
```

These are lists of things you can do, typed by hand in different files. Some had a comma before "or" and most didn't.

## What fixed it

```diff
@@ goals.js @@
+  push: 'Hold, meet halfway or give in',
@@ cards.js @@
+  ['Tap', 'Pick up, open, put down or use what you hold'],
```

Only the commas inside the quotes went. The commas outside the quotes are part of the code: they separate one entry from the next.
