The phone let you say yes to an order you could not fill, with no word of it: a quarter with 5.8 g left, or two
quarters with 13.2 g. The customer then came for nothing, or got a short bag. Now the order's card says there
is not enough bud for it, counting the bags already promised to others, and Accept still works.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/246
Commit: eed34db33e75
Title: The phone let you promise bud you didn't have
Page: browser-runs

## What was broken

```diff
@@ phone.js @@
! const cannot = reasonText(ui.view.can.accept);
  const answer = texted
-   ? `<div class="pair"><button class="btn primary" data-act="accept" …
```

This code draws an order's card on the phone, with its Accept button. The only thing it asked first was `cannot`, the game's one reason to refuse, which is having nothing at all to sell. With any sealed bag, or enough bud for the smallest order, every order looked fine. It never compared this order's size with what you had, or counted what you had already promised.

## What fixed it

```diff
@@ goals.js @@
+ export function canFill({ bags, trays, scale, orders }, packages, order) {
+   const promised = orders.filter((o) => ['Accepted', 'AtDoor', 'Haggling'].includes(o.status));
  …
+   return [...promised, order].map((o) => grams(o.package)).sort((a, b) => b - a).every((want) => {
```

`canFill` is a new function that answers yes or no. It takes the orders you have already said yes to, adds this one, and works through them from the biggest down. Each needs a sealed bag that is big enough, or else enough bud on one tray and an empty baggie to put it in. `every` gives a yes only if no order is left out.

```diff
@@ phone.js @@
+ const short = texted && !cannot && !canFill(ui.view, ui.rules.packages, order);
+   ? `${short ? '<p class="small bad">Not enough bud for this one yet</p>' : ''}<div class="pair">…
```

`!` means "not" and `&&` means "and". So `short` is true when the order still waits for your answer, nothing else stops you, and `canFill` says no. The card then prints the warning above its buttons. Accept is not switched off, because you may have a plant to cut before the knock.
