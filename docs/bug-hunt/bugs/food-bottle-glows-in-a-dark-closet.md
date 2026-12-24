With the closet lamp off, the plant food bottle keeps its bright green and cream and stands out from the dark around
it, the way the light timer did.

Now with the lamp off the bottle is dimmed to suit the dark closet, and can still be found and picked up.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: f20d4eb263da
Title: The plant food bottle glowed in the dark closet
Page: browser-controls

## What was broken

```diff
@@ parts/feed.js @@
  paint(root, 'food', there, () => (there ? `<g transform="translate(${AT.x} ${AT.y})">${bottle()}</g>` : ''));
```

The closet you see is rendered pictures, with a few things drawn over them as flat shapes. The pictures get dark when
the lamp goes off. The bottle is one of the flat shapes, and this line only said whether to draw it, never how bright:
it kept its daylight colors.

## What fixed it

```diff
@@ parts/feed.js @@
+         const shelved = root.querySelector('[data-part="food"]');
+         const dim = view.lamp.on === false ? 'url(#closet-unlit)' : 'none';
+         if (shelved && shelved.getAttribute('filter') !== dim) shelved.setAttribute('filter', dim);
```

`querySelector` finds the bottle's group in the drawing. A `filter` changes a shape's colors as it is drawn, and
`closet-unlit` is the one the closet's drawing already holds for the timer: each color becomes about a fifth of
itself plus a little gray. `a === b ? x : y` picks `x` when the two are the same and `y` when they are not.
`if (shelved && …)` means "only if there is one, and only if it needs changing", since this runs ten times a second.
