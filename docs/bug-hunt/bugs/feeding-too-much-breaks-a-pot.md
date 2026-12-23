The game accepted any amount of feed. Feeding a plant an enormous amount twice made its feed infinite, the next
big watering turned it into not a number, and the save then refused the pot. Soil now holds at most a set amount
of food, far more than it takes to burn a plant, so no feeding can break a pot or its save.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: f644c0338e26
Title: Feeding a huge amount broke the pot's save
Page: growing

## What was broken

```diff
@@ PlantModel.cpp @@
- Plant.Feed += AtLeast(Amount, 0.f);
```

`Feed` adds plant food to the soil. `AtLeast(Amount, 0.f)` stops anybody from taking food out with a negative
number, but nothing stopped a huge one. A computer's decimal numbers have a top, and past it they turn into
"infinity", which later sums turn into "not a number".

## What fixed it

```diff
@@ PlantModel.h @@
+ inline constexpr float MostSoilFood = 10.f;
@@ PlantModel.cpp @@
+ Plant.Feed = Smaller(Plant.Feed + AtLeast(Amount, 0.f), MostSoilFood);
```

`MostSoilFood` is the most food the soil can hold: ten times what a plant needs before its tips burn. `Smaller`
picks the lower of the two numbers, so the total can't pass that top. The hourly eating line uses the same top,
so an old save with a huge number comes back into range within an hour.
