The first credit under Settings, About runs off the side of the screen. It names the web address of MakeHuman's
asset packs, 52 letters with no space among them, and a browser won't break a line inside a word. On a
320-wide phone the line ends 62 px past the edge, and 416 px with the largest text. On a 390-wide phone it is
8 px and 346 px, and on a tablet with the largest text the whole About page slides sideways by 256 px. Found by
playing 38 screens at three sizes for the fonts. It is the same with the game's own fonts and without them.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/380
Commit: d1f04e7bf58a
Title: The credits ran off the side of the screen
Page: browser-controls

## What was broken

```diff
@@ about.js @@
! <div class="set-row credits"><p><strong>Credits</strong></p>…
```

A browser only starts a new line at a space or a hyphen. The web address in the first credit has a long stretch
with neither, so the browser drew it on one line, however narrow the phone was.

## What fixed it

```diff
@@ about.js @@
+ <div class="set-row credits" style="overflow-wrap: anywhere"><p><strong>Credits</strong></p>…
```

`overflow-wrap: anywhere` tells the browser that, when a word can't fit on a line of its own, it may break it
between any two letters. Ordinary words still move to the next line whole.
