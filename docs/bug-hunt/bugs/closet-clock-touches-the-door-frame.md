The wall clock by the closet no longer touches the door's frame. In the rendered closet it filled the strip of wall beside
the door, and its rim and shadow lay on the frame. It is smaller now and hangs with a clear piece of wall between it and
the frame.

Found: 2026-12-23
Fixed: 2026-12-23
Where: art and sound
Link: https://github.com/SubparSalad/FeloniousActivity/pull/313
Commit: cf9a490274aa
Title: The clock touched the closet door's frame
Page: guides-and-art

## What was broken

```diff
@@ closet.py @@
-     spot = on_wall(46, 96)
-     rig.model("Environment/Studio/SM_WallClock.glb", (spot.x, 0, spot.z), {…}, scale=.98)
```

```diff
@@ closet.js @@
-       <g transform="translate(46 96)" data-part="clock"></g>
```

This is the script that builds the closet as a 3D model and renders the pictures the browser game shows. `on_wall(46, 96)` is a place on the wall: 46 units from the left edge of a phone's screen and 96 units down. `rig.model` hangs the clock's model there at 98% of its own size. At that size the clock is 75 units across, so it reached from 8 to 83, and the door's frame starts at 83. The two numbers came from the old flat drawing, where the door's frame was thinner and started at 88.

The second line is the game's side. The rendered clock has no hands, so the game draws them over the picture, and `translate(46 96)` puts them at the same place on the wall.

## What fixed it

```diff
@@ closet.py @@
+ CLOCK = (40, 96, 0.72)       # where the wall clock hangs, in scene units, and its size beside the model's own (closet.js turns its hands there)
  …
+     spot = on_wall(*CLOCK[:2])
+     rig.model("Environment/Studio/SM_WallClock.glb", (spot.x, 0, spot.z), {…}, scale=.98 * CLOCK[2])
```

```diff
@@ closet.js @@
+ const CLOCK = [40, 96, 0.72];
  …
+       <g transform="translate(${CLOCK[0]} ${CLOCK[1]}) scale(${CLOCK[2]})" data-part="clock"></g>
```

The clock's place and size now have a name, `CLOCK`: 40 units from the left, 96 down, and 0.72 of the size it had. That makes it 54 units across, from 13 to 67, which leaves 16 units of wall before the frame. `CLOCK[:2]` is the first two of the three numbers and `CLOCK[2]` is the third (counting starts at 0).

The game has to know the same three numbers to draw the hands, and `closet.js` keeps them under the same name. `translate` moves the hands to the clock's place and `scale` shrinks them with it. A new test reads both files and fails when the numbers differ, so the hands can't end up turning beside the clock.
