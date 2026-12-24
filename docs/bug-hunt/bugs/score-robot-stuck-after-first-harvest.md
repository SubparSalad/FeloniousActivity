The quality score's robot plays the browser game to reach screens to measure. Since fresh buds go on the
drying line, it never dried its harvest, so it had nothing to sell, was put out on day 8 and stopped with
"The robot never got to haggle". The lines that use that tour went unmeasured.

Found: 2026-12-24
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/434
Commit: 9d8a8dea56c0
Title: The score's robot never dried its harvest
Page: checks-and-scripts

## What was broken

```diff
@@ stages.mjs @@
  if (v.naming?.open) { note('screen', 'naming'); send('name Test Batch'); continue; }
```

This is the robot's list of things to do, one `if` after another. Nothing in it touched the drying line, so
the buds stayed wet in the basket for good.

## What fixed it

```diff
@@ stages.mjs @@
+ if (v.drying && !only) {
+   for (const { id, stem, place } of v.drying.line.branches) if ((place === 'line' || place === 'lamp') && ['snaps', 'crumbles'].includes(stem)) send(`down ${id}`);
```

Now it takes down each branch whose stem snaps (dry enough), and the lines after this one weigh and clip
each wet branch from the basket onto the rail, spaced apart so they don't touch and go moldy. The dry weed
then reaches the table, where the robot already knew what to do with it.
