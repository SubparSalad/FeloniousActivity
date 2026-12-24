Press a place's tab just as the room finishes sliding to another place, and the lit tab jumps back to the place before for about 0.4 seconds, then forward again. The room itself goes the right way. A timer waits 90 thousandths of a second after the last movement and then lights the tab of the place the room stands at, even when a newer press is already under way (`web/room.js`, the `scroll` listener). Seen with presses 330 and 360 thousandths of a second apart.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: e753cd8052b7
Title: A quick second press lit the old place's tab for a moment
Page: browser-controls

Now the newest press calls off the wait that was left over from the slide before it, and the lit tab goes straight to the new place.

## What was broken

```diff
@@ Tools/prototype/web/room.js, goTo @@
  const calm = document.documentElement.classList.contains('calm');
  host.scrollTo({ left: part.section.offsetLeft, behavior: instant || calm ? 'auto' : 'smooth' });
  setSpot(id);
```

While the room slides, the page keeps setting a timer of 90 thousandths of a second, and each movement starts it over. When it finally runs out, the room has stopped, so it lights the tab of the place on screen. A press that came after the last movement, but before the timer ran out, didn't stop it. The timer then looked at the room before the new slide had moved, and lit the old tab again.

## What fixed it

```diff
@@ Tools/prototype/web/room.js, goTo @@
  const calm = document.documentElement.classList.contains('calm');
+ // The wait that follows the last movement (below) may still be running. This press is newer.
+ clearTimeout(scrollTimer);
  host.scrollTo({ left: part.section.offsetLeft, behavior: instant || calm ? 'auto' : 'smooth' });
  setSpot(id);
```

`clearTimeout` calls off a timer that hasn't run out yet. The new slide starts a timer of its own as soon as it moves, so a finger that slides the room still lights the right tab.
