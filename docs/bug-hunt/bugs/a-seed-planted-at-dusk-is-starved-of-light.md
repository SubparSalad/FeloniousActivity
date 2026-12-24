A seed planted in the evening, or as the lamp goes off, now comes through its first night unhurt. It used to spend that night, and most of the next morning, counted as starved of light: by the next bedtime it was at health 0.77 and stress 0.17, with water and food in the pot, where the same seed planted in the morning was at 1 and 0. This is what [the first harvest's lesson](../../demo/first-ten-minutes.md) asks for with Maui Wowie: cut tonight, plant tonight, turn the dial at once. A casual player who did that took $451 over two weeks where they now take $598, on today's tables. A plant that flowers half a day younger still comes off a little lighter, which is fair. Found while measuring [week two's balance](../../balance/week-two.md). The browser game is built from the same plant model, so the one fix covers both, and nothing new is saved. Nobody playing the browser game has met it: its lamp never goes off until the dial's screen is built.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/348
Commit: 6731316bb037, cafe72ddd36a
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
+ float FirstDayHours(const FPlant& Plant, const FRules& Rules)
+ {
+     if (Plant.LightHoursRecorded >= HoursPerDay)
+     {
+         return static_cast<float>(Plant.LightHoursRecorded);
+     }
+     int Dark = 0;
+     for (int Hour = 0; Hour < Plant.LightHoursRecorded; ++Hour)
+     {
+         Dark += Plant.LightHistory[Hour] <= AtLeast(Rules.RoomLightLevel, 0.f) ? 1 : 0;
+     }
+     const float OneNight = AtLeast(static_cast<float>(HoursPerDay) - Rules.FlowerLightHours, 0.f);
+     return static_cast<float>(Plant.LightHoursRecorded) - Smaller(static_cast<float>(Dark), OneNight);
+ }

+ const float Counted = FirstDayHours(Plant, Rules);
+ if (Counted <= 0.f)
+ {
+     return 0.f;
+ }
+ Sum *= static_cast<float>(HoursPerDay) / Counted;

+ const bool bNoDayYet = FirstDayHours(Plant, Rules) <= 0.f;
+ const float Starving = bIsSeed || bNoDayYet ? 1.f : LightStarvationScore(Daily, Rules);
```

The rule is now: **a new plant is allowed one night on its first day.** The new function answers how many of the hours on the list count towards the day. It goes through the list and counts the dark ones, the hours no brighter than room light. `Dark += … ? 1 : 0` adds 1 for a dark hour and 0 for a lit one. `OneNight` is how long a night is at its longest, 24 hours less a flowering day's light, which is 12 hours with the table's numbers. `Smaller` picks the smaller of two numbers, so up to twelve dark hours are left out and any more are counted.

The stretch then divides by the hours that count, not by all of them. For a seed planted at dusk, a night of dark leaves nothing to count, so `bNoDayYet` is true and the plant isn't judged at all. `||` means "or". When the lamp comes on, that morning counts the way a morning seed's does. A seed planted in the afternoon gets the same: its lit hours count, and the night after them doesn't pull its day down.

Three things still bite, and the test holds each of them. A plant left in the dark past one night starves from the thirteenth hour. A lamp that is on but hung far too high is a dim day from the first hour, because dim isn't dark. And once 24 hours are on the list the function answers 24, so every later night counts like any other.

The first try was one line: don't judge any plant until it has lived 24 hours. Two tests failed on it, because it also forgave that lamp hung too high, and a neglected plant then paid the first rent where it shouldn't. The second try left out only the dark before a plant's first light. A review found two holes in it: a seed planted an hour before lights-out was still starved, and a plant kept dark for its whole first day grew for free. One night, no more, closes both. A plant whose lamp never goes off plays exactly as it did, to the last digit, and nothing is added to the save, because the rule only reads the list that was already there.

A plant that isn't starved grows faster, and that asks more of its grower: a simulated careless player's Maui Wowie now reaches the lamp they never raise a little sooner and burns. [Week two's balance](../../balance/week-two.md) has the numbers.
