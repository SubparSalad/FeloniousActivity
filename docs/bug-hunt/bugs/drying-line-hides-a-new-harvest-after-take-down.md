The drying line opens on whatever you did there last. After taking branches down, it opens on "Take down" the next time too, which hides the basket, so a new harvest is nowhere to be seen while the top line says to hang it. The screen says "Pull a branch down till it comes off" over two empty rails, until you find the "Hang" button.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/feloniousactivity/pull/431
Commit: 32099bbfb7fd
Title: The drying line hid a new harvest
Page: browser-controls

## What was broken

```diff
@@ line.js @@
- setMode(mode);
```

`opened()` runs each time the drying line's screen comes up. `mode` is the screen's note of which of its four jobs is showing: Hang, Bend, Weigh or Take down. The screen is kept between visits, so the note still held the last job you used. The basket is only drawn for Hang, so opening on Take down left a new harvest out of sight.

## What fixed it

```diff
@@ line.js @@
+ setMode(view.line.branches.some((b) => b.place === 'basket') ? 'hang' : mode);
```

`view.line.branches` is the list of every branch. `.some(...)` answers yes if at least one of them passes the test, here "is it still in the basket?". The part `a ? b : c` means "if `a`, use `b`, otherwise `c`". So anything waiting opens the screen on Hang, and with an empty basket it opens on your last job as before.
