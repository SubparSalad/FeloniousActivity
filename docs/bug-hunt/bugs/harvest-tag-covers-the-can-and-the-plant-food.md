Once the plant can be cut, the pot's "Harvest" tag and its touch area lie over the watering can and the plant food, so a tap meant for the can opens the trim screen and starts cutting the plant. On a 390 by 844 screen the pot takes 60% of the can's touch area and 40% of the food's; on 360 by 640 it takes 70% and 50%. The pot's box is set in `Tools/prototype/web/closet.js`.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/feloniousactivity/pull/431
Commit: 2da288eea84e, 5c63d3d736a4
Title: Tapping the watering can started cutting the plant
Page: browser-controls

## What was broken

```diff
@@ closet.js @@
! const base = { id: 'pot', name: pot.planted ? 'Plant' : 'Pot', box: [146, 416, 88, 70], chipAt: [SOIL.x, 512], mode: 'tap' };
@@ room.js @@
- const top = Math.max(4, Math.min(cy, SCENE_H) - height); // the bar for what you hold has its own room below
- set(area, { x: x - padX, y: y - padY, width: w + padX * 2, height: h + padY * 2 });
```

`chipAt` is the spot the pot's words stand on, and `cy - height` means they grow upward from it. "Harvest (early)" with its warning is two lines, so it reached up over the can and the plant food on the floor. Words are touched before the things under them, and each gets a little extra room around it (`padY`), so a finger on the can meant "Harvest".

## What fixed it

```diff
@@ closet.js @@
+ const CHIP_UNDER = 504;
+ const base = { id: 'pot', name: pot.planted ? 'Plant' : 'Pot', box: [146, 416, 88, 70], chipAt: [SOIL.x, 512], chipUnder: CHIP_UNDER, mode: 'tap' };
@@ room.js @@
+ const wantY = Math.max(4, thing.chipUnder ? Math.min(thing.chipUnder, SCENE_H - height) : Math.min(cy, SCENE_H) - height);
+ const under = el('g', { class: 'words', 'aria-hidden': 'true' }, svg);
+ const hots = el('g', { class: 'hots' }, svg);
+ const layer = thing.chipUnder ? part.under : part.words;
```

Two changes. The pot's words now hang from a line below the floor things and grow downward. `a ? b : c` reads "if `a`, then `b`, otherwise `c`". Moving them wasn't enough on its own: with something in your hand the room gets shorter, and at the largest text the words are pushed back up over the can. So the second change: in a drawing, whatever was added last lies on top, and the pot's words are now touched through a layer (`under`) added before the things (`hots`). Wherever the words end up, a finger on the can gets the can. `build/harvest-tag.test.mjs` lays the closet out in six sizes of room at three text sizes and taps all over the can and the plant food.
