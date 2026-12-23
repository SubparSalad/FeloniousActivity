With two players, one sealed bag could be paid for twice. A customer who makes a counter-offer is remembered with the bag's numbers, not the bag, so the same bag could go to the next customer at the door while the first was still thinking, and both paid. Now no bag can be offered to anyone else until the waiting customer is answered. The bag itself is still shared: the game rules don't take it out of the room, so the Unreal hand-over, not built yet, must hold it while a customer thinks, as the browser game does.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/255
Commit: 370afc405caf
Title: One bag could be paid for by two customers
Page: growing

## What was broken

```diff
@@ EconomyModel.cpp @@
  if (Economy.bEvicted || Order == nullptr || Order->Status != EOrderStatus::AtDoor
    …
  {
    return EOfferResult::NotAtDoor;
  }
! OpenTo(Economy, Setup, *Order, OutEvents);
  …
  Order->Bag = Bag;
```

`OfferBag` runs when you hold out a bag to a customer. It checked that their order was at the door and then carried on. `Order->Bag = Bag` writes a copy of the bag's numbers, such as its weight and grade, onto the order, while the bag itself stays where it was. So while one customer was still haggling over it, another player could offer the same bag to the next one. The `!` line is where the question about that was missing.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ if (std::any_of(Economy.Orders.begin(), Economy.Orders.end(),
+   [OrderId](const FOrder& Other) { return Other.Id != OrderId && Other.Status == EOrderStatus::Haggling; }))
+ {
+   return EOfferResult::AnswerFirst;
+ }
```

`any_of` looks through all the orders for another one that is `Haggling`. `!=` means "is not", so your own order doesn't count. If there is one, `return` leaves with a new answer, `AnswerFirst`, and nothing changes. The rules can't tell bags apart, so they hold back every bag until that haggle is answered. The browser game understands the new answer too, and an automated test brings two customers to the door at once.
