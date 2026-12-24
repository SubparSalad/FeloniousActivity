On a small phone, with the lamp pulled low on a run that has the timer, the timer's **Set** button lay over the words of the lamp's height tag. The tag now stops above it.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 14be6aa0b9b4
Title: The timer's Set button covered the lamp tag
Page: browser-controls

## What was broken

```diff
@@ lamptag.js @@
! y: Math.round(over ? lampY - OVER : Math.max(HIGHEST, lampY - TAG.high / 2)),
```

`y` is how far down the screen the tag is drawn. Over the lamp it was always a fixed distance above it, so a lamp pulled low took the tag down to where the timer's **Set** button is.

## What fixed it

```diff
@@ lamptag.js @@
+ const hung = view.dial ? Math.min(lampY - OVER, OVER_TIMER) : lampY - OVER;
```

`view.dial` is only there when the run has a timer. `Math.min` picks the smaller of two numbers, and a smaller `y` is higher up, so the tag follows the lamp down and then stops above the button. The first check missed it because no saved game used for it had both a timer and a low lamp.
