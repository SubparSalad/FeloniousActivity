A photoperiod plant could start flowering without one unbroken night: a lamp switching every six hours flowered it. Now, on a lamp timing that repeats each day, it needs one unbroken night to start, and plants on a steady 12 on, 12 off flower at the same hour as before.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/201
Commit: 31a3c460d06f
Title: A lamp switching every six hours made a plant flower
Page: growing

## What was broken

```diff
@@ PlantModel.cpp @@
- int LitHoursLastDay(const FPlant& Plant)

-     if (Plant.LightHistory[Hour] > 0.f)
-     {
-         ++Lit;
-     }

- const bool bShortDays = Plant.LightHoursRecorded >= HoursPerDay
-     && static_cast<float>(LitHoursLastDay(Plant)) <= Rules.FlowerTriggerLightHours;
```

A photoperiod plant starts to flower when its nights get long, and `LightHistory` remembers the light in each of the last 24 hours. This code added up the lit hours and started flowering at 12 or fewer. The name of its yes or no answer, `bShortDays`, gives the mistake away: it took a short day to mean a long night. With a lamp six hours on and six off, the lit hours add up to 12, so the plant flowered without ever having more than six dark hours in a row.

## What fixed it

```diff
@@ PlantModel.cpp @@
+ for (int Step = 0; Step < 2 * HoursPerDay; ++Step)
  {
+     Run = Plant.LightHistory[Step % HoursPerDay] > 0.f ? 0 : Run + 1;
+     Longest = Run > Longest ? Run : Longest;
  }

+ const bool bLongNight = Plant.LightHoursRecorded >= HoursPerDay
+     && static_cast<float>(LongestNightLastDay(Plant)) >= HoursPerDay - Rules.FlowerTriggerLightHours;
```

The new code looks for the longest unbroken night. `Run` counts dark hours in a row, going back to 0 at every lit hour, and `Longest` keeps the best run so far. `%` is the remainder after dividing, so walking the 24 hours twice joins the end of the list to its start, and a night that runs over that join still counts as one. The catch is that this also joins the newest hour to the oldest, so right after the lamp's timing changes, two short stretches of dark can still count as one night. Flowering now needs a night of at least 12 hours, and the automated tests try a steady timer, six on and six off, and a lamp check in the night.
