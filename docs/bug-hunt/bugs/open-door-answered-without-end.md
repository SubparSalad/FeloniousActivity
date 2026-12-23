Opening the door to a customer who had already seen it open told the whole game that something had changed, although nothing had. A hallway that answers its open door every time something changes would have gone round in circles until the game crashed. Now only the first time counts as a change. Nobody ran into it: a test did, before that hallway is built.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 3e65c12ad4e7
Title: Opening the door twice could have sent the game round in circles
Page: people-and-words

## What was broken

```diff
@@ EconomyComponent.cpp @@
      const bool bAnswered = EconomySim::AnswerDoor(Model, Setup, OrderId, Events);
-     Publish(Events);
```

`AnswerDoor` opens the door to a customer and answers yes or no, which is what a `bool` holds. It is no when they had already seen the door open, because then nothing changes. `Publish` tells the whole game that something on the money side changed, and here it ran every time, also after a no. Now think of a hallway that opens to whoever is there each time it hears of a change: it opens, hears of a change, opens again, and never gets to the end.

## What fixed it

```diff
@@ EconomyComponent.cpp @@
+     if (bAnswered)
+     {
+         Publish(Events); // only then: a room that answers its open door on every On View Changed would never be done
+     }
```

`if` runs what is between its curly brackets only when the answer was yes. The first opening is a change and everybody hears of it. The second one isn't, so it is quiet, and the circle stops there.
