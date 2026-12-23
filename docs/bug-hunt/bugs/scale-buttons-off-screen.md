With large text, some of the scale's buttons hung off the screen on a small phone and on a phone held sideways, so Handful, Pinch or Hold to seal couldn't be reached. Now every button at the scale can be reached at every text size, by scrolling where the screen is too small.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/217
Commit: 8a9b8d22eef3
Title: Large text pushed the scale's buttons off the screen
Page: browser-controls

## What was broken

```diff
@@ style.css @@
! .station {
    flex: 1;
    min-height: 0;
    display: flex;
    flex-direction: column;
```

`.station` sets the layout of the scale screen: choices at the top, the table in the middle and buttons at the bottom. Nothing here said what to do when the three are taller than the screen. With large text on a small phone they were, so the bottom buttons hung off the screen with no way to scroll to them.

```diff
@@ style.css @@
  .station-foot {
!   align-content: end;
    overflow-y: auto;
  }
```

On a phone held sideways the buttons stand in a column beside the scale, and `align-content: end` packs them against the bottom of it. When they were too tall for the column, the extra stuck out at the top. Scrolling can't go above the start, so the first buttons were out of reach, even though `overflow-y: auto` asks for scrolling.

## What fixed it

```diff
@@ style.css @@
  .station {
    …
+   overflow-y: auto;
  }

+ .station > * {
+   flex-shrink: 0;
  }
```

`overflow-y: auto` means "if this is too tall, let it scroll up and down". `.station > *` means every part directly inside the scale screen, and `flex-shrink: 0` stops those parts from being squashed to fit. So on a small phone held upright, everything keeps its size and the screen scrolls.

```diff
@@ style.css @@
  .station-foot {
+   display: flex;
+   flex-direction: column;
    overflow-y: auto;
  }

+ .station-foot > :first-child {
+   margin-top: auto;
  }
```

For a phone held sideways, the column of buttons is now packed another way. A top margin of `auto` on the first row takes up any spare room, which still pushes the buttons to the bottom. When there is no spare room it shrinks to nothing, so the buttons start at the top, where scrolling can reach all of them.
