A click that comes with no pointer or key event before it doesn't bring the closet's lit pictures. The page fetches them at the first press of a finger, a mouse or a key, and a screen reader on a PC can press a button with a click alone. After such a click the built page fetched its sounds and none of the closet's files, so the lit closet only arrives with the next real tap or key. Seen in headless Chromium.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/NNN
Commit: 47d877873044
Title: A click with no touch or key before it didn't bring the lit closet
Page: browser-controls

## What was broken

```diff
@@ closet.js @@
!   const touches = ['pointerdown', 'keydown'];
    const fetchThem = () => {
      for (const kind of touches) removeEventListener(kind, fetchThem, true);
      import('./closetstage.js').then((made) => made.createClosetStage(stage)).catch(() => {});
    };
    for (const kind of touches) addEventListener(kind, fetchThem, true);
```

The game starts with a flat drawing of the closet, and fetches the rendered pictures the first time you do something. "Do something" was written as a list of two events: `pointerdown` (a finger or a mouse button goes down) and `keydown` (a key goes down). The loop at the bottom tells the page to run `fetchThem` at the first of either.

A browser also has a third event, `click`, which means "this button was pressed, however that happened". A finger or a mouse makes a `pointerdown` first and a `click` after it, so the list caught those. A screen reader on a PC can press a button for you with a `click` and nothing before it. That click wasn't in the list, so the game went on with the flat drawing until a real tap or key came along. It was found by pull request 343's check of what the page fetches.

## What fixed it

```diff
@@ closet.js @@
+   // A click is in the list for a screen reader on a PC: it presses a button with a click alone.
+   const touches = ['pointerdown', 'keydown', 'click'];
```

`click` is in the list now, so the pictures are fetched whichever of the three comes first. `fetchThem` takes itself off all three as its first step, so a tap, which makes a `pointerdown` and then a `click`, still fetches them once. A new test reads the list and fails if one of the three is missing.
