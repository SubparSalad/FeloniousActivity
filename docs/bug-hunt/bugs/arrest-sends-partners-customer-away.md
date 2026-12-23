With two players, one player's arrest was done to the whole room: it sent away the customer the other player was serving and cancelled tonight's order, though somebody was still home. Now, when the rules are told somebody is still home, the customer at the door or haggling stays, and so do today's orders that were already texted, and those customers aren't scared off. An arrest before the day's texts go out still costs that day's orders, because every regular holds off while somebody is inside. The jar, the bags, the regulars who hold off and the rent are still shared and still taken or changed as before: who pays for an arrest is an open choice in the multiplayer plan. Co-op with arrests comes with stage 3.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/255
Commit: 370afc405caf, 06eb795f263b
Title: One player's arrest sent away the other player's customer
Page: police

## What was broken

```diff
@@ CaughtKeeps.cpp @@
  Economy.Orders.erase(std::remove_if(Economy.Orders.begin(), Economy.Orders.end(),
-   [Customer](const EconomySim::FOrder& Order) { return Order.Customer == Customer; }), …
  …
- Economy.Orders.clear();
```

An order is the game's note of somebody who has texted, is coming over or stands at the door. After an arrest, some regulars are scared off, and the first piece removed every order of each of them (`==` asks whether two things are the same). `clear` then emptied the whole list once somebody was taken inside. Neither line could ask whether anybody was still at home, because nothing told this code about a second player.

## What fixed it

```diff
@@ CaughtKeeps.cpp @@
+ const bool bAtTheDoor = Order.Status == EOrderStatus::AtDoor || Order.Status == EOrderStatus::Haggling;
+ const bool bTonight = (Order.Status == EOrderStatus::Texted || Order.Status == EOrderStatus::Accepted)
+   && CaseSim::DayOf(Order.VisitMinute) <= CaseSim::DayOf(Has.Economy->Minute);
+ return Has.bSomebodyStillHome && (bAtTheDoor || bTonight);
  …
+ Economy.Orders.erase(std::remove_if(Economy.Orders.begin(), Economy.Orders.end(),
+   [&Has](const EconomySim::FOrder& Order) { return !StaysForWhoeverIsHome(Has, Order); }), …
```

`bSomebodyStillHome` is a new yes or no note that says another player was not arrested. The first four lines are the new question asked about each order. It stays when somebody is home (`&&` means "and") and its customer is at the door, haggling, or expected today (`||` means "or"). `remove_if` now removes only the orders that don't stay, because `!` means "not". The removal for scared-off regulars asks the same question.

```diff
@@ CaughtKeeps.cpp @@
+ else if (!Regular.bElsewhere && !IsServedByWhoeverIsHome(Has, static_cast<int>(Index))) // …
```

A second change, in the same pull request, was about who gets scared. Keeping the order was not enough, as the same customer could still stop texting and say goodbye while standing at the other player's door. Now anybody with an order that stays is left off the list of people to scare. An automated test arrests one player with a partner at home, then serves the customers who stayed. Nothing in the game sets the new note yet.
