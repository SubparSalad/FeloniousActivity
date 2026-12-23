A save edited by hand to give a ripe plant an impossible size made a pot that the game could no longer save:
within an hour its bud weight became a huge number below zero. Buds now grow from a size between nothing and
full, whatever the save says.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Commit: 6145e800d2a4
Title: An edited save could leave a pot that would not save again
Page: saves-damaged

## What was broken

```diff
@@ PlantModel.cpp @@
- Plant.BudGrams += … * Plant.Frame * BudCare * Creep * Hours / FloweringHours;
```

`Frame` is how big the plant has grown, from 0 (nothing) to 1 (full size). The game keeps it in that range while
the plant grows, but a ripe plant has stopped growing, so a wrong number from a file was used as it was. A size of
minus a million million made the buds "grow" backwards just as fast.

## What fixed it

```diff
@@ PlantModel.cpp @@
+ Plant.BudGrams += … * Clamp01(Plant.Frame) * BudCare * Creep * Hours / FloweringHours;
```

`Clamp01` squeezes a number into the range 0 to 1. Every plant the game grew itself is already in that range, so
nothing changes for them.
