On a phone, in the browser prototype, a finger that drifted sideways while pouring, moving the lamp, sleeping or counting the jar started turning the room, and whatever you were holding stopped. Now the room stays put and what you are holding carries on.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/168
Commit: 7eb2b3ff1c3d
Title: A sideways drift stopped whatever you were holding
Page: browser-controls

## What was broken

```diff
@@ style.css @@
- .hot.holds .hit {
-   touch-action: none;
- }
```

The room is a drawing, and swiping sideways across it turns you to the next place. This rule was meant to say that a finger on something you hold is not a swipe, because `touch-action: none` tells a browser to leave a touch alone. But browsers ignore it on the parts inside a drawing. So a sideways drift was taken for a swipe: the room started turning, and what you were doing was cut off.

## What fixed it

```diff
@@ room.js @@
+ let kept = false;
+ host.addEventListener('pointerdown', (event) => { … kept = event.defaultPrevented; });
+ host.addEventListener('touchstart', (event) => { if (kept && …) event.preventDefault(); }, { passive: false });
```

`preventDefault` tells the browser not to do what it usually would. The room already calls it when a finger lands on something to hold or drag, and the new `pointerdown` line notes that in `kept`. The browser then reports the same touch a second time, as `touchstart`. Calling `preventDefault` on that one too says the touch belongs to the room, so it can't become a swipe. `passive: false` tells the browser that this listener may make that call. The same change also stops the room from swapping out the part under your finger when it redraws.
