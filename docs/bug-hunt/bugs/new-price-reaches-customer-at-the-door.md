The price page says "Applies to the next knock", but a new price also counted for the customer who was already
standing at the door. Somebody who was told $70 was asked for $210, and walked away. Now the price is fixed as
they knock: the order card and the door keep showing it, and a new price starts with the next knock.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Commit: fce2af0a5b5b
Title: A new price reached the customer already at the door
Page: browser-runs

## What was broken

```diff
@@ EconomyModel.cpp @@
- Order->AskPrice = BagPrice(Economy.PricePerGram, Grams);
```

This ran when you offered the bag. `Economy.PricePerGram` is whatever the phone says at that moment, so changing
it with somebody at the door changed what they were asked for. The order card worked its price out the same
way, from the phone's number, every time it was drawn.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ Order.AskPrice = BagPrice(Economy.PricePerGram, Setup.PackageSizes[static_cast<size_t>(Order.Package)].Grams);
  …
+ if (Order->AskPrice <= 0) // a save from before the price was fixed at the knock
+ {
+     Order->AskPrice = BagPrice(Economy.PricePerGram, Grams);
+ }
```

The first line now runs as the knock happens, and writes the price on the order. When you offer the bag, the game
only works a price out if the order has none (`<= 0`), which is the case for a game saved before this fix. The
page reads the same written price for the order card, so what you're shown and what they pay agree.
