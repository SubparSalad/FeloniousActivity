The quality score counted text sizes that the game doesn't have: a small or tilted label measured a few
percent bigger or smaller than it is, and was taken for a size of its own. A difference that small is left
out now.

Found: 2026-12-24
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/445
Commit: 5334c3b15d1e
Title: The score saw text sizes that weren't there
Page: checks-and-scripts

## What was broken

```diff
@@ looks.mjs @@
! } else if (p.offsetWidth) scale = p.getBoundingClientRect().width / p.offsetWidth || 1;
```

The score finds out how much a label is enlarged by dividing its width on the screen by `offsetWidth`, the width
the browser laid it out at. `offsetWidth` is always a whole number, and a tilted label takes up a wider box than
its letters. A 30 px arrow read as 29 px, and a tilted stamp as 31 px.

## What fixed it

```diff
@@ looks.mjs @@
+ if (!svg && Math.abs(scale - 1) < 0.08) scale = 1;
```

A change of less than 8 percent is now read as no change. Real enlargements, such as the Text size setting, change
the size itself and are still counted.
