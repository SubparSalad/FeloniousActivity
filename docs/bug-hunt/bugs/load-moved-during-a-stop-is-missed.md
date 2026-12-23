During a traffic stop the rules look again at what you carry with every answer you give, instead of going by what was there when the lights came on. Twenty grams in a jacket were found in 500 of 500 stops; moved to the trunk after the first answer, in 140 of 500. Whether a player can reach the trunk during a stop is up to the room side, so this is written down for when it is built: either the stop remembers the load it began with, or moving things during a stop is itself seen. These are the traffic stops of the first update, which aren't in the game yet. Fixed by the stop remembering what you had when the officer arrived and going by that to its end.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 9101bbbf8234
Title: Moving product during a traffic stop hid it
Page: police

## What was broken

```diff
@@ RoadModel.cpp @@
- EResult Answer(FRoad& Road, const FData& Data, int Player, int Row, EReason Named, int Level, const FLoad& Load, FStopEnd& OutEnd)
```

`Answer` runs each time you reply to the officer. `Load` is the list of what you have with you and where it is, and the game had to hand over a fresh list with every reply. So the officer always went by where things were *now*. Move the bag from your jacket to the trunk between two questions, and the next list said the jacket was empty.

## What fixed it

```diff
@@ RoadModel.cpp @@
+ Stop.Load.At[Place] = { Clamp(Held.Grams, 0.f, MaxGrams), Clamp(Held.ProofGrams, 0.f, MaxGrams),

+ EResult Answer(FRoad& Road, const FData& Data, int Player, int Row, EReason Named, int Level, FStopEnd& OutEnd)

+ const FLoad Load = Stop.Load; // a copy: ending the stop clears it
```

The list is now written down once, in the stop itself, when the officer reaches your window. `Clamp` keeps a number between a lowest and a highest value, so a broken one can't get in. `Answer` no longer takes a list at all: it reads the one in the stop. Nothing you move afterwards can change it, because nobody asks again.
