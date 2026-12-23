You could open the door to a customer, leave them with nothing, and later get a text from them saying that nobody answered. Now somebody who has seen you leaves without that text.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/111
Commit: 774afc0945d1
Title: A customer who saw you texted that nobody answered
Page: door-and-phone

## What was broken

```diff
@@ EconomyModel.cpp @@
- const bool bNeverOpened = Order.Status == EOrderStatus::AtDoor;
  …
  OutEvents.push_back(… EEventType::VisitorLeft,
      bNeverOpened ? ELine::NoAnswer : ELine::None));
```

This runs when somebody at your door gives up and goes. `Status` is how far their order has got, and `AtDoor` means they're waiting outside. The code took that to mean nobody had ever opened the door, but if you opened it and sold nothing, say with a bag that was too light, the order stayed `AtDoor`. The last line uses `? :` to choose between two lines, the first one when the answer is yes. It was yes, so they texted that nobody answered.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ const bool bHaggling = Order.Status == EOrderStatus::Haggling;
+ const bool bNeverOpened = !bHaggling && !Order.bDoorAnswered;

@@ EconomyModel.h @@
+ bool AnswerDoor(FEconomy& Economy, … FEvents& OutEvents);
```

`bDoorAnswered` is a yes or no note on each order that says you have opened the door to them. `!` means "not" and `&&` means "and", so "never opened" now means there is no haggle going on and the note isn't set. `AnswerDoor` is a new step for the game to run as soon as the door opens, and it writes the note. Before, only the trust rules of later demo versions ever wrote it.
