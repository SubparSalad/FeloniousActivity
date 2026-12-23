The first time you touched a new game, the shut closet turned see-through for about a third of a second: the lamp, the
shelf and the pot showed through its door while the rendered pictures took over from the flat drawing. What is behind the
shut door now goes at once, and only the door, its frame and the wall fade.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/334
Commit: 56ff93a2a8c5
Title: The shut closet turned see-through for a moment
Page: browser-controls

## What was broken

```diff
@@ closet.css @@
! .pictures-in [data-part="shelf"],
! .pictures-in [data-part="lamp"],
! .pictures-in [data-part="door"],
  …
!   opacity: 0;
!   transition: opacity 0.38s ease;
```

The game starts out showing a flat drawing of the closet, and the rendered pictures arrive at your first touch. The drawing then fades away over the pictures. This is the stylesheet that does it. `opacity` says how solid something looks, from 1 (solid) to 0 (invisible), and `transition` makes the change from 1 to 0 take 0.38 seconds.

The rule names each part of the drawing, so each part fades **by itself**. The shelf, the lamp and the pot are drawn first and the door is drawn on top of them. While everything was solid, the door hid them. Halfway through the fade the door was half see-through, and so were the things under it, so you could see them through it.

## What fixed it

```diff
@@ closet.js @@
+ root.classList.toggle('door-shut', !view.closet.opened);
  …
+         <g data-inside><rect x="96" y="${CEILING}" width="246" height="${FLOOR - CEILING}" fill="url(#closet-back)"/>
+         <path d="M96 ${FLOOR} L120 462 H320 L342 ${FLOOR} Z" fill="#23211d"/></g>
```

```diff
@@ closet.css @@
+ .door-shut.pictures-in [data-inside],
  …
+ .door-shut.pictures-in [data-part="shelf"],
+ .door-shut.pictures-in [data-part="lamp"],
  …
+   visibility: hidden;
```

The first line puts the label `door-shut` on the drawing while the closet is shut and takes it off when it's open. `!` means "not", so `!view.closet.opened` is "the closet is not opened".

The new rule applies only when the drawing has both labels: the door is shut **and** the fade is running (`.door-shut.pictures-in`, written with no space between them). `visibility: hidden` takes a part away at once, with no fading, so there is nothing left under the door to show through. The dark back wall and floor inside the closet were drawn in the same part as the door's frame, which still has to fade. They now have a mark of their own, `data-inside`, so the rule can take away just those.

With the door open there is no `door-shut` label, and everything fades as it did before. A new test reads which parts `closet.js` draws under the door, and fails if the rule leaves out one that is inside the closet.
