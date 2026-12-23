With a keyboard, Tab went on into the room behind the pause screen or any other card, so you could open the closet door while the game was paused. Now the room can't be reached while a card is open.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/217
Commit: 703beca8dd77
Title: Tab reached the room behind the pause screen
Page: browser-controls

## What was broken

```diff
@@ main.js @@
  function show(name) {
  …
  $('overlay').hidden = !next || next.region !== 'room';
  $('full').hidden = !next || next.region !== 'full';
! $('app').dataset.screen = name;
```

`show` changes which screen is up: the pause screen, the phone, the scale and so on. It laid the new screen over the room, which is enough to stop a finger or a mouse. A keyboard works differently, because the Tab key steps through things on the page whether or not something covers them. So you could Tab to the closet door behind the pause screen and press Enter to open it.

## What fixed it

```diff
@@ main.js @@
+ for (const id of ['spots', 'pause-button', 'handbar']) $(id).inert = Boolean(next);
+ $('spotstrip').inert = Boolean(next) && next.region === 'full';
```

`inert` is a switch a web page has for parts that should be left alone, with no clicks and no keyboard. `Boolean(next)` is true whenever a screen is up, so the room, the pause button and the bar for what's in your hand are switched off then. The row of places at the bottom is only switched off by screens that cover the whole page, so it still works beside the phone and the scale.
