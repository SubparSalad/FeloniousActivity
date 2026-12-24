The curing jars had two names: a screen reader said "Cure jars" and their screen said "Curing jars". Both say "Curing jars" now.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 4e4ea99d3ca7
Title: The curing jars had two names
Page: browser-controls

## What was broken

```diff
@@ drying.js @@
-      id: 'jars', name: 'Cure jars', box: [136, 146, 214, 56], …
```

`name` is what a screen reader says for a thing in the room. It was written apart from the screen's heading in another file, and the two drifted.

## What fixed it

```diff
@@ drying.js @@
+      id: 'jars', name: 'Curing jars', box: [136, 146, 214, 56], …
```

The name now matches the heading, which is also the one in [the word list](../../browser/word-list.md).
