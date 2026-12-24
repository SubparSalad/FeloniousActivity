The top bud of a flowering or ripe plant in the closet drew as separate balls floating above the stem, with gaps of wall
between them, instead of one bud. It was the plain drawing, which shows until the closet's pictures have loaded and on a
phone that can't show them. Now it is one solid bud, and so are the small side buds.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/427
Commit: beeea5b5ee19
Title: The ripe top bud drew as balls floating above the plant
Page: browser-controls

## What was broken

```diff
@@ plant.js @@
  const count = Math.max(2, Math.round(length / Math.max(3, width * 0.55)));
  …
    const r = (width / 2) * lerp(1, 0.5, t) * (0.9 + random() * 0.2);
    shapes += `<ellipse cx="${f1(cx)}" cy="${f1(cy)}" rx="${f1(r)}" ry="${f1(r * 0.82)}"/>`;
  …
- let out = `<g fill="${base}" stroke="${shade}" stroke-width="0.7">${shapes}</g>`;
```

A bud is drawn as a row of ovals, one for each calyx, the little pod a bud is made of. `count` is how many ovals there are, and it was picked from the bud's widest `width`, so they sit a bit more than half a width apart. `t` runs from 0 at the bottom of the bud to 1 at the top, and `lerp(1, 0.5, t)` shrinks each oval to half size on the way up. The spacing stayed the same while the ovals got smaller, so near the top they no longer reached each other and the wall showed through.

## What fixed it

```diff
@@ plant.js @@
+ const low = width * 0.36;
+ const high = width * 0.18;
+ const core = `<path class="bud-core" d="M${point(0, low)}Q…Z"/>`;
+ let out = `<g fill="${base}" stroke="${shade}" stroke-width="1.4">${core}${shapes}</g><g fill="${base}">${core}${shapes}</g>`;
```

`core` is one long shape under the ovals, `low` wide each way at the bottom and `high` at the top, with a rounded tip. In a drawing like this a `path` is a line with instructions: `M` puts the pen down, `Q` draws a curve and `Z` closes the shape. Because the core runs the whole length, there is nothing to see through.

Then the shapes are drawn twice. The first pass gives each one a thick outline. The second pass paints the same shapes on top without one, which covers every line that was inside the bud and leaves only the outside edge. A short curve under each oval (`creases` in the code) keeps the bud looking bumpy.

The check in `plain-plant.test.mjs` walks from the middle of each oval to the middle of the next and fails if any step is outside every filled shape.
