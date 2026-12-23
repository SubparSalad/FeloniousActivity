In the browser prototype, a fifth kind of sealed bag, such as a second size of a second product, was there but hidden, so it couldn't be picked up from the table. Now every kind of bag shows and can be picked up.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/153
Commit: e7c96633f15d
Title: A fifth kind of bag was hidden and couldn't be picked up
Page: browser-controls

## What was broken

```diff
@@ table.js @@
- const MOST_BAGS = 4; // piles of bags that fit on the table's front edge

- paint(root, 'bags', piles, () => piles.slice(0, MOST_BAGS).map((pile, i) => {

- bagPiles(…).slice(0, MOST_BAGS).forEach((pile, i) => {
```

The table shows sealed bags in piles, one pile for each kind of bag. `slice(0, MOST_BAGS)` keeps the first four piles in the list and drops the rest, because four was how many fit along the table's front edge. One line used it to draw the piles and another to give each pile a spot to tap. So a fifth pile was never drawn and had nowhere to be tapped.

## What fixed it

```diff
@@ table.js @@
+ function pileSpots(count) {
+   const [first, gap] = count > 4 ? [152, 182 / (count - 1)] : [178, 52];
+   return { gap, x: (index) => first + index * gap };
+ }

+ paint(root, 'bags', piles, () => piles.map((pile, i) => {

+ piles.forEach((pile, i) => {
```

The cut to four is gone, so every pile is drawn and gets a spot. `pileSpots` works out where each one stands. Up to four piles stand where they did before. With more, the row starts a little further left and the gap between piles shrinks, so they all fit. The scale's screen also showed only four piles, and it shows them all now too.
