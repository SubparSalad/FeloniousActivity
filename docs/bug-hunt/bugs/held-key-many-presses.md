A key held down counted as many presses: holding Enter on the mattress went to sleep, then quit to the title, then continued the run. Now a held Enter or Space is one press. On the mattress and the cash jar, keeping it down long enough still works as a hold.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/217
Commit: 8a9b8d22eef3
Title: Holding a key down counted as many presses
Page: browser-controls

## What was broken

```diff
@@ room.js @@
! host.addEventListener('keydown', (event) => {
!   if (event.key !== 'Enter' && event.key !== ' ') return;

-   if (thing.mode === 'hold' || thing.mode === 'pour') pressToggle(thing);
```

`keydown` is the browser saying that a key went down. Keep the key down and it says so again and again, many times a second. This code never asked whether a press was one of those repeats. From the keyboard, a hold is one press and then a second, so on the mattress the first repeat counted as the second press and you went to sleep. The repeats then went on pressing buttons on each card that opened.

## What fixed it

```diff
@@ room.js @@
+ host.addEventListener('keyup', () => clearTimeout(keyHold));

+   if (event.repeat) return; // a key held down is one press, not one for every repeat

+     keyHold = setTimeout(() => { … pressToggle(thing); }, …);

@@ main.js @@
+ if (event.repeat && … && event.target.closest('button')) event.preventDefault();
```

`event.repeat` is true for every `keydown` after the first, so `return` leaves before a repeat can do anything. The buttons on the cards are the browser's own, and `preventDefault` stops it from clicking one again for a repeat. On something in the room a key can still be held: `setTimeout` waits as long as the hold lasts and then makes the second press, unless you let go first and `keyup` cancels it. The scale's Hold to seal button has no such wait, so with a key it still takes two presses.
