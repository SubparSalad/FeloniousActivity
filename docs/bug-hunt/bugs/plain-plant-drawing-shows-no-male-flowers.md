When the plant's rendered pictures haven't loaded, the plain drawing that stands in for them shows no male flowers and no white hairs, so there is nothing to see of either.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/405
Commit: f3ad2558528f
Title: The stand-in plant drawing showed no male flowers
Page: browser-controls

## What was broken

```diff
@@ plant.js @@
! export function drawPlant(look) {
!   return { svg: out, topY };
```

`drawPlant` draws the plant from the values in `look`. The game already put `maleFlowers`, `malesOpen` and `waitingForNight` in there, and the picture version of the plant read them. This plain drawing never did, so whatever they said, it drew the same plant.

## What fixed it

```diff
@@ plant.js @@
+     if (look.maleFlowers) {
+       const open = clamp01(look.malesOpen) >= 1;
+       for (const site of sites.slice(-MALE_BUNCHES)) out += maleBunch(site.x, site.y, open);
+     }
+   if (look.waitingForNight && !dead) {
```

The drawing now asks for them. While `maleFlowers` is true it adds up to six bunches of little balls (`slice(-MALE_BUNCHES)` takes the last six places in the list, which are the highest ones), pale once `malesOpen` reaches 1. While `waitingForNight` is true it adds two white lines where a leaf meets the stem.
