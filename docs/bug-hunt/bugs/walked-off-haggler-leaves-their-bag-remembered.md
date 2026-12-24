When a customer who was haggling gave up and left, the game went on remembering the bag you had held out to them, so
later lines about customers could name that bag's bud. The bag is now forgotten as they leave.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/feloniousactivity/pull/403
Commit: 4492e7559a22
Title: A customer who walked off left their bag on your mind
Page: browser-runs

## What was broken

```diff
@@ Game.cpp @@
  EconomySim::AdvanceTo(R.Economy, Setup(), Minute, Events);
  Handle(Events);
```

`AdvanceTo` moves the clock on, and everything that happens in that time comes back in `Events`, a customer giving up
included. `Handle` tells you about each one. The game also keeps `R.OfferedBag`, the number of the bag in a
haggling customer's hand, and nothing here set it back to 0 when they left on their own.

## What fixed it

```diff
@@ Game.cpp @@
+ if (R.OfferedBag != 0 && std::none_of(R.Economy.Orders.begin(), R.Economy.Orders.end(),
+ 	[](const EconomySim::FOrder& Order) { return Order.Status == EconomySim::EOrderStatus::Haggling; }))
+ {
+ 	... SettleBag(...);
+ }
```

`std::none_of` answers yes when not one item in a list passes a test, here "is this order still haggling?". If a bag
is remembered but nobody is haggling, `SettleBag` sets `R.OfferedBag` back to 0, and takes the bag off the table if
the wait ended in a sale. It came with the haggling work, and a test now guards it:
`Tools/prototype/build/lamp-and-bag.test.mjs`.
