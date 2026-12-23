In versions one and two of the demo, a regular who knocked and got no answer left without a word. Their text for that moment was already written, but the selling code never asked for it. Now they send it, while someone you send away, or who leaves in the middle of a haggle, still says nothing. It was fixed before either version could be played.

Found: 2026-12-21
Fixed: 2026-12-21
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/65
Commit: b5f482456f24
Title: A regular who got no answer at the door left without a word
Page: people-and-words

## What was broken

```diff
@@ EconomyModel.cpp @@
  const bool bNeverOpened = Order.Status == EOrderStatus::AtDoor;

- OutEvents.push_back(EventFor(Economy, Order, EEventType::VisitorLeft, ELine::None));
```

This runs when somebody's wait at your door runs out, while they're still knocking or halfway through a haggle. It adds an event to the game's list, saying a visitor left, and the last part says which line of text goes with it. `ELine::None` means no line at all. `==` asks whether two things are the same, so the code had already noted in `bNeverOpened` whether they were still `AtDoor`, waiting outside with no haggle begun. It didn't use that note here.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ OutEvents.push_back(EventFor(Economy, Order, EEventType::VisitorLeft,
+     bNeverOpened ? ELine::NoAnswer : ELine::None));

@@ EconomyDataRows.cpp @@
+ case ELine::NoAnswer:      return TEXT("NoAnswer");
```

`a ? b : c` means use `b` if `a` is true, and `c` if not. So somebody still waiting outside now asks for the `NoAnswer` text. The last line tells the game what that text is called in `DT_Barks`, the table of short lines. An automated test checks that every regular has one. The name `bNeverOpened` promised more than the code checked: if you opened the door and offered a bag that was too light, they stayed `AtDoor` and could later text that nobody answered, a second bug that was fixed the next day.
