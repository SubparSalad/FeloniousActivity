The game's own words had two facts wrong: Plumber's lesson said a plant is ready when its little hairs turn from white to amber, and customers with a moldy bag complained of a stomach bug. Now the lesson points at the tiny resin heads, and the customers talk about a cough and a fever, the way the growing books have it.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/203
Commit: fef44c46be36
Title: The words about ripeness and moldy bags were wrong
Page: growing

## What was broken

```diff
@@ DT_StoryScenes.csv @@
- Tut_Ready_01,…when the little hairs go from white to amber and it looks frosty, it's ready",…
@@ DT_Barks.csv @@
- Kai_BadBatch_01,… i've been sick since last night. …
```

These `.csv` files are tables written as plain text, one row to a line, with commas between the columns. The first row is Plumber's lesson on when to cut, and the second is a customer's text after a moldy bag. Hair color is only a hint of ripeness, so the lesson taught the wrong sign. The research notes also say moldy bud mostly causes chest trouble, such as a cough and a fever, not a stomach bug.

## What fixed it

```diff
@@ DT_StoryScenes.csv @@
+ Tut_Ready_01,…orange hairs are just a hint. look at the tiny resin heads. …
@@ DT_Barks.csv @@
+ Kai_BadBatch_01,… i've been coughing since last night. …
```

Only words changed, no rules or numbers. The lesson now sends you past the hairs to the resin heads, and the texts after a bad bag talk about coughing, wheezing and fever. The journal note about the best day to cut and the other customers' lines were rewritten the same way.
