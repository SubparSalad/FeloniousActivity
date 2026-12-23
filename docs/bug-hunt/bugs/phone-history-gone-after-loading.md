The phone forgot after loading. Open orders came back, but texts you had already answered, the rent reminder and "rent taken" were gone, and nothing remembered which texts you had read. They were sent once and never saved. Now there is a log of the phone's texts, which of them were read and how each order ended, and the save keeps it, each order together with its text. The phone isn't in the Unreal game yet: it will be built on this log.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/224
Commit: b2c7634d93bb, 9713f1746196
Title: The phone forgot its texts when you loaded
Page: saves-lost

## What was broken

```diff
@@ EconomyComponent.cpp @@
  for (const FEconomyEvent& Event : Events)
  {
!     OnEconomyEvent.Broadcast(Event);
  }
```

This is how the game says that something happened: a customer texted, or the rent was taken. `for` goes through the news one by one, and `Broadcast` calls each piece out, once, to whoever is listening right then. The phone was meant to show a text when it heard one called out. But nobody wrote any of it down. After loading, nothing is called out again, so all that a phone could still find was the orders that were open.

## What fixed it

```diff
@@ PhoneLog.h @@
+ // Everything the phone remembers. Server only, and saved whole.
+ struct FLog
+ {
+     std::vector<FText> Texts;    // oldest first
+     std::vector<FText> OnTheWay; // written, and not there yet: nobody sees these
+     std::vector<FCard> Cards;    // the open orders, and the ended ones that a text is still about
+ };
```

A `struct` keeps several things together under one name, and a `std::vector` is a list. So this is the phone's memory: the texts that came, those that are still on their way, and a card for each order. Each text also remembers whether you read it, and each card how its order ended.

```diff
@@ PhoneSaveSections.cpp @@
+ FSection WritePhone(const PhoneSim::FLog& Log)
+ {
+     return WriteSectionWith(PhoneVersion, Log, …);
+ }
```

`WritePhone` turns that memory into a part of the save, and `ReadPhone` turns it back. An older save has no such part. Its open orders each get a card, and the older texts are gone. The phone itself still has to be built in Unreal: it gets this memory from its first day.

```diff
@@ EconomyComponent.cpp @@
+ // Whatever is saved by those who hear of this change below is saved with it, as one action. The
+ // phone's log writes an order's text down that way, so a crash can't keep one and lose the other.
+ FSaveActionScope SaveAction(USaveGameSubsystem::Get(this));
```

The order is saved by the money side and its text by the phone, one after the other. Had the game crashed between the two, the order would have come back without its text. While a `SaveAction` exists, everything that wants to be saved waits, and then goes to the disk in one go.
