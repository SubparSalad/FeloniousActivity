The goal strip only asks for a bag you can make. It used to say "Bag an eighth for Kai by 8:00 PM" with one gram left, for hours, and never mentioned that the quarter you already had could be handed over. Now it says "Hand Kai a quarter at 8:00 PM" then, or "Not enough bud for Kai at 8:00 PM" if there is nothing to give, and at the open door it sends you for the bag you have.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/280
Commit: e12a43b34ca2
Title: The strip asked for a bag you couldn't make
Page: browser-runs

## What was broken

```diff
@@ goals.js @@
- const spare = view.bags.map((b) => b.size);
- for (const order of accepted) {
-   const at = spare.indexOf(order.package);
-   if (at < 0) {
-     return goal('bag', `Bag ${sizeOf(ui, order.package)} for ${nameOf(ui, order.customer)} by …
```

This is the part that picks the strip's words when somebody is on their way. `spare` is a list of the sizes you have in bags. For each order it looks its size up in that list, and `indexOf` answers -1 when it isn't there. Everything below 0 then meant "so go and weigh one". It never asked whether there was enough bud left to weigh, and it only knew bags of exactly the right size, though a customer takes a bigger one too.

## What fixed it

```diff
@@ goals.js @@
+ const tray = near >= 0 ? near : fits(loose, want);
+ if (tray >= 0 && baggies > 0) {
+   loose[tray] -= want;
+   baggies -= 1;
+   ways.set(order.id, { tray: view.trays[tray] });
+   continue;
+ }
+ const bigger = fits(bags.map((b) => gramsOf(packages, b.size)), want);
+ if (bigger >= 0) ways.set(order.id, { bigger: bags.splice(bigger, 1)[0] });
```

The strip now works out how each order could be filled before it says anything. `fits` looks for the smallest thing that is big enough: first among the trays, by weight, then among the bags with more in them than was asked for. Whatever an order takes is subtracted, so two orders can't count on the same gram. An order that finds nothing gets no entry in `ways`, and the strip then says so instead of asking for it.
