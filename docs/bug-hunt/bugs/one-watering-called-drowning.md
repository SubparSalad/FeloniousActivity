One full watering could end the day with the summary saying your plant was drowning. Now that line is only for a pot that was still soaked in the morning and got more water anyway.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/111
Commit: 774afc0945d1, 91e9f10e5926
Title: One full watering was called drowning
Page: browser-runs

## What was broken

```diff
@@ Game.cpp @@
- else if (Plant.RootWetness > Rules.WaterComfortMax)
  {
-     Situation = "Summary_Soggy";
  }
```

```text
The pot stayed soaked all day and the leaves are hanging. That's drowning, not thirst.
```

At bedtime the game picks one sentence about your plant, and this is how it chose the one above. `else if` means "otherwise, if this is true". `RootWetness` is how wet the roots have been lately, and `WaterComfortMax` is the most the plant likes. One full watering could leave the roots above that in the evening, and the game asked nothing else, so it reported a whole day of drowning.

## What fixed it

```diff
@@ Game.cpp @@
+ Tomorrow.bWokeSoaked = RootsSoaked();
  …
+ R.Today.bWatered = true;
  …
+ else if (R.Today.bWokeSoaked && R.Today.bWatered && …)
```

`&&` means "and", so every part has to be true. Each night the game now notes in `bWokeSoaked` whether the roots are already too wet as the new day begins. The first commit stopped there, but watering once and then going back to bed at 8 the next morning still got the line. The second commit added `bWatered`, a note that you watered that day, so the line now means more water on a pot that was already soaked.
