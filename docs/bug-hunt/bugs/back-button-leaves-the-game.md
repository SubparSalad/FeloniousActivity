Pressing the phone's Back button in the browser game left the game, even with only the phone or a menu open. Back now closes what is open, one page at a time, and leaves only when there is nothing left to close.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Commit: f09f1d84ac36
Title: The Back button left the game
Page: browser-controls

## What was broken

```diff
@@ main.js @@
! if (event.key !== 'Escape') return;
! if (screens[open]?.escapes) game.back();
! else if (screens[open] && screens[open].region === 'room') game.close();
```

This is what runs when a key is pressed. `return` leaves at once unless the key is Escape, so only a keyboard could close a screen this way. Nothing at all listened for a phone's Back button, so the browser did what it always does and went to the page before the game.

## What fixed it

```diff
@@ parts/back.js @@
+     for (; at < SPARES; at += 1) history.pushState({ faBack: at + 1 }, '');
…
+   win.addEventListener('popstate', (event) => {
…
+     if (use()) return;
```

A browser keeps a list of places you have been, and Back steps down it. `pushState` adds a place to that list without loading anything, so on each touch the game lays up to three spare ones. When Back steps down onto one, the browser says so with `popstate`. `use()` then closes the open screen and answers yes, so nothing more happens. When there was nothing to close it answers no, and the game steps past the spares and leaves. There are several spares because Chrome skips a place that was added without a touch, so Back can't put one back by itself.
