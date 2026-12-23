The trimming screen drew a tall stem full of buds for a plant that had hardly any. An 8 cm plant that had
only just begun to flower filled the screen and took all eight snips, then left almost nothing on the tray.
Now a plant with less than about a gram on it shows a short stem with a few small buds, asks for two or four
snips, and says there's hardly anything on it, while Stop is still there to leave it growing. Plants with more
on them look and trim as before.

Found: 2026-12-23
Fixed: 2026-12-23
Commit: a4660fb3b0e9
Title: The trimming screen drew buds that weren't there
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Page: browser-runs

## What was broken

```diff
@@ trim.js @@
- for (let row = 0; row < 9; row += 1) {
    const y = 300 - row * 27;
-   const width = 92 - Math.abs(row - 3.2) * 9;
-   out += `<g transform="translate(180 ${y})">${buds(9, width, 20, 31 + row, 12.5)}</g>`;
```

This is a loop: it runs the lines inside once for each row of the stem, counting `row` from 0 to 8. The
numbers were all fixed, so every plant got nine rows of nine buds. The page did know how much was on the
plant, `budFill`, the share of the most it could carry, but it only used it to draw the stem a bit thinner.

## What fixed it

```diff
@@ trim.js @@
+ const rows = 1 + Math.round(8 * amount);
+ for (let row = 0; row < rows; row += 1) {
    const y = 300 - row * 27;
+   const width = (92 - Math.abs(row - 3.2) * 9) * (0.25 + 0.75 * amount);
+   out += `<g transform="translate(180 ${y})">${buds(Math.max(3, Math.round(9 * amount)), width, 20, 31 + row, 7 + 5.5 * amount)}</g>`;
```

`amount` is a number from 0 to 1: how much of a whole stem this plant has, worked out from `budFill`. It
now decides how many rows there are, how wide they are, and how many buds of what size. At 1 every sum gives
the old number, so a good plant is drawn exactly as before. The number of snips shrinks with it, and because
the game rules always count eight cuts, the page tells them the same share: 1 clean snip of 2 is 4 of 8.
