The words on a thing in the room could lie on another thing you press, on another hint or across their own
thing: "Harvest" covered the watering can and the plant food, "Pick up" covered the stash jar, "Weigh and
bag" covered the tray. The short message near the bottom covered the scale's buttons and "Your price on the
phone". A tap there could land on the wrong one, or you couldn't read what you were pressing.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/434
Commit: 9d8a8dea56c0, 3483810ff685
Title: Hints and messages lay on top of buttons
Page: browser-controls

## What was broken

```diff
@@ room.js @@
- const left = Math.max(4, Math.min(SCENE_W - width - 4, cx - width / 2));
- const top = Math.max(4, Math.min(cy, SCENE_H) - height);
```

Each hint had one spot, picked by hand (`cx`, `cy`). These two lines only kept it inside the room. They
never asked what else was there, and bigger text or a smaller phone makes a hint larger or its neighbours
closer, so a spot that was clear on one screen covered a button on another.

## What fixed it

```diff
@@ room.js @@
+ : placeChip([wantX, wantY, width, height], hits, [...boxes.values()], {
+   left: 4, right: SCENE_W - 4, top: Math.min(wantY, edges.top), bottom: Math.max(wantY + height, edges.bottom),
+ }, hits[index]);
```

`placeChip` is handed the hand-picked box, the areas you can press (`hits`), the hints already placed
(`boxes`), the edges of the room and the hint's own thing. It hands back the same box when that is clear.
Otherwise it tries spots further and further away, and answers the nearest clear one that is still beside
its own thing. A hint under your finger keeps its place, so it doesn't jump away from a second press.

The message near the bottom does the same in `parts/toast.js`: it looks at where the buttons are and moves
up or down just far enough to miss them.
