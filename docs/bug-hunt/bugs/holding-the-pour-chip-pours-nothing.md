Every label in the room is a button now: pressing the words does the same as pressing the thing they are on. "Hold to pour", "Pick up", "Fill the pot", "Weigh and bag" and "Sleep until morning" looked like buttons, but only the drawing beside them worked. Somebody playing for the first time lost 5 of 12 presses to that before the first seed was in. The label over the scale also moved aside, so it no longer lies on a fresh harvest.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Commit: 11c134ec2c37
Title: The words on things were not buttons
Page: browser-controls

## What was broken

```diff
@@ room.js @@
  const hots = el('g', { class: 'hots' }, svg);
! const chips = el('g', { class: 'chips', 'pointer-events': 'none' }, svg);
```

The room is drawn in layers. `hots` holds an invisible touch area for every thing you can use, and `chips` holds the dark labels with the words. `pointer-events: none` means "let every touch go through", and it was put on the labels on purpose: a label must not get in the way of the thing behind it. The mistake was to think of a label as only a sign. It has round corners, a dark face and a verb, so everybody takes it for a button, and most of the time there was nothing behind it to catch the touch.

## What fixed it

```diff
@@ room.js @@
+ const words = el('g', { class: 'words', 'aria-hidden': 'true' }, svg);

+ if (!area) area = el('rect', { class: 'word', 'data-thing': thing.id }, part.words);
```

There is a new layer, `words`, on top of the touch areas. For every label it holds an invisible rectangle of the same size and a little more. `data-thing` is the name of the thing the label belongs to, and the room already looks for that name wherever a finger comes down. So the rectangle needs no rules of its own: tapping, holding and dragging the words all work as they do on the thing.

```diff
@@ room.js @@
+ if (gapX >= gapY) padX = Math.min(padX, Math.max(0, gapX / 2));
+ else padY = Math.min(padY, Math.max(0, gapY / 2));
```

Two labels can stand close together. Each one's rectangle then stops half way to the other, so a finger between them always gets the nearer one.
