A save with seeded buds in the second or third pot wasn't marked as needing a game that knows seeds, so an older copy of the page could open it and lose them. It is now marked, whichever pot they are in.

Found: 2026-12-24
Fixed: 2026-12-24
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 5f47eecdd506
Title: Seeds in a second pot's buds weren't marked in the save
Page: saves-lost

## What was broken

```diff
@@ GameSave.cpp @@
- Out[{ ExtrasType, "" }] = SaveSim::FinishSection(R.Closet.LampOnHour != R.Closet.LampOffHour || R.ThePot().Genes.bSeeded ? ExtrasVersion
```

The number written at the front of this part of the save tells an older game whether it can open it. `ThePot()` is the first pot, so seeds in the others didn't count.

## What fixed it

```diff
@@ GameSave.cpp @@
+ Out[{ ExtrasType, "" }] = SaveSim::FinishSection(R.Closet.LampOnHour != R.Closet.LampOffHour || std::any_of(R.Pots.begin(), R.Pots.end(), [](const FRunPot& Any) { return Any.Genes.bSeeded; }) ? ExtrasVersion
```

`any_of` looks through every pot and says yes if one of them has seeds.
