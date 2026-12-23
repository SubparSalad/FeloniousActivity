If you opened the door to a customer and left them standing there, the game rules still had them text that nobody answered. The browser prototype, the only version anybody could play then, hid that text by itself, so nobody saw it there. Now the rules know the door was opened, and somebody who has seen you leaves without that text.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/111
Commit: 774afc0945d1
Title: The rules took an opened door for one nobody answered
Page: people-and-words

## What was broken

```diff
@@ EconomyModel.cpp @@
- const bool bNeverOpened = Order.Status == EOrderStatus::AtDoor;
  …
  OutEvents.push_back(… EEventType::VisitorLeft,
      bNeverOpened ? ELine::NoAnswer : ELine::None));
```

This runs when somebody at your door gives up and goes. `Status` is how far their order has got, and `AtDoor` means they're waiting outside. The code took that to mean nobody had ever opened the door, but if you opened it and sold nothing, say with a bag that was too light, the order stayed `AtDoor`. In the last line, `? :` picks the first of two things when the answer is yes and the second when it is no. Here `bNeverOpened` was yes, so the rules picked the "nobody answered" text.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ Order.bDoorAnswered = true;
  …
+ const bool bHaggling = Order.Status == EOrderStatus::Haggling;
+ const bool bNeverOpened = !bHaggling && !Order.bDoorAnswered;

@@ EconomyModel.h @@
+ bool AnswerDoor(FEconomy& Economy, … FEvents& OutEvents);
```

`bDoorAnswered` is a yes or no note on each order that says you have opened the door to them. `!` means "not" and `&&` means "and", so "never opened" now means there is no haggle going on and the note isn't set. `AnswerDoor` is a new step for the game to run as soon as the door opens. It writes the note, and offering a bag now writes it too. Before, only the trust rules of later demo versions ever wrote it.
