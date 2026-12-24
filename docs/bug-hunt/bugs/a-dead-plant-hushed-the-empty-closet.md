While the pots were being built, a dead plant left standing silenced the night's words about seeds still in the packet, even with one pot. They are said again.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 93907d150596
Title: A dead plant hushed the words about the seeds
Page: growing

## What was broken

```diff
@@ DayModel.cpp @@
- const bool bAnyPlanted = std::any_of(Pots.begin(), Pots.end(), [](const FPot& Pot) { return Pot.bPlanted; });
```

`bPlanted` says there is a plant in the pot, and a dead one is still there. So a pot with a dead plant counted as growing, and nothing was said about the seeds.

## What fixed it

```diff
@@ DayModel.cpp @@
+ const bool bAnyPlanted = std::any_of(Pots.begin(), Pots.end(), [](const FPot& Pot) { return !NoPlant(Pot); }); // a dead one isn't growing
```

`NoPlant` is true for an empty pot and for a dead plant alike, and `!` turns it round: only a living plant counts.
