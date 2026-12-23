Quit with a customer at your door, load again, and the hallway would have been empty: the order was still open, but the knock is announced once, when it happens, and the figure outside was to be put there by that knock alone. Now the game can say at any moment who is standing at the door, since when and with what hello, and the hallway follows that list. Whoever was there when you quit is there again, once, without knocking anew, and can still be sold to. The figure itself isn't built yet: the build guide now makes it follow the list.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/224
Commit: 3e65c12ad4e7
Title: A customer at the door would have vanished when you loaded
Page: saves-lost

## What was broken

```diff
@@ EconomyModel.cpp @@
  case EOrderStatus::Accepted:
  {
      Order.Status = EOrderStatus::AtDoor;
  …
      FEvent Event = EventFor(Economy, Setup, Order, EEventType::VisitorArrived, ELine::DoorHello);
  …
!     OutEvents.push_back(Event);
```

This runs at the minute a customer comes. It writes on their order that they are at the door, and `push_back` puts a piece of news on a list: a visitor arrived, and this is their hello. The plan for the hallway was to put a figure there when that news came. The order is kept in the save. News isn't, because it is sent once and then it's over. So after loading, the order said "at the door", no news came, and nobody would have stood there. Hearing about something when it happens isn't the same as knowing how things are.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+     for (const FOrder& Order : Economy.Orders)
+     {
+         if ((Order.Status != EOrderStatus::AtDoor && Order.Status != EOrderStatus::Haggling)
  …
+         FEvent Knock = EventFor(Economy, Setup, Order, EEventType::VisitorArrived, ELine::DoorHello);
  …
+         Knocks.push_back(Knock);
```

This is part of `VisitorsAtDoor`, a new function that can be asked at any moment. `for` goes through all the orders. Whoever is neither at the door nor haggling is passed over: `!=` means "is not" and `&&` means "and". For everybody else it makes the news of their knock again, with who they are, since when they are there and their hello. The hallway asks it when the game starts and after every change, and shows exactly the people on that list. The news itself only plays the sound of the knock.
