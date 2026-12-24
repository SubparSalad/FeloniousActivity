In the browser game's rendered closet, the place you tap to harvest or clear out a plant stayed the size of the pot, however tall the plant had grown: a tap on its leaves or buds did nothing. It now reaches up to the top of the plant, and the sparkles and the "+N cm" tag sit over the plant.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/feloniousactivity/pull/441
Commit: 78c0b9c2ca9b
Title: Tapping a tall plant's buds did nothing
Page: browser-controls

## What was broken

```diff
@@ closet.js @@
- const top = Math.min(SOIL.y - 8, SOIL.y + topY);
```

`topY` is where the top of the plant is, and `top` is where the tappable box should start. Screen heights count downwards from the ceiling, and `SOIL.y` is how far down the soil is. The drawn closet gives `topY` as a distance above the soil (a minus number), so adding the soil's height was right there. The rendered pictures give it already counted from the ceiling, so the soil's height was added a second time, which put the top far below the floor. `Math.min` then fell back to `SOIL.y - 8`, a box no taller than the pot.

## What fixed it

```diff
@@ closet.js @@
+ const top = Math.min(SOIL.y - 8, stage.shown ? topY || SOIL.y : SOIL.y + topY);
```

`stage.shown` is true when the pictures are on screen. `a ? b : c` means "b if a is true, otherwise c", so each way of drawing the closet now gets the sum that fits its own numbers. `topY || SOIL.y` covers the moment before there is a plant to measure.
