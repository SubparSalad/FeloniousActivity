A seed planted as the lamp goes off now comes through its first night unhurt. It used to spend that night, and most of the next morning, counted as starved of light: by the next bedtime it was at health 0.77 and stress 0.17, with water and food in the pot, where the same seed planted in the morning was at 1 and 0. This is what [the first harvest's lesson](../../first-ten-minutes.md) asks for with Maui Wowie: cut tonight, plant tonight, turn the dial at once. A casual player who did that took $451 over two weeks where they now take $598, on today's tables. A plant that flowers half a day younger still comes off a little lighter, which is fair. Found while measuring [week two's balance](../../balance/week-two.md). The browser game is built from the same plant model, so the one fix covers both, and nothing new is saved.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/348
Commit: 6731316bb037
Title: A seed planted at dusk was starved of light on its first night
Page: growing

## What was broken

```diff
@@ PlantModel.cpp @@
  for (int Hour = 0; Hour < Plant.LightHoursRecorded; ++Hour)
  {
      Sum += Plant.LightHistory[Hour];
  }
- // On the first day, scale what has been seen so far up to a whole day.
- Sum *= static_cast<float>(HoursPerDay) / static_cast<float>(Plant.LightHoursRecorded);

- const float Starving = bIsSeed ? 1.f : LightStarvationScore(Daily, Rules);
```

`LightHistory` is the plant's list of how bright each of its last 24 hours was, and `LightHoursRecorded` is how many hours are on the list so far. A plant is judged on a whole day's light. On its first day the list is short, so the code stretched the hours so far up to 24, as if the day would go on the same way. `Sum *= 24 / hours` is that stretch.

For a seed planted at dusk the hours so far were all dark. Nothing stretched to 24 hours is still nothing, so the plant's day came out as no light at all. `LightStarvationScore` turns a day's light into a score from 0 to 1, and no light is 0, the worst there is: the plant was stressed and injured every hour of the night. The morning didn't end it either, because eleven dark hours stayed in the sum and kept the stretched day low until about nine lit hours had passed.

`bIsSeed ? 1.f : …` reads "if it's still a seed, the score is 1, otherwise work it out". A seed can't starve. That only covered the first hours, before it sprouted.

## What fixed it

```diff
@@ PlantModel.cpp @@
+ int DarkBeforeFirstLight(const FPlant& Plant, const FRules& Rules)
+ {
+     if (Plant.LightHoursRecorded >= HoursPerDay)
+     {
+         return 0;
+     }
+     int Hours = 0;
+     while (Hours < Plant.LightHoursRecorded && Plant.LightHistory[Hours] <= AtLeast(Rules.RoomLightLevel, 0.f))
+     {
+         ++Hours;
+     }
+     return Hours;
+ }

+ const int FirstLight = DarkBeforeFirstLight(Plant, Rules);
+ for (int Hour = FirstLight; Hour < Plant.LightHoursRecorded; ++Hour)
+ Sum *= static_cast<float>(HoursPerDay) / static_cast<float>(Plant.LightHoursRecorded - FirstLight);

+ const bool bNoDayYet = Plant.LightHoursRecorded == DarkBeforeFirstLight(Plant, Rules);
+ const float Starving = bIsSeed || bNoDayYet ? 1.f : LightStarvationScore(Daily, Rules);
```

The new function counts the dark hours at the start of the list. `while` repeats its block for as long as its condition holds, so `Hours` goes up by one for each hour that is no brighter than room light, and stops at the first hour the lamp was on. Those hours are a night the plant came up in, and no part of a day it has lived.

The sum and the stretch now start at that first lit hour, so a dusk seed's first morning counts the way a morning seed's does. While the dark is all there is on the list, `bNoDayYet` is true and the plant isn't judged at all. `||` means "or".

Once 24 hours are on the list the function answers 0, and the night counts like any other night. So a plant kept in the dark for a whole day still starves, and a lamp that is on but hung far too high is still a dim day from the first hour.

A first try was one line: don't judge any plant until it has lived 24 hours. Two tests failed on it, because it also forgave that lamp hung too high, and a neglected plant then paid the first rent where it shouldn't. The fix here leaves every plant that starts under a lit lamp exactly as it was, to the last digit. It adds nothing to the save, because it only reads the list that was already there.
