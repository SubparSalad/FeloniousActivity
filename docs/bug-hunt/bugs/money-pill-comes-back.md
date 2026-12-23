The green "+$35" of a sale shows once. It used to pop up again whenever the goal strip came back into view, as if you had just been paid: after the pause screen, the phone, the scale and the next morning, and even in a new run. The money in the jar was always right.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/280
Commit: e12a43b34ca2
Title: The last sale's money popped up again
Page: browser-runs

## What was broken

```diff
@@ goals.js @@
! el.hidden = !goal;
- if (!goal) { settle(); return; }
```

A little animation, such as the green pill floating up, is started by giving the strip a class: a name that the style sheet has a rule for. The strip got the name `gain` at a sale and kept it. That did no harm while the strip was in view, because the animation plays once. But the strip is hidden behind every screen, and a browser starts the animations of a hidden part from the beginning when it comes back. With `gain` still on it, that meant the same pill again.

## What fixed it

```diff
@@ goals.js @@
+ const ONE_SHOTS = ['next', 'ticked', 'gain', 'paid'];

+ if (!goal) { settle(); el.classList.remove(...ONE_SHOTS); return; }
```

`ONE_SHOTS` lists every name that is only for a moment. When there is no goal to show, the strip hides, and now it takes all of them off first. It comes back with nothing left to play. The tick for a finished step and the jump of the sum had the same fault, and went the same way.
