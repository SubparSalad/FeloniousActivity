Pressing Escape while the mattress hold is filling lets go of the mattress. The pause card used to open with the finger still down, and the night went by behind it all the same.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Commit: 8d8e4eb8c7e9
Title: The night went by behind the pause card
Page: browser-controls

## What was broken

```diff
@@ room.js @@
  const step = () => {
!   const share = (performance.now() - started) / length;
    setRing(thing.id, share);
```

`step` fills the ring on the mattress, a little more for every picture the screen draws, until you lift your finger. It assumed that only a finger could end a hold. A key can open the pause card at the same moment, and the ring went on filling underneath.

## What fixed it

```diff
@@ room.js @@
+ if (host.closest('[inert]')) { letGo(); stop(); return; } // something came up over the room
```

While a card is up, the page marks the room behind it `inert`, which means "can't be used for now". `closest` looks for that mark on the room and on everything around it. If it is there, the hold lets go, and `return` leaves before the ring is filled any further.
