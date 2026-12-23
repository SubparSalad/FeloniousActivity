A text for a bag you already have on the table no longer says "Not enough bud for this one yet". It used to when you had also said yes to a bigger order that you couldn't fill.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/280
Commit: e12a43b34ca2
Title: "Not enough bud" for a bag on the table
Page: browser-runs

## What was broken

```diff
@@ goals.js @@
- return [...promised, order].map((o) => grams(o.package)).sort((a, b) => b - a).every((want) => {
    …
-   if (tray < 0 || baggies < 1) return false;
```

To know whether a new order can be filled, the page hands out your bags and buds on paper: to everybody you said yes to and to the new customer, the biggest order first. `every` asks whether all of them got something, and stops at the first "no". So one promise that couldn't be kept made the whole answer "no", for every other text as well.

## What fixed it

```diff
@@ goals.js @@
+ const kept = filled(promised);
+ const both = filled([...promised, order]);
+ return both.includes(order) && kept.every((one) => both.includes(one));
```

`filled` hands things out the same way, but gives back the list of orders that got something, and passes over those that can't. It runs twice, without the new order and with it. The answer is yes when the new one gets something and nobody loses out who would have been served before.
