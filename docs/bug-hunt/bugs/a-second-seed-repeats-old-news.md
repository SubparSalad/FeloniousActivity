Planting a second seed made the game bring up the first plant's old stretching or burnt tips again, as if they were new. Planting beside another plant now changes nothing that is said about it.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 5f47eecdd506
Title: A second seed made the first plant's old trouble news again
Page: growing

## What was broken

```diff
@@ Game.cpp @@
  R.Seeds[Row] -= 1;
! DaySim::SeedPlanted(R.Today);
```

`SeedPlanted` forgets how burnt and stretched the plant was, so a new plant starts fresh. With several pots, it forgot that for the plants still standing too.

## What fixed it

```diff
@@ Game.cpp @@
+ if (std::none_of(R.Pots.begin(), R.Pots.end(), [&InPot](const FRunPot& Any) { return &Any != &InPot && Any.bPlanted; }))
+ {
+   DaySim::SeedPlanted(R.Today);
+ }
```

`none_of` asks whether no other pot has a plant. Only then is the old news forgotten.
