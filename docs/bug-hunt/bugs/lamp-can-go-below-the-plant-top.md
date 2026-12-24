The grow lamp could be dragged down past the top of the plant, and the game then gave the gap between them as less
than nothing, as if the lamp hung inside the plant. The lamp now stops on top of the plant, and a plant that grows
up into it reads a gap of 0 cm.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/feloniousactivity/pull/426
Commit: 3bee33eb51a8
Title: The grow lamp could be pushed down inside the plant
Page: browser-controls

## What was broken

```diff
@@ Game.cpp @@
- R.LampCm = static_cast<float>(std::clamp(Height, W.Tune("LampMinCm"), W.Tune("LampMaxCm")));
```

This line takes the height you asked for and writes it down as the lamp's height. `std::clamp(value, low, high)` hands
back the value, but never less than `low` or more than `high`. Both ends here belong to the lamp's chain. Nothing on
the line knows how tall the plant is, so a lamp at 25 cm was accepted over a plant of 55 cm.

## What fixed it

```diff
@@ Game.cpp @@
+ R.LampCm = static_cast<float>(std::clamp(std::max(Height, static_cast<double>(PlantHeight())), W.Tune("LampMinCm"), W.Tune("LampMaxCm")));
```

`std::max(a, b)` picks the larger of two numbers, so the height you asked for is first lifted to the plant's height if
it was below it. An empty pot has height 0, which changes nothing. Only then are the chain's two ends applied, so a
plant taller than the chain still can't pull the lamp higher than it goes. The page's drag stops at the same place,
or the chain would tick on while your finger kept pulling.
