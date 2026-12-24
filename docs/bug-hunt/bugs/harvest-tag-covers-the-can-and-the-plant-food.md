Once the plant can be cut, the pot's "Harvest" tag and its touch area lie over the watering can and the plant food, so a tap meant for the can opens the trim screen and starts cutting the plant. On a 390 by 844 screen the pot takes 60% of the can's touch area and 40% of the food's; on 360 by 640 it takes 70% and 50%. The pot's box is set in `Tools/prototype/web/closet.js`.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/feloniousactivity/pull/431
Commit: 2da288eea84e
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
+ const above = thing.chipUnder ? 0 : padY; // what hangs under a line takes no touch from above it
+ set(area, { x: x - padX, y: y - above, width: w + padX * 2, height: h + above + padY });
```

The pot's words now hang from a line below the floor things and grow downward, so a second line or bigger text never reaches them. `a ? b : c` reads "if `a`, then `b`, otherwise `c`". The extra touch room above those words is gone too (`above` is 0). `build/harvest-tag.test.mjs` lays the closet out at three phone sizes and three text sizes and checks that the words stay off the can and the food.
