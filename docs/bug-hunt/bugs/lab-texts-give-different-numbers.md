Three texts about the later lab didn't match their own numbers: the ones for a double batch, a jammed press and
a spill. Now each agrees with its numbers. The lab isn't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/247
Commit: 21e7d72fbd73, 32e56ea6ee00
Title: Three lab texts disagreed with their own numbers
Page: people-and-words

## What was broken

```diff
@@ DT_LabBatches.csv @@
- Double,…2,0.6,1.5,2.4,"Half the time for each one, half the room for a mistake, and twice as much to find.",…
@@ DT_LabHazards.csv @@
- JammedPress,…"Two thumps and a squeak, and forty cards folded in half.",…
```

The double batch's own numbers make twice as much for one and a half times the work, which is three quarters of
the time for each one, and they keep six tenths of the room for a mistake, not half. The jammed press loses 20
percent of a batch while its words counted forty cards, and a note about a spill didn't match its row either.

## What fixed it

```diff
@@ DT_LabBatches.csv @@
+ Double,…"Three quarters of the time for each one, six tenths of the room for a mistake, and more than twice as much to find.",…
@@ DT_LabHazards.csv @@
+ JammedPress,…"Two thumps and a squeak, and a fifth of the cards folded in half.",…
```

The words now follow the numbers, and the spill's note and the products page were put right too. The press first
got a new count of cards, then "a fifth" in a second change, because a share stays true however big the batch is.
