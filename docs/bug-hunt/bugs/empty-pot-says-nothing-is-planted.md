With a plant growing in one pot and another pot empty, the night's words said your seeds were still in the packet. They now speak of an empty closet only when every pot is empty.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 5f47eecdd506
Title: An empty pot spoke as if nothing was planted
Page: growing

## What was broken

```diff
@@ DayModel.cpp @@
  for (std::size_t Index = 0; Index < Pots.size() && Index < Strains.size(); ++Index)
  {
!   const EPlantLine Line = PlantLine(Today, Pots[Index], Strains[Index], Rules, Lamp, bFeedBurnLine);
```

Each pot is asked what it has to say, and the most pressing answer wins. An empty pot answers "nothing is planted", which beat a healthy plant's "nothing to report".

## What fixed it

```diff
@@ DayModel.cpp @@
+ if (bAnyPlanted && Line == EPlantLine::NothingPlanted)
+ {
+   Line = EPlantLine::None; // an empty pot beside a growing plant is nothing to say
+ }
```

`bAnyPlanted` is true when any pot has a living plant. Then an empty pot's answer is changed to "nothing to report" before the answers are compared.
