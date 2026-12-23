In the long game, simulated players stopped delivering on foot whenever the neighbors were talking, although only trouble with the police was meant to stop that. Small bags could also fill an evening before bigger ones got a turn. Now talk among neighbors only means fewer callers, and small bags are the first to be turned down.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/129
Commit: 5609462216db
Title: Neighbors talking stopped every delivery on foot
Page: balance-tools

## What was broken

```diff
@@ LongGame.cpp @@
- double RunRoom() … (Quiet() ? 0.0 : World.Get("FootDoors")) …

- QuietUntil = std::max(QuietUntil, Day + 2);

- bool bTake = Taken < … CrewRoom() && Stock() - Promised >= Grams;
```

`Quiet()` is true while there is talk, and on foot it meant no doors at all. Neighbors gossiping and a whisper that police were asking around both wrote the same note, `QuietUntil`, so gossip alone kept a walker home. `bTake` says yes or no to a text. It asked whether there was room and enough stock, never whether a bigger order deserved the place more.

## What fixed it

```diff
@@ LongGame.cpp @@
+ double RunRoom() … (LyingLow() ? 0.0 : World.Get("FootDoors")) …

+ LowUntil = std::max(LowUntil, Day + 2);

+ bool bTake = Taken < … && bWorth && Stock() - Promised >= Grams;
```

Trouble with the police (that whisper, or an arrest) has a note of its own now, `LowUntil`, and only that one stops the walking. `bWorth` comes from a new function that counts recent texts by bag size, and says no to a size when bigger orders alone would fill the evening. Gossip at an address the player doesn't live at no longer counts either.
