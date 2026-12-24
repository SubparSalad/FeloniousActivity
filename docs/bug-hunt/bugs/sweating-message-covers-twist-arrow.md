On a jar that's still sweating, the message "Still sweating. A quick lift won't clear it." lies on top of the orange arrow above the lid, so the words and the arrow cross each other. Seen on the jar try-out page, which runs the game's jar screen, 390 pixels wide.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/432
Commit: 32099bbfb7fd
Title: A wet jar's words crossed the lid's arrow
Page: browser-controls

## What was broken

```diff
@@ jars.js @@
- at('feel').style.top = `${Math.max(2, mouth - 66)}px`;
```

This placed the message by its **top** edge, a fixed distance above the jar's mouth. One line of words fitted. A long message wraps to two lines, and the second line grew downward onto the arrow.

## What fixed it

```diff
@@ jars.js @@
+ at('feel').style.bottom = `${Math.min(H - 46, H - mouth + 58)}px`;
```

Now the message is held by its **bottom** edge, just above the arrow, so a second line grows upward into empty space. `H` is the height of the jar's part of the screen, and `bottom` is measured up from its lower edge, which is why it reads `H - mouth`. `Math.min` picks the smaller number, so on a very short screen the words don't leave the top.
