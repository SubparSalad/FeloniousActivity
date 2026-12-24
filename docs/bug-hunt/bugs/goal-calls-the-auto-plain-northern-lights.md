The goal strip called the quick plant "Northern Lights", which is a different plant that flowers on long nights. It now says "Northern Lights Auto".

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 4e4ea99d3ca7
Title: A goal hint named the wrong plant
Page: browser-controls

## What was broken

```diff
@@ goals.js @@
-  … return goal('dial', 'Northern Lights flowers by age. The lamp can stay on', 'closet', 'timer');
```

This is the hint shown when the quick plant is growing. The text is typed by hand, so it didn't follow the name used on the seed packet.

## What fixed it

```diff
@@ goals.js @@
+  … return goal('dial', 'Northern Lights Auto flowers by age. The lamp can stay on', 'closet', 'timer');
```

Only the words between the quotes changed. `'closet'` and `'timer'` still say which place and which thing the hint points at.
