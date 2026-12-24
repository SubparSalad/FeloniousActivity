With the closet lamp off, the light timer looks brighter than everything around it.

Now with the lamp off the timer is dimmed to suit the dark closet, and can still be found and tapped.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/405
Commit: 6c96fd6e23d7
Title: The lamp timer glowed in the dark closet
Page: browser-controls

## What was broken

```diff
@@ closet.js @@
  root.classList.toggle('door-shut', !view.closet.opened);
```

The closet you see is rendered pictures, with a few things drawn over them as flat shapes. The pictures get dark when
the lamp goes off. The timer is one of the flat shapes, and nothing ever told it: it kept its daylight cream color.

## What fixed it

```diff
@@ closet.js @@
+       const timer = root.querySelector('[data-part="timer"]');
+       const dim = lamp.on ? 'none' : 'url(#closet-unlit)';
+       if (timer && timer.getAttribute('filter') !== dim) timer.setAttribute('filter', dim);
```

`querySelector` finds the timer in the drawing. `if (timer && …)` means "only if there is one, and only if it needs
changing", since this runs ten times a second. A `filter` changes a shape's colors as it is drawn. `closet-unlit` turns each color into about a fifth of
itself plus a little gray, so the cream box goes dim and the near-black cord stays as it was. `lamp.on ? a : b` picks
`a` when the lamp is on and `b` when it is off.
