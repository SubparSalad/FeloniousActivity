When the rendered closet takes over from the flat drawing with the door shut, the last bit of the drawn power cable
can show faintly through the door's lower left corner for a third of a second. The fix for the see-through closet hid
what is inside the closet during that fade, and the cable is drawn with the frame, outside it: its last 8 units reach
under the door (`paint(root, 'frame', ...)` in `Tools/prototype/web/closet.js`). Seen in the numbers of the fade, not
yet by eye.

Now the end of the cable is now taken away at once, with everything else behind the door.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/334
Commit: 6c96fd6e23d7
Title: The power cable showed through the closet door as it faded
Page: browser-controls

## What was broken

```diff
@@ closet.js @@
-         <path d="M-300 474 C-120 478 20 486 104 480" fill="none" stroke="#16181b" stroke-width="3"/>`);
```

A `path` is a line in a drawing, and the numbers after `d=` say where it runs: here from far off to the left to a point
8 units past the door's left edge. While the drawn closet fades into the rendered pictures, every part of the drawing
turns see-through at once, the door too, so the 8 units under it showed through.

## What fixed it

```diff
@@ closet.js @@
+         <path d="M96 480.52 C98.72 480.36 101.39 480.19 104 480" fill="none" stroke="#16181b" stroke-width="3"/></g>
+         <path d="M-300 474 C-125.6 477.88 11.25 485.51 96 480.52" fill="none" stroke="#16181b" stroke-width="3"/>`);
```

The one line is cut in two where the door starts, with the same curve as before. The end piece moved inside the group
marked `data-inside` (a `<g>` is a group of shapes), which the style sheet already hides at once when the shut door fades.
