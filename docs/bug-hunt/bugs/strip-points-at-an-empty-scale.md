With a customer at the door and nothing on the table to weigh, the line at the top said to weigh their bag and pointed
at the empty scale, while the product sat in the stash jar in the closet. Now it says to carry the jar to the table first.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/284
Commit: 161892541c98, 4dc0c112c852
Title: The strip pointed at an empty scale with a customer waiting
Page: browser-controls

## What was broken

```diff
@@ goals.js @@
!     return goal('rush', `${who} is waiting. Weigh ${size}`, 'table', 'scale');
```

`goal` makes the hint for the top line: what to say, and which thing to point at. When somebody is waiting and no bag
is ready, this answered "weigh it" every time. It took for granted that something was on the table to weigh, but the
harvest you start with sits in the stash jar in the closet until you carry it over.

## What fixed it

```diff
@@ goals.js @@
+     const way = waysToFill(view, ui.rules.packages, [asked, ...accepted]).get(asked.id);
+     if (way.tray?.where === 'closet') return carry();
+     if (way.tray) return goal('rush', `${who} is waiting. Weigh ${size}`, 'table', 'scale');
```

`waysToFill` works out what each customer's bag can come from: a bag that is already sealed, or a tray with enough in
it, counting what is on the scale. If the only tray that can fill it is still in the closet, `carry()` gives the hint
that fetches the jar. Otherwise the line says weigh, as before. The first fix for this bug asked the same question its
own way, and was replaced by this one when the two changes met.
