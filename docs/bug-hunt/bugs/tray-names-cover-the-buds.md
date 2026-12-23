With two trays on the table, their names lay on top of the buds at the bottom of the scale. A tap on the
buds you could still see around them changed the tray instead of picking buds up, and on a small phone the
names hid nearly all of them. Now the names have a row of their own under the table, and every bud you can
see picks buds up.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Commit: 3f7c9a39068e
Title: The trays' names lay on top of the buds
Page: browser-controls

## What was broken

```diff
@@ style.css @@
  .tray-tabs {
-   position: absolute;
-   left: 8px;
-   bottom: 6px;
-   right: 8px;
```

`.tray-tabs` is the row with the trays' names. `position: absolute` takes something out of the page's
ordinary stacking and pins it where you say, here 6 pixels above the bottom of the table. Nothing moves out
of its way, so it lay over whatever was drawn there, which was the tray with its buds. What is on top gets
the tap.

## What fixed it

```diff
@@ style.css @@
  .station-table {
+   flex: 1;
+   display: flex;
+   flex-direction: column;
+ }
+ 
+ .station-board {
    position: relative;
```

The table is now a `column`: things inside it stand one under another. The first is a new box,
`station-board`, which holds the drawing and the two places you tap. The names come after it, so they can't
be on top of it.

```diff
@@ station.js @@
        <button class="zone tray-zone" data-act="add" tabindex="-1" aria-label="Add buds to the pan"></button>
+       </div>
```

`</div>` closes the new box right after the tap places, which leaves the row of names outside it.
