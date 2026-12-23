On a small phone or with large text, the buttons on the browser prototype's end-of-day page covered part of it. Now the page scrolls above the buttons, so all of it can be read.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/120
Commit: 9e1bcf9664a6
Title: The end-of-day buttons covered part of the page
Page: browser-controls

## What was broken

```diff
@@ style.css @@
  .screen-body {
!   flex: 1;
!   min-height: 0;
    padding: 4px 16px 16px;
  }
```

The end-of-day page has two parts: the body, with the day's story and numbers, and below it a strip with the buttons. `flex: 1` gives the body whatever room the buttons leave, and `min-height: 0` lets it stay that small even when its words need more. Nothing said what to do with the words that didn't fit. They spilled out of the bottom of the body, and the buttons were drawn on top of them.

## What fixed it

```diff
@@ style.css @@
  .screen-body {
    flex: 1;
    min-height: 0;
    padding: 4px 16px 16px;
+   overflow-y: auto;
+   overscroll-behavior: contain;
+   touch-action: pan-y;
  }
```

`overflow-y: auto` tells the body to keep its words inside its own edges and to scroll when they don't fit. The other two new lines let a finger drag it up and down without moving anything behind it. The buttons stay below the words now.
