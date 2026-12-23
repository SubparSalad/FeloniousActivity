A harvest could remember "burnt" as the worst thing that happened to a plant when a dry pot had stressed it
more, because a close lamp and too much food were both added up as burning. Now only the worse of the two
counts.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 9bec95d3fd79
Title: Two small burns could hide that a plant went thirsty
Page: growing

## What was broken

```diff
@@ PlantModel.cpp @@
- Count(Plant.Feed < Rules.FeedComfortMin ? ETrouble::Hungry : ETrouble::Burnt, FoodOk);
- Count(ETrouble::Burnt, 1.f - LampBurn);
```

`Count` adds a little stress to one trouble's running total, so the harvest can name the worst one. Too much
food and a lamp that is too close both burn a plant, and each line added to the same `Burnt` total. A plant
with both was charged twice, so two small burns could add up to more than a long thirst.

## What fixed it

```diff
@@ PlantModel.cpp @@
+ const bool bShortOfFood = Plant.Feed < Rules.FeedComfortMin;
+ Count(ETrouble::Hungry, bShortOfFood ? FoodOk : 1.f);
+ // Too much food and a close lamp burn it the same way, so only the worse one counts.
+ Count(ETrouble::Burnt, Smaller(bShortOfFood ? 1.f : FoodOk, 1.f - LampBurn));
```

These scores run from 0 (awful) to 1 (fine). `a ? b : c` means "if a, use b, otherwise c". `Smaller` picks the
lower of the two scores, which is the worse one, so burning is now counted once. A hungry plant passes 1 for
its food, because being short of food can't burn it.
