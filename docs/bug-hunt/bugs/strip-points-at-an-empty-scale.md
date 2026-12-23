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
+     const want = ui.rules.packages.find((p) => p.row === caller.package)?.grams || 0;
+     const weighable = view.scale.reading >= want - 0.05 || view.trays.some((t) => t.where === 'table' && t.grams > 0);
+     const jar = weighable ? null : stash();
+     return jar || goal('rush', `${who} is waiting. Weigh ${size}`, 'table', 'scale');
```

`want` is how many grams their bag holds. `weighable` is true when the pan already has that much (`reading` is what
the scale shows) or some tray on the table holds anything, which `some` asks. Then `jar` is `null`, which means
"nothing here", and the line says weigh, as before. Otherwise `stash()` gives the hint that fetches the jar. `||`
means "or else": the first answer that isn't empty wins.
