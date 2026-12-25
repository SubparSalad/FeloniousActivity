<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Growing, drying and bagging

The rules for the plant, the lamp, the jar, the scale and the bags.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**34 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A dead plant hushed the words about the seeds](#a-dead-plant-hushed-the-words-about-the-seeds)
- [A save right after hanging put the branches back in the basket](#a-save-right-after-hanging-put-the-branches-back-in-the-basket)
- [A second seed made the first plant's old trouble news again](#a-second-seed-made-the-first-plants-old-trouble-news-again)
- [A seed planted at dusk was starved of light on its first night](#a-seed-planted-at-dusk-was-starved-of-light-on-its-first-night)
- [An empty pot spoke as if nothing was planted](#an-empty-pot-spoke-as-if-nothing-was-planted)
- [Hanging one branch dried the whole harvest](#hanging-one-branch-dried-the-whole-harvest)
- [A bag the scale read as right was marked light](#a-bag-the-scale-read-as-right-was-marked-light)
- [A harvest would have come off wet with nowhere to dry it](#a-harvest-would-have-come-off-wet-with-nowhere-to-dry-it)
- [A lamp swapped during a long skip wasn't noticed](#a-lamp-swapped-during-a-long-skip-wasnt-noticed)
- [A lamp switching every six hours made a plant flower](#a-lamp-switching-every-six-hours-made-a-plant-flower)
- [A pinch on the scale counted buds the jar no longer had](#a-pinch-on-the-scale-counted-buds-the-jar-no-longer-had)
- [A ripe plant with no buds could be cut for an empty batch](#a-ripe-plant-with-no-buds-could-be-cut-for-an-empty-batch)
- [An empty pot went on growing after the harvest](#an-empty-pot-went-on-growing-after-the-harvest)
- [An overripe plant was promised for tomorrow](#an-overripe-plant-was-promised-for-tomorrow)
- [Every guest's computer grew a plant of its own](#every-guests-computer-grew-a-plant-of-its-own)
- [Feeding a huge amount broke the pot's save](#feeding-a-huge-amount-broke-the-pots-save)
- [Guests ran their own drying tray and money](#guests-ran-their-own-drying-tray-and-money)
- [News from the pot arrived before the plant's new look](#news-from-the-pot-arrived-before-the-plants-new-look)
- [One bag could be paid for by two customers](#one-bag-could-be-paid-for-by-two-customers)
- [One plant could fill two drying trays](#one-plant-could-fill-two-drying-trays)
- [Some seeds had a smell from neither parent](#some-seeds-had-a-smell-from-neither-parent)
- [The jeweler's scale was held to one decimal place](#the-jewelers-scale-was-held-to-one-decimal-place)
- [The most even seeds scored worst for being even](#the-most-even-seeds-scored-worst-for-being-even)
- [The scale showed buds that had already left the jar](#the-scale-showed-buds-that-had-already-left-the-jar)
- [The stash jar held buds too wet to sell](#the-stash-jar-held-buds-too-wet-to-sell)
- [The words about ripeness and moldy bags were wrong](#the-words-about-ripeness-and-moldy-bags-were-wrong)
- [Two small burns could hide that a plant went thirsty](#two-small-burns-could-hide-that-a-plant-went-thirsty)
- [A fix moved the strain pick and made the first rent depend on it](#a-fix-moved-the-strain-pick-and-made-the-first-rent-depend-on-it)
- [Opening a jar over and over dried fresh buds at once](#opening-a-jar-over-and-over-dried-fresh-buds-at-once)
- [Pollen made a plant's buds swell by half on the spot](#pollen-made-a-plants-buds-swell-by-half-on-the-spot)
- [Selling buds still wet paid far better than drying them](#selling-buds-still-wet-paid-far-better-than-drying-them)
- [The strain pick came too late, and some scenes were mistimed](#the-strain-pick-came-too-late-and-some-scenes-were-mistimed)
- [A light bag could be sold as a full one](#a-light-bag-could-be-sold-as-a-full-one)
- [One impossible number could ruin the plant and its save](#one-impossible-number-could-ruin-the-plant-and-its-save)

## A dead plant hushed the words about the seeds

While the pots were being built, a dead plant left standing silenced the night's words about seeds still in the packet, even with one pot. They are said again.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/93907d150596).

**What was broken**

```diff
@@ DayModel.cpp @@
- const bool bAnyPlanted = std::any_of(Pots.begin(), Pots.end(), [](const FPot& Pot) { return Pot.bPlanted; });
```

`bPlanted` says there is a plant in the pot, and a dead one is still there. So a pot with a dead plant counted as growing, and nothing was said about the seeds.

**What fixed it**

```diff
@@ DayModel.cpp @@
+ const bool bAnyPlanted = std::any_of(Pots.begin(), Pots.end(), [](const FPot& Pot) { return !NoPlant(Pot); }); // a dead one isn't growing
```

`NoPlant` is true for an empty pot and for a dead plant alike, and `!` turns it round: only a living plant counts.

## A save right after hanging put the branches back in the basket

Saving right after hanging the harvest, before an hour had passed, put the branches back in the basket for good after loading. Now they stay on the line.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d58df5be5831).

**What was broken**

```diff
@@ PlantModel.cpp @@
  Batch.bOnRail = bOnRail;
  Batch.Touching = Clamp01(TouchingShare);
! return true;
```

`HangBatch` hangs a harvest up to dry. The game tells a hung harvest from one in the basket by whether it has any drying time. Just after hanging it had none, so a save made then looked like it had never been hung.

**What fixed it**

```diff
@@ PlantModel.cpp @@
+ if (!(Batch.DryingHours > 0.f))
+ {
+   Batch.DryingHours = 1e-20f;
+ }
```

`1e-20f` is a number with nineteen zeros after the decimal point before the 1. It is above zero, so the save knows the harvest was hung, but far too small to change how dry the buds are.

## A second seed made the first plant's old trouble news again

Planting a second seed made the game bring up the first plant's old stretching or burnt tips again, as if they were new. Planting beside another plant now changes nothing that is said about it.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5f47eecdd506).

**What was broken**

```diff
@@ Game.cpp @@
  R.Seeds[Row] -= 1;
! DaySim::SeedPlanted(R.Today);
```

`SeedPlanted` forgets how burnt and stretched the plant was, so a new plant starts fresh. With several pots, it forgot that for the plants still standing too.

**What fixed it**

```diff
@@ Game.cpp @@
+ if (std::none_of(R.Pots.begin(), R.Pots.end(), [&InPot](const FRunPot& Any) { return &Any != &InPot && Any.bPlanted; }))
+ {
+   DaySim::SeedPlanted(R.Today);
+ }
```

`none_of` asks whether no other pot has a plant. Only then is the old news forgotten.

## A seed planted at dusk was starved of light on its first night

A seed planted in the evening, or as the lamp goes off, now comes through its first night unhurt. It used to spend that night, and most of the next morning, counted as starved of light: by the next bedtime it was at health 0.77 and stress 0.17, with water and food in the pot, where the same seed planted in the morning was at 1 and 0. This is what [the first harvest's lesson](../../demo/first-ten-minutes.md) asks for with Maui Wowie: cut tonight, plant tonight, turn the dial at once. A casual player who did that took $451 over two weeks where they now take $598, on today's tables. A plant that flowers half a day younger still comes off a little lighter, which is fair. Found while measuring [week two's balance](../../balance/week-two.md). The browser game is built from the same plant model, so the one fix covers both, and nothing new is saved. Nobody playing the browser game has met it: its lamp never goes off until the dial's screen is built.

*Found 23 December 2026, fixed 24 December 2026.* [Pull request 348](https://github.com/SubparSalad/FeloniousActivity/pull/348), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/6731316bb037), [2](https://github.com/SubparSalad/FeloniousActivity/commit/cafe72ddd36a).

**What was broken**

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

**What fixed it**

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

## An empty pot spoke as if nothing was planted

With a plant growing in one pot and another pot empty, the night's words said your seeds were still in the packet. They now speak of an empty closet only when every pot is empty.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5f47eecdd506).

**What was broken**

```diff
@@ DayModel.cpp @@
  for (std::size_t Index = 0; Index < Pots.size() && Index < Strains.size(); ++Index)
  {
!   const EPlantLine Line = PlantLine(Today, Pots[Index], Strains[Index], Rules, Lamp, bFeedBurnLine);
```

Each pot is asked what it has to say, and the most pressing answer wins. An empty pot answers "nothing is planted", which beat a healthy plant's "nothing to report".

**What fixed it**

```diff
@@ DayModel.cpp @@
+ if (bAnyPlanted && Line == EPlantLine::NothingPlanted)
+ {
+   Line = EPlantLine::None; // an empty pot beside a growing plant is nothing to say
+ }
```

`bAnyPlanted` is true when any pot has a living plant. Then an empty pot's answer is changed to "nothing to report" before the answers are compared.

## Hanging one branch dried the whole harvest

Hanging a single branch dried the whole harvest, the branches still in the basket too. Now a harvest dries only by the share of its branches that are out of the basket.

*Fixed 24 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d58df5be5831).

**What was broken**

```diff
@@ Drying.cpp @@
- PlantSim::AdvanceBatchGameHour(Tray.Batch, *W.PlantRules, 1.f);
- Log(SessionSim::TrayHours(Tray.Key, 1, 1.f), Now(), 0);
```

Each game hour this moves a harvest's drying on. The `1.f` is how much of an hour's drying it gets: all of it. It never asked how many branches had left the basket.

**What fixed it**

```diff
@@ Drying.cpp @@
+ const float Share = bHung ? static_cast<float>(Out) / static_cast<float>(Sprigs.size()) : 1.f;
+ PlantSim::AdvanceBatchGameHour(Tray.Batch, *W.PlantRules, Share);
+ Log(SessionSim::TrayHours(Tray.Key, 1, Share), Now(), 0);
```

`Out` counts the branches that aren't in the basket. Dividing by all the branches gives a share: one of four is 0.25, so a quarter of an hour's drying. The record written by `Log` carries the share, so a replay dries the same way.

## A bag the scale read as right was marked light

A bag that the pocket scale read as exactly the order could still be marked light. It took one exact weight on a gram, a quarter or a half, so it was very rare. Now a bag that reads right on the pocket scale is never called light, unless the scale itself has worn and reads heavy.

*Fixed 23 December 2026.* [Pull request 223](https://github.com/SubparSalad/FeloniousActivity/pull/223), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/ef98819d9d08).

**What was broken**

```diff
@@ CraftModel.cpp @@
  const float Miss = TrueGrams - TargetGrams;
- if (std::fabs(Miss) <= Positive(ExactBand))
  {
      return EBagVerdict::Exact;
  }
  return Miss < 0.f ? EBagVerdict::Light : EBagVerdict::Heavy;
```

This calls a sealed bag exact, light or heavy. `Miss` is the bag's true weight minus the order, and the bag was exact if the miss, with any minus sign dropped by `std::fabs`, was no more than `ExactBand` (0.05 g). But a computer can't hold every decimal number, so it keeps the nearest one it has. For a 1 g order, one weight a tiny bit under 0.95 g still showed as a clean 1.0 on the scale, yet its miss came out a hair wider than the band, so the bag was called light.

**What fixed it**

```diff
@@ CraftModel.cpp @@
+ const float Heavier = …
+ const float Hair = 2.f * std::numeric_limits<float>::epsilon() * Heavier;
+ if (std::fabs(Miss) - Hair <= Positive(ExactBand))
```

`Heavier` is the bigger of the bag's weight and the order's weight. `epsilon` is the gap between 1 and the next number the computer can hold, and from it comes `Hair`, a tiny allowance for rounding at that weight. The hair is taken off the miss before comparing, so the weight a tiny bit under 0.95 g now counts as exact. A bag a thousandth of a gram outside the band is still light or heavy, and the automated tests check that on both edges.

## A harvest would have come off wet with nowhere to dry it

The drying rules, before they reached the main copy of the game, switched on cutting buds wet in the grower's cut. The browser game plays that preset and has no line to dry them on, so every harvest would have come off wet: heavier on the scale and much rougher to smoke, with no way to fix it. A test on main caught it before the merge, and the switch now stays off until the page can dry buds.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/a1e56508fdc7).

**What was broken**

```diff
@@ DT_PlantRules.csv @@
- the GrowersCut row: WetMoisture 0.75, DryMoisture 0.12
```

`WetMoisture` is how much water buds hold when they're cut, and `DryMoisture` is how much they hold once dry. With 0.75 and 0.12, a harvest comes off wet and has to hang. The browser game plays this row but has no line yet, so its buds would have stayed wet for good.

**What fixed it**

```diff
@@ DT_PlantRules.csv @@
+ the GrowersCut row: WetMoisture 0.12, DryMoisture 0.12
```

With the two numbers the same, buds come off the plant already dry, as they did before. The change that puts the drying line on the page sets `WetMoisture` to 0.75. A table number like this works as a switch: the rule is built, and nobody meets it until there's a way to play it.

## A lamp swapped during a long skip wasn't noticed

If something that reacts to the plant's news put a different lamp over the pot in the middle of a skip of many hours, the plant went on growing under the old one until the skip was over. Moving the lamp or switching it off did count. Now the pot looks at its lamp every hour, so a long skip comes out the same as that many single hours.

*Fixed 23 December 2026.* [Pull request 240](https://github.com/SubparSalad/FeloniousActivity/pull/240), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8fccc029015b).

**What was broken**

```diff
@@ PlantGrowthComponent.cpp @@
- const PlantSim::FLamp ModelLamp{ Lamp.LightOutput, Lamp.BestDistanceCm, Lamp.BurnDistanceCm };
- for (int32 Hour = 0; Hour < Hours; ++Hour)
```

Before running the hours, the pot copied its lamp's strength and distances into `ModelLamp`. That line sits above the `for` line. `for` repeats only the block of code under it, once for each hour, so the copy was made once and every hour of the skip used it. When something swapped the lamp partway, the real `Lamp` changed and the copy didn't. The lamp's height and on switch were read fresh each hour, which is why moving or switching it still counted.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
+ for (int32 Hour = 0; Hour < Hours && bHasPlant; ++Hour)
  {
+     // The lamp is looked at again every hour, because a listener may have changed it in the hour
+     // before. A skip of many hours then comes out as that many single hours would.
+     const PlantSim::FLamp ModelLamp{ Lamp.LightOutput, Lamp.BestDistanceCm, Lamp.BurnDistanceCm };
```

The copy moved inside the loop, under the `for` line, so a new one is made at the start of every hour. A lamp swapped during one hour is used from the next. The `bHasPlant` in the first line is the fix for a different bug, a pot that kept growing after its harvest.

## A lamp switching every six hours made a plant flower

A photoperiod plant could start flowering without one unbroken night: a lamp switching every six hours flowered it. Now, on a lamp timing that repeats each day, it needs one unbroken night to start, and plants on a steady 12 on, 12 off flower at the same hour as before.

*Fixed 23 December 2026.* [Pull request 201](https://github.com/SubparSalad/FeloniousActivity/pull/201), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/31a3c460d06f).

**What was broken**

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

**What fixed it**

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

## A pinch on the scale counted buds the jar no longer had

When the jar dried out or was burped while buds sat on the scale, adding or taking a pinch worked from the old weight, so the pan could show more than there was. Now the scale catches up with the jar before every pinch.

*Fixed 23 December 2026.* [Pull request 255](https://github.com/SubparSalad/FeloniousActivity/pull/255), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/370afc405caf).

**What was broken**

```diff
@@ CraftModel.cpp @@
  float AddToPan(FPan& Pan, const PlantSim::FBatch& Batch, …
  …
! const float Added = Smaller(GrabSize(Rules, Grab, Random), GramsLeftOffPan(Batch, Pan));
  …
- float TakeFromPan(FPan& Pan, const FRules& Rules, EGrab Grab, FRandom& Random)
  …
  const float Taken = Smaller(GrabSize(Rules, Grab, Random), Positive(Pan.TrueGrams));
```

The buds on the scale's pan still belong to the jar, and drying or a burp makes the jar lighter without touching the pan. `AddToPan` asked how much of the jar was left off the pan, which is nothing once the pan shows more than the jar holds, but it left the too-heavy pan as it was. `TakeFromPan` was never even shown the jar (`Batch`), so it took its pinch off the old number.

**What fixed it**

```diff
@@ CraftModel.cpp @@
  float AddToPan(FPan& Pan, const PlantSim::FBatch& Batch, …
  {
+   SettlePan(Pan, Batch);
  …
+ float TakeFromPan(FPan& Pan, const PlantSim::FBatch& Batch, const FRules& Rules, …
  {
+   SettlePan(Pan, Batch);
```

`SettlePan` lowers the pan to what the jar still holds. Adding and taking now both call it before they do anything else, and `TakeFromPan` is handed the jar so that it can. A new `ReadPan` does the same before it reads the scale. An automated test puts more on the pan than its jar holds, then adds, takes and reads.

## A ripe plant with no buds could be cut for an empty batch

A plant too tough to die in the dark could ripen with no buds on it and still be cut, for a batch that weighed nothing. The game's strains, exactly as their table lists them, die in the dark before they ripen. From demo version 4, where each seed grows a little differently, a few of their plants could have been that tough. Now a plant with no buds can't be cut, ripe or not, and the cut prompt follows the same rule.

*Fixed 23 December 2026.* [Pull request 223](https://github.com/SubparSalad/FeloniousActivity/pull/223), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/4d64a9031d65), [2](https://github.com/SubparSalad/FeloniousActivity/commit/58a3cae9cf93).

**What was broken**

```diff
@@ PlantModel.cpp @@
  bool CanHarvest(const FPlant& Plant)
  {
-   return (Plant.Stage == EStage::Flowering && Plant.BudGrams > 0.f)
-     || Plant.Stage == EStage::Ripe
-     || Plant.Stage == EStage::Overripe;
  }
@@ PlantGrowthComponent.cpp @@
- return (Look.Stage == EPlantStage::Flowering && Look.BudFill > 0.f)
-   || Look.Stage == EPlantStage::Ripe
-   || Look.Stage == EPlantStage::Overripe;
```

`CanHarvest` answers yes or no to whether a plant can be cut. `&&` means "and" and `||` means "or", so only a flowering plant was asked whether it had any bud, while a ripe or overripe one was always a yes. A plant in the dark grows no buds, and a tough enough one still lives long enough to ripen. The last three lines are the cut prompt, which had the same gap.

**What fixed it**

```diff
@@ PlantModel.cpp @@
+ // Ripe counts too: a plant kept in the dark can ripen with no buds on it.
+ return IsFloweringStage(Plant.Stage) && Plant.BudGrams > 0.f;
@@ PlantGrowthComponent.cpp @@
+ return Look.BudFill > 0.f
+   && (Look.Stage == EPlantStage::Flowering || … || Look.Stage == EPlantStage::Overripe);
```

`IsFloweringStage` is yes for a flowering, ripe or overripe plant, so all three now need bud on them. The prompt asks the same of `BudFill`, which is how full the buds look. The automated tests now ripen a tough plant in the dark and check that it can't be cut.

## An empty pot went on growing after the harvest

If something harvested the plant the moment the pot said it was ripe, in the middle of a skip of many hours, the empty pot went on growing through the rest of the skip and told of new stages for a plant that was no longer there. Now the skip ends when the pot is emptied.

*Fixed 23 December 2026.* [Pull request 240](https://github.com/SubparSalad/FeloniousActivity/pull/240), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8fccc029015b).

**What was broken**

```diff
@@ PlantGrowthComponent.cpp @@
- for (int32 Hour = 0; Hour < Hours; ++Hour)
  {

!     OnStageChanged.Broadcast(static_cast<EPlantStage>(Model.Stage));
```

This loop runs the plant forward through a skip, such as a night's sleep, and `for` repeats it once for each hour. `Broadcast` announces news, such as a new stage, and whatever is listening can act right then, for instance by harvesting the plant. The loop only counted hours and never asked whether there was still a plant. So it carried on running the emptied pot, which could announce new stages of its own.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
+ // Whatever listens to the news below may harvest the plant there and then. The hours that are
+ // left then have no plant to pass over, so the skip ends instead of growing an empty pot.
+ for (int32 Hour = 0; Hour < Hours && bHasPlant; ++Hour)
```

The middle part of a `for` line is a test it has to pass before each round, and `&&` means "and". A round now needs hours left and a plant in the pot. `bHasPlant` is the pot's note that something is planted, and a harvest sets it to `false`, so the skip stops there.

## An overripe plant was promised for tomorrow

A plant past its best got the same line on the end-of-day card as one that had just turned ripe: "The plant looks finished. Tomorrow it's inventory." It said so every night while the buds got worse. Now it gets a line of its own that says to cut it now.

*Fixed 23 December 2026.* [Pull request 291](https://github.com/SubparSalad/FeloniousActivity/pull/291), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/fce2af0a5b5b).

**What was broken**

```diff
@@ DayModel.cpp @@
- if (Plant.Stage == PlantSim::EStage::Ripe || Plant.Stage == PlantSim::EStage::Overripe)
  {
      return EPlantLine::PlantReady;
```

`||` means "or", so a ripe plant and an overripe one were treated as the same thing and got the same words. Those
words were written for the day a plant turns ripe, when waiting until tomorrow is fine.

**What fixed it**

```diff
@@ DayModel.cpp @@
+ if (Plant.Stage == PlantSim::EStage::Overripe)
+ {
+     return EPlantLine::PlantPastBest;
```

`Ripe` keeps the old line. `Overripe` now has its own answer, `PlantPastBest`, and a new row in the dialogue
table holds what the narrator says for it.

## Every guest's computer grew a plant of its own

A pot that wasn't set to be sent to other players grew a plant of its own on every guest's computer, apart from the host's. Now a guest's copy of the pot does nothing by itself and shows only what the host sends it. Found by running the pot's code outside Unreal, before the first build there.

*Fixed 23 December 2026.* [Pull request 240](https://github.com/SubparSalad/FeloniousActivity/pull/240), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8fccc029015b).

**What was broken**

```diff
@@ PlantGrowthComponent.cpp @@
  bool UPlantGrowthComponent::HasServerAuthority() const
  {
      const AActor* Owner = GetOwner();
-     return Owner != nullptr && Owner->HasAuthority();
```

`HasServerAuthority` is what the pot asks before it changes anything: am I the one in charge? `Owner` is the thing in the level that the pot belongs to, and when it is sent to the other players (Unreal calls that replicated), only the host's copy gets a yes from `HasAuthority`. A pot that isn't sent exists by itself on each computer, so every copy counted as the real one. Each guest's pot said yes and grew a plant of its own.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
+ return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
```

`GetNetMode` says what part this computer plays, and `NM_Client` means a guest who joined somebody else's game. `!=` means "is not" and `&&` means "and", so the answer is yes only for a real copy on a computer that isn't a guest's. A guest's pot now does nothing by itself, whether it is replicated or not.

## Feeding a huge amount broke the pot's save

The game accepted any amount of feed. Feeding a plant an enormous amount twice made its feed infinite, the next big watering turned it into not a number, and the save then refused the pot. Soil now holds at most a set amount of food, far more than it takes to burn a plant, so no feeding can break a pot or its save.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f644c0338e26).

**What was broken**

```diff
@@ PlantModel.cpp @@
- Plant.Feed += AtLeast(Amount, 0.f);
```

`Feed` adds plant food to the soil. `AtLeast(Amount, 0.f)` stops anybody from taking food out with a negative
number, but nothing stopped a huge one. A computer's decimal numbers have a top, and past it they turn into
"infinity", which later sums turn into "not a number".

**What fixed it**

```diff
@@ PlantModel.h @@
+ inline constexpr float MostSoilFood = 10.f;
@@ PlantModel.cpp @@
+ Plant.Feed = Smaller(Plant.Feed + AtLeast(Amount, 0.f), MostSoilFood);
```

`MostSoilFood` is the most food the soil can hold: ten times what a plant needs before its tips burn. `Smaller`
picks the lower of the two numbers, so the total can't pass that top. The hourly eating line uses the same top,
so an old save with a huge number comes back into range within an hour.

## Guests ran their own drying tray and money

A drying tray, or whatever holds the cash and orders, ran a game of its own on every guest's computer if it wasn't set to be sent to other players. Now a guest's copy does nothing by itself and shows only what the host sends it.

*Fixed 23 December 2026.* [Pull request 209](https://github.com/SubparSalad/FeloniousActivity/pull/209), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/06a99bd840fc).

**What was broken**

```diff
@@ ProductBatchComponent.cpp @@
  bool UProductBatchComponent::HasServerAuthority() const
- return Owner != nullptr && Owner->HasAuthority();
@@ EconomyComponent.cpp @@
  bool UEconomyComponent::HasServerAuthority() const
- return Owner != nullptr && Owner->HasAuthority();
```

The tray looks after harvested buds and the economy looks after cash and orders, and both ask this before changing anything: is this the real copy? When something is sent to the other players (replicated), a guest's copy of it gets a no from `HasAuthority`. But something that isn't sent exists by itself on each computer, so every copy got a yes. Each guest's computer then ran its own tray and its own money, apart from the host's.

**What fixed it**

```diff
@@ ProductBatchComponent.cpp @@
+ return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
@@ EconomyComponent.cpp @@
+ return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
```

`GetNetMode` says what part this computer plays in the game, and `NM_Client` means a guest. `!=` means "is not" and `&&` means "and", so a guest's copy now always gets a no and does nothing by itself.

## News from the pot arrived before the plant's new look

When the pot said its plant had changed stage or died, anything that listened and then asked what the plant looks like was shown the plant from before the change: told "ripe", it still saw a flowering plant. The debug room's broken nights did the same: told of male flowers, the look didn't show them yet. Now the look is up to date before the news is told.

*Fixed 23 December 2026.* [Pull request 240](https://github.com/SubparSalad/FeloniousActivity/pull/240), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8fccc029015b).

**What was broken**

```diff
@@ PlantGrowthComponent.cpp @@
  const uint32 Events = PlantSim::AdvanceGameHour(Model, ModelStrain, ModelRules, Light);

  if (Events & PlantSim::Event::StageChanged)
  {
!   OnStageChanged.Broadcast(static_cast<EPlantStage>(Model.Stage));
  }
  …
! PublishLook();
  …
- BroadcastNightEvents(PlantSim::NightPassed(Model, ModelStrain, ModelRules, true));
```

The pot keeps the real plant in `Model` and a picture of it in `Look`, which is what `Get Look` hands to anything that asks. `Broadcast` tells every listener at once, before the next line runs. But the picture was only redrawn in `PublishLook`, after all the hours were done, so a listener who asked on hearing the news got the plant from before it. The last line is the debug room's broken nights, which passed a night and told its news in one step.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
  const uint32 Events = PlantSim::AdvanceGameHour(Model, ModelStrain, ModelRules, Light);
+ // A listener may ask Get Look, so the look is brought up to date before the news is told.
+ // Players are sent it, and On Look Changed fires, once the whole skip is done.
+ Look = FPlantLook::FromModel(PlantSim::LookOf(Model, ModelStrain, ModelRules));
  …
+ const uint32 Events = PlantSim::NightPassed(Model, ModelStrain, ModelRules, true);
+ Look = FPlantLook::FromModel(PlantSim::LookOf(Model, ModelStrain, ModelRules));
+ BroadcastNightEvents(Events);
```

`LookOf` works out how the plant looks now, and the new line stores that in `Look` right after each hour or night, before any news goes out. `Events` notes what happened, so it can be announced once the picture is ready. Players are still sent the look only once, when the whole skip is over.

## One bag could be paid for by two customers

With two players, one sealed bag could be paid for twice. A customer who makes a counter-offer is remembered with the bag's numbers, not the bag, so the same bag could go to the next customer at the door while the first was still thinking, and both paid. Now no bag can be offered to anyone else until the waiting customer is answered. The bag itself is still shared: the game rules don't take it out of the room, so the Unreal hand-over, not built yet, must hold it while a customer thinks, as the browser game does.

*Fixed 23 December 2026.* [Pull request 255](https://github.com/SubparSalad/FeloniousActivity/pull/255), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/370afc405caf).

**What was broken**

```diff
@@ EconomyModel.cpp @@
  if (Economy.bEvicted || Order == nullptr || Order->Status != EOrderStatus::AtDoor
    …
  {
    return EOfferResult::NotAtDoor;
  }
! OpenTo(Economy, Setup, *Order, OutEvents);
  …
  Order->Bag = Bag;
```

`OfferBag` runs when you hold out a bag to a customer. It checked that their order was at the door and then carried on. `Order->Bag = Bag` writes a copy of the bag's numbers, such as its weight and grade, onto the order, while the bag itself stays where it was. So while one customer was still haggling over it, another player could offer the same bag to the next one. The `!` line is where the question about that was missing.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+ if (std::any_of(Economy.Orders.begin(), Economy.Orders.end(),
+   [OrderId](const FOrder& Other) { return Other.Id != OrderId && Other.Status == EOrderStatus::Haggling; }))
+ {
+   return EOfferResult::AnswerFirst;
+ }
```

`any_of` looks through all the orders for another one that is `Haggling`. `!=` means "is not", so your own order doesn't count. If there is one, `return` leaves with a new answer, `AnswerFirst`, and nothing changes. The rules can't tell bags apart, so they hold back every bag until that haggle is answered. The browser game understands the new answer too, and an automated test brings two customers to the door at once.

## One plant could fill two drying trays

Something that reacted the moment the drying tray filled could ask the pot for the same harvest again, for a second tray, and would have got it: one plant, two full trays. A seed planted at that same moment would have been thrown away when the harvest finished. Now the pot is emptied before the tray is told, so a second cut is refused and the new seed stays. Nothing in the game reacts to a full tray like that yet.

*Fixed 23 December 2026.* [Pull request 240](https://github.com/SubparSalad/FeloniousActivity/pull/240), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8fccc029015b).

**What was broken**

```diff
@@ PlantGrowthComponent.cpp @@
! if (!Batch->ReceiveHarvest(Cut, Rules))
  {
    return false;
  }

- Model = PlantSim::FPlant();
- bHasPlant = false;
  PublishLook();
```

`HarvestInto` is the pot's harvest step: it cuts the plant and hands the buds to a drying tray. The tray fills and tells whatever is listening right away, before the pot's next line runs. At that moment `bHasPlant`, the pot's note that a plant is standing in it, still said yes. So a listener could get the same harvest again with a second tray, or plant a new seed that the two `-` lines then wiped out.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
+ const PlantSim::FPlant Standing = Model;
+ const FPlantLook StandingLook = Look;
+ Model = PlantSim::FPlant();
+ bHasPlant = false;
+ Look = FPlantLook();
  if (!Batch->ReceiveHarvest(Cut, Rules))
  {
+   Model = Standing;
+   bHasPlant = true;
+   Look = StandingLook;
    return false;
  }
```

Now the pot is emptied first and the tray is filled second. `Standing` and `StandingLook` are spare copies of the plant and of how it looks, kept in case the tray says no. Anything that reacts to the full tray finds an empty pot, so a second cut is refused and a new seed stays. The `!` means "not", so if the tray does not take the buds, the spares go back into the pot.

## Some seeds had a smell from neither parent

Some seeds grew into plants with a smell that isn't anywhere in their family. About 22 in 100 Short Notice seeds came out peppery or piney, though it is a fruity strain and a fruity plant can only carry fruity. Now each strain has its own smell and one it can hide, and a seed picks from those two. Only bagseed, whose parents nobody knows, can still be anything. Part of the breeding rules for demo version 4, so nothing in today's game changes.

*Fixed 23 December 2026.* [Pull request 273](https://github.com/SubparSalad/FeloniousActivity/pull/273), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/f223459643e2).

**What was broken**

```diff
@@ StrainGenetics.cpp @@
! EScent RandomScent(FRandom& Random)
  {
!   return static_cast<EScent>(Random.Below(ScentCount));
  }
  …
  Genome.ScentCopies[0] = RandomScent(Random);
  Genome.ScentCopies[1] = RandomScent(Random);
```

Every plant carries two copies of its smell, one from each parent. When a seed wasn't settled yet, both copies came from `RandomScent`, which picks any smell in the game. `Random.Below(ScentCount)` rolls a number below the count of smells, and nothing in that line knows which strain it's for. So a fruity strain could roll pepper.

**What fixed it**

```diff
@@ StrainGenetics.cpp @@
+ EScent UnsettledScent(const FStrainLine& Line, FRandom& Random)
  {
+   if (Line.bHidesAnyScent)
+   {
+     return static_cast<EScent>(Random.Below(ScentCount));
+   }
+   return Random.Below(2) == 0 ? Line.Scent : Line.HiddenScent;
  }
```

The new function is handed `Line`, the strain's own sheet. `Random.Below(2)` is a coin toss: heads gives the strain's own smell, tails the one it hides. The `?` and `:` mean "if that's true, this one, otherwise that one". The hidden smell is a new column, `HiddenScent`, in the seed table, so it can be changed without touching code. Bagseed says `Any` there and keeps the old roll. A test grows thousands of seeds of each strain and fails if one smells of something its strain doesn't carry.

## The jeweler's scale was held to one decimal place

The note on the weight text said every weight has at most one decimal, but the jeweler's scale sold later reads to a hundredth of a gram, so following the note would have hidden what it is for. Now the note and the translation guide allow two decimals on that scale. The scale isn't in the game yet.

*Fixed 23 December 2026.* [Pull request 247](https://github.com/SubparSalad/FeloniousActivity/pull/247), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/21e7d72fbd73).

**What was broken**

```diff
@@ DT_ScreenText.csv @@
- Weight_Grams,…Every weight in the game. The number has one decimal place at most.
@@ translation.md @@
- | `{Weight}`,…**As Number** with at most one decimal place,…
```

`Weight_Grams` is the one line of text that every weight on screen goes through, and its note tells whoever
builds a screen how to write the number. A scale that reads in steps of 0.01 g needs two digits after the point,
and both the note and the translation guide allowed one.

**What fixed it**

```diff
@@ DT_ScreenText.csv @@
+ Weight_Grams,…"Every weight in the game. The number has one decimal place at most, or two on the jeweler's scale."
@@ translation.md @@
+ | `{Weight}`,…at most one decimal place (two on the jeweler's scale),…
```

Both now name the exception. Only the instructions changed, so whoever builds that scale's screen has to follow
them.

## The most even seeds scored worst for being even

Crossing two steady strains gave seeds that grow almost alike, and the game scored them 0 out of 100 for Consistency, below bagseed. Their own seeds, which come out all different, scored about 50. It was the wrong way round: breeders know the first cross as the even one and the next as the scattered one. Now Quiet Neighbor with Rent Party scores about 87, and the next cross about 17. Part of the breeding rules for demo version 4, so nothing in today's game changes.

*Fixed 23 December 2026.* [Pull request 273](https://github.com/SubparSalad/FeloniousActivity/pull/273), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/f223459643e2), [2](https://github.com/SubparSalad/FeloniousActivity/commit/5f876b0930e4).

**What was broken**

```diff
@@ StrainGenetics.cpp @@
  float StabilityOf(const FPlantGenes& Genes, const FGeneticsRules& Rules)
  …
! if (Genes.Genome.Copies[Trait][Slot][0] == Genes.Genome.Copies[Trait][Slot][1])
  {
    ++Matching;
  }
  …
  const float Stable = StabilityOf(Genes, Rules);
! Out.Stability = 100.f * Stable;
```

A plant has two copies of every gene. `StabilityOf` counted how many pairs match inside this one plant. That says how even the plant's *children* will be, because matching pairs are always passed on the same. The score is meant to say how even the plant's own *seed lot* is, which depends on its parents. A first cross gets one copy from each of two different strains, so its pairs don't match, and it scored 0 although every seed in the lot is nearly the same.

**What fixed it**

```diff
@@ StrainGenetics.cpp @@
+ const float Gap = Genome.Copies[Trait][Slot][0] - Genome.Copies[Trait][Slot][1];
+ Sum += Gap * Gap;
  …
  Genome.FounderStability = 0.5f * (Mom.FounderStability + Father.FounderStability);
+ Child.Evenness = EvennessOfCross(Mom, Father, Rules);
  …
+ Out.Stability = 100.f * Clamp01(Genes.Evenness);
```

The score now looks at the parents. A parent hands over one of its two copies, so only a pair that differs can make its seeds differ, and a small gap matters less than a big one. `Gap` is that difference for one pair, and `Gap * Gap` squares it, which is how spread is added up. `EvennessOfCross` turns the total from both parents into a number from 0 to 1, on the same scale as a seed packet, and the seed keeps it as `Evenness`.

The first try only counted matching pairs in the parents. That put the first cross on top, but it scored crosses too low, down to 9 for a lot whose real spread earned 62. A review caught it by growing the seeds and measuring them. A test does that now: it breeds lots of 200 seeds, measures how far they really spread, and fails if the score is more than 2 points off. Older saves have no `Evenness`, so they load with their strain's Stability instead.

## The scale showed buds that had already left the jar

When a jar shrank to less than what was on the scale, through a burp, a day of drying or the other player's hands, the scale didn't notice. It went on saying 3.5 g, and the bag sealed lighter than that, or was filled from the next harvest. Now the scale drops to what is really left, and pressing seal on a reading that has gone makes no bag. Nothing you can play yet shrinks a jar like that.

*Fixed 23 December 2026.* [Pull request 235](https://github.com/SubparSalad/FeloniousActivity/pull/235), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/2e4c2da816c8), [2](https://github.com/SubparSalad/FeloniousActivity/commit/ca06cf8b5637).

**What was broken**

```diff
@@ CraftModel.h @@
  struct FPan
  {
!   float TrueGrams = 0.f;
  };
@@ CraftModel.cpp @@
  bool SealBag(FPan& Pan, PlantSim::FBatch& Batch, …
  …
! if (!(Pan.TrueGrams > 0.f))
  …
! const float Taken = PlantSim::TakeGrams(Batch, Pan.TrueGrams);
```

`FPan` is the scale's pan, and `TrueGrams` is what sits on it. Those buds stay part of the jar's batch until the bag is sealed, so the pan should never hold more than the jar does. The pan's own grabs saw to that, but a burp, drying or the other player's hands shrank the batch without telling it. `SealBag` believed the old number, so the bag came out light, as `TakeGrams` gives no more than there is. If a new harvest had dried in the jar by then, the bag was filled from that instead.

**What fixed it**

```diff
@@ CraftModel.cpp @@
+ float SettlePan(FPan& Pan, const PlantSim::FBatch& Batch)
+ {
+   const float On = … Positive(Pan.TrueGrams) …;
+   const float Have = Positive(PlantSim::WeightGrams(Batch));
+   Pan.TrueGrams = Smaller(On, Have);
+   return On - Pan.TrueGrams;
+ }
```

`SettlePan` is new: it lowers the pan to what the jar still has, with `Smaller` picking the lower of the two weights. Whatever draws the scale has to call it before showing a number.

```diff
@@ CraftModel.cpp @@
+ const float ShownBefore = ScaleReading(Pan.TrueGrams, …);
+ const float CameOff = SettlePan(Pan, Batch);
  …
+ if (CameOff > RoundingHairGrams && ScaleReading(…) < ShownBefore)
+ {
+   return false;
+ }
```

`SealBag` now notes what the scale showed, then settles the pan. `&&` means "and": if buds came off (`CameOff`) and the number dropped, `return false` leaves without making a bag, so you can see the new weight and decide. `RoundingHairGrams` is half a milligram, so a tiny rounding leftover doesn't count as buds. The automated tests play out the second player, the emptied jar and the drying jar.

## The stash jar held buds too wet to sell

On the full demo's rules the buds behind the stash jar were cut wet and never dried, so they were too damp to sell and scored low. Nobody could see it yet: nothing played on those rules asks for a jar. The jar's buds are now dried first.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e956e8be40cb).

**What was broken**

```diff
@@ DayModel.cpp @@
  if (!PlantSim::Harvest(Grown, Strain, Rules, Rules.DefaultTrimQuality, Cut))
  {
      return false;
  }
  const float Weight = PlantSim::WeightGrams(Cut);
```

`StartingJar` grows a plant for you off screen, cuts it, and weighs what goes in the jar. `Harvest` cuts buds as wet
as the rules say, and on the full demo's rules that is three quarters water. Nothing hung them up to dry, so the
jar was filled straight from the cut.

**What fixed it**

```diff
@@ DayModel.cpp @@
+ if (Cut.Moisture > Rules.DryMoisture) // cut wet
+ {
+     …
+     while (Watched.BiologySpeed > 0.f && Cut.DryProgress < 1.f && Cut.DryingHours < Longest)
+     {
+         PlantSim::AdvanceBatchGameHour(Cut, Watched, 1.f);
+     }
+     …
+     PlantSim::MoveToJar(Cut);
+ }
```

Now, if the cut came out wet, the game lets the hours pass until the buds are dry, then moves them to the jar.
`while` repeats the line inside it as long as its condition holds, and `Longest` stops it after 90 days of
drying, so a rules row that can't dry buds can't freeze the game.

## The words about ripeness and moldy bags were wrong

The game's own words had two facts wrong: Plumber's lesson said a plant is ready when its little hairs turn from white to amber, and customers with a moldy bag complained of a stomach bug. Now the lesson points at the tiny resin heads, and the customers talk about a cough and a fever, the way the growing books have it.

*Fixed 23 December 2026.* [Pull request 203](https://github.com/SubparSalad/FeloniousActivity/pull/203), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/fef44c46be36).

**What was broken**

```diff
@@ DT_StoryScenes.csv @@
- Tut_Ready_01,…when the little hairs go from white to amber and it looks frosty, it's ready",…
@@ DT_Barks.csv @@
- Kai_BadBatch_01,… i've been sick since last night. …
```

These `.csv` files are tables written as plain text, one row to a line, with commas between the columns. The first row is Plumber's lesson on when to cut, and the second is a customer's text after a moldy bag. Hair color is only a hint of ripeness, so the lesson taught the wrong sign. The research notes also say moldy bud mostly causes chest trouble, such as a cough and a fever, not a stomach bug.

**What fixed it**

```diff
@@ DT_StoryScenes.csv @@
+ Tut_Ready_01,…orange hairs are just a hint. look at the tiny resin heads. …
@@ DT_Barks.csv @@
+ Kai_BadBatch_01,… i've been coughing since last night. …
```

Only words changed, no rules or numbers. The lesson now sends you past the hairs to the resin heads, and the customers' stomach troubles became coughs, wheezes and fevers. The journal note about the best day to cut was rewritten too.

## Two small burns could hide that a plant went thirsty

A harvest could remember "burnt" as the worst thing that happened to a plant when a dry pot had stressed it more, because a close lamp and too much food were both added up as burning. Now only the worse of the two counts.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/9bec95d3fd79).

**What was broken**

```diff
@@ PlantModel.cpp @@
- Count(Plant.Feed < Rules.FeedComfortMin ? ETrouble::Hungry : ETrouble::Burnt, FoodOk);
- Count(ETrouble::Burnt, 1.f - LampBurn);
```

`Count` adds a little stress to one trouble's running total, so the harvest can name the worst one. Too much
food and a lamp that is too close both burn a plant, and each line added to the same `Burnt` total. A plant
with both was charged twice, so two small burns could add up to more than a long thirst.

**What fixed it**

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

## A fix moved the strain pick and made the first rent depend on it

Before the story for versions 4 and 5 was merged, an earlier fix moved the choice of strain ahead of the first seed, so the first rent could hang on a pick made before you had grown anything. Some lines also promised a number of days, in a demo where plants live many times faster than real ones. Now the first plant is always the starter strain, the three strains are offered the morning after the first harvest, and those lines no longer promise a number of days.

*Fixed 22 December 2026.* [Pull request 123](https://github.com/SubparSalad/FeloniousActivity/pull/123), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/e1f780f7f383).

**What was broken**

```diff
@@ DT_StoryScenes.csv @@
- Plumber_Strains_01,…"three packets on the shelf. pick one. …,Room.Closet.Opened,,…
- Tut_Dry_01,…,"hang it upside down, like a bat. it needs a few days",…
```

The first row came from the earlier fix: it offered three strains as soon as the closet opened, so even the first seed was a choice, and the first rent could hang on it. The second row promises a few days of drying. In the game each hour moves a hanging harvest on by many hours (`BiologySpeed`), so drying is over much sooner than that.

**What fixed it**

```diff
@@ DT_StoryScenes.csv @@
+ Plumber_Strains_01,…"next one's your pick. …,Time.Morning,Story.Tutorial.Harvested,…
+ Tut_Dry_01,…,"hang it upside down, like a bat. it takes as long as it takes",…
```

The offer is back on the morning after the first harvest, so everybody's first plant is the starter strain. Whether the second seed ripens before the demo ends hangs on `BiologySpeed`, how fast plants grow, which is 18 in the demo today, up from 10. The lines about drying, curing, topping and mites no longer name a number of days, so they stay true however `BiologySpeed` is tuned.

## Opening a jar over and over dried fresh buds at once

Opening a curing jar over and over dried the buds on the spot: fifteen openings in a row turned buds fresh off the plant into buds ready to sell. Now a jar never dries them faster than hanging them in a good spot would, and it still saves a batch that went in a little too damp. Curing in jars isn't playable yet.

*Fixed 22 December 2026.* [Pull request 154](https://github.com/SubparSalad/FeloniousActivity/pull/154), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/0dd8461d7871).

**What was broken**

```diff
@@ PlantModel.cpp @@
  void Burp(FBatch& Batch, const FRules& Rules)

-     Batch.Moisture -= Clamp01(Rules.BurpExchange) * (Batch.Moisture - Rules.RoomMoisture);
```

`Burp` runs when you open a jar to let the damp air out, and `Moisture` is how much water is still in the buds. `-=` takes an amount away, here 15 percent (`BurpExchange`) of the gap between the buds and the room. It did that at every opening, whether any time had passed or not. So fifteen openings with the clock standing still made fresh buds dry enough to sell.

**What fixed it**

```diff
@@ PlantModel.cpp @@
+ const float Aired = Batch.Moisture - … * (Batch.Moisture - Rules.RoomMoisture);

+ const float DryHours = Rules.IdealDryDays * static_cast<float>(HoursPerDay);
+ const float OnTheLine = Batch.DryProgress + (DryHours > 0.f ? Batch.CureHours / DryHours : 0.f);
+ Batch.Moisture = Smaller(Batch.Moisture, Larger(Aired, MoistureForProgress(OnTheLine, Rules)));
```

`Aired` is how damp the buds would be after this opening, worked out the old way. `OnTheLine` is how far their drying would have got if their time in the jar had been spent hanging in a good spot, and `MoistureForProgress` turns that into how damp they would be. `Larger` picks the damper of the two, so openings can't get them drier than that, and `Smaller` makes sure an opening never adds water. The automated tests open a wet jar a hundred times in a row and find the water still there, and check that a jar closed a little too soon can still be saved.

## Pollen made a plant's buds swell by half on the spot

The hour pollen reached a flowering plant, its buds swelled by half on the spot, though pollen is meant to leave them lighter. Very young buds also looked fuller to gray mold than they were. Now the buds keep their size and only fill out more slowly from then on, for demo version 4, which is not in the game yet.

*Fixed 22 December 2026.* [Pull request 154](https://github.com/SubparSalad/FeloniousActivity/pull/154), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d81f2014a9d4).

**What was broken**

```diff
@@ StrainGenetics.cpp @@
  else if (Genes.bSeeded)
  {
    …
-   Out.MaxDryYieldGrams *= 1.f - Clamp01(Rules.SeededYieldLoss);
@@ PlantModel.cpp @@
! Look.BudFill = … ? Plant.BudGrams / Strain.MaxDryYieldGrams : 0.f;
```

`MaxDryYieldGrams` is the plant's full yield: about how much dry bud it has by the time it ripens, after perfect care. For a pollinated plant (`bSeeded`) the demo's numbers shrank it by 35%, the part that goes into seeds. But `BudFill`, how full the buds look, is the grams on the plant now divided by that same number. Dividing by a smaller number gives a bigger answer, so the buds jumped by half without gaining a gram. The rules for gray mold measure buds the same way and read the bigger number too, though that only mattered for buds under a tenth full.

**What fixed it**

```diff
@@ StrainGenetics.cpp @@
+ Out.BudGrowthShare = 1.f - Clamp01(Rules.SeededYieldLoss);
@@ PlantModel.h @@
+ float BudGrowthShare = 1.f; // share of the bud growth that ends up as buds; …
@@ PlantModel.cpp @@
+ Plant.BudGrams += Strain.MaxDryYieldGrams * Strain.BudGrowthShare * …
```

The full yield now stays as it was, and a new number, `BudGrowthShare`, says how much of the new growth turns into bud. It starts at 1, meaning all of it, and drops to 0.65 for a pollinated plant in the demo. The `+=` adds each hour's growth to the buds, now multiplied by that share. The automated tests check that the buds look the same right before and right after pollen arrives, and stay smaller than on a plant with no seeds.

## Selling buds still wet paid far better than drying them

Buds still wet from the harvest can't be bagged any more, for demo version 4, not in the game yet. Fresh off the plant they weigh about three and a half times what they do once dried, so skipping the drying line was the best deal in the game: one Rent Party harvest sold wet made $560 with half of it still left over, against $286 dried. Versions one to three play exactly as before.

*Fixed 22 December 2026.* [Pull request 146](https://github.com/SubparSalad/FeloniousActivity/pull/146), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d698fa4192ad).

**What was broken**

```diff
@@ CraftModel.cpp @@
  bool SealBag(FPan& Pan, PlantSim::FBatch& Batch, …
  …
  const PlantSim::FQuality Quality = PlantSim::GradeBatch(Batch, PlantRules);
! const float Taken = PlantSim::TakeGrams(Batch, Pan.TrueGrams);
```

`SealBag` turns what is on the scale into a bag. It first got a report card, `Quality`, which includes a yes or no called `bReadyToSell`, meaning dry enough to sell. Then it took the grams out of the harvest without ever reading that answer. In the full demo buds come off the plant three quarters water, so a wet bag was mostly water at the price of bud.

**What fixed it**

```diff
@@ CraftModel.cpp @@
  const PlantSim::FQuality Quality = PlantSim::GradeBatch(Batch, PlantRules);
+ if (!Quality.bReadyToSell)
+ {
+   return false; // still wet: buyers pay by the gram, and most of these grams are water
+ }
```

`!` means "not", so if the buds are not ready to sell, `return false` stops here, before a gram moves. Ready means at most 15% water, and version one's buds come off the plant drier than that, so it plays as before. The automated tests try to bag after every hour of drying.

## The strain pick came too late, and some scenes were mistimed

The choice between three strains came after the first harvest, too late for that second seed to ripen before the demo ended, and scenes with Kai, Lenny and Doreen could play at the wrong moment. The choice was moved ahead of the first seed, and the scenes got stricter rules. A later change moved the choice back, and faster plants added the same day give that second seed time.

*Fixed 22 December 2026.* [Pull request 123](https://github.com/SubparSalad/FeloniousActivity/pull/123), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/afe7290780bc).

**What was broken**

```diff
@@ DT_StoryScenes.csv @@
- Plumber_Strains_01,…"next one's your pick. …,Time.Morning,Story.Tutorial.Harvested,…
! Kai_Tacos_01,…,7,Time.Morning,Story.Kai.Visited,5,…
! Doreen_OutageWarm_01,…,Power.Outage,Story.Doreen.Friendly,5,…
```

Each of these table rows starts a scene, and names the event that starts it and a flag that must be set first. The offer of three strains waited for the morning after the first harvest, and the demo's plants then grew too slowly for a seed planted that late to ripen. Kai's breakfast started by the clock on day 7 or later, whether or not the door's list had Kai coming. Doreen's scene started the moment the power went out, even with a customer at the door.

**What fixed it**

```diff
@@ DT_StoryScenes.csv @@
+ Plumber_Strains_01,…"three packets on the shelf. pick one. …,Room.Closet.Opened,,…
@@ DT_HallVisits.csv @@
+ Doreen_Outage,5,Doreen,None,PowerOutage,0,Friendly,…,Doreen_OutageWarm,…
@@ HallwayModel.h @@
+ PowerOutage,      // the power has just gone out in the building
@@ Data/Story/README.md @@
+ - **Who comes to the door:** … starts from that visit, never from the clock, …
+ - **Sharing a moment:** … Read every OnlyIf at the moment the event happens, before any of those scenes plays. …
```

The strain offer moved to the moment the closet first opens, though a later change the same day put it back. Doreen now has visits in the door's own list, for a new cause named `PowerOutage`, so she waits at home while a customer is at your door. For Kai the story guide got a rule: a scene that a visit plays starts from that visit and never from the clock. Lenny got another: every `OnlyIf`, the column naming that flag, is read before any scene of that moment plays, so one scene can't switch on the next in the same visit. The same change also reworded lines that took things for granted, such as a rug you might never buy, and made the story check stricter.

## A light bag could be sold as a full one

The handover took a bag's weight and grade from whatever called it, so a light bag could have passed as full, or a modified game could have passed a gram off as an eighth. A price or cash amount that wasn't a real number could set the price or the cash to something nobody asked for. Now the server reads the sealed bag's true weight and grade itself, and an impossible number is refused.

*Fixed 21 December 2026.* [Pull request 40](https://github.com/SubparSalad/FeloniousActivity/pull/40), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/26ddb8dc31b7).

**What was broken**

```diff
@@ EconomyComponent.cpp @@
- EEconomyOfferResult UEconomyComponent::OfferBag(int32 OrderId, float Grams, EProductGrade Grade)

-     Bag.Grams = Grams;
-     Bag.Grade = static_cast<PlantSim::EGrade>(Grade);
```

This is the handover, where a bag is offered to the customer at the door. The weight (`Grams`) and the grade were handed in by whatever called it, and the code believed them without looking at the bag the player holds. So if the numbers came from a player's game, a changed game could sell a gram as an eighth. If they came from the scale, a bag it read high could pass as full.

```diff
@@ EconomyComponent.cpp @@
- const EconomySim::FCents Set = … EconomyRows::ToCents(PricePerGramUSD));

- Model.Cash = FMath::Max<int64>(0, EconomyRows::ToCents(CashUSD));
```

Money is kept in whole cents, and `ToCents` turned dollars into cents without asking what it had been given. Computers have special values for "not a number" and infinity, and C++ makes no promise about what whole number comes out of one.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+ FBag BagForSale(const CraftSim::FBag& Sealed)

+     Bag.Grams = Sealed.TrueGrams;
+     Bag.Grade = Sealed.Quality.Grade;

+ if (!std::isfinite(Dollars) || std::fabs(Dollars) > MaxDollars)
+ {
+     return false;
+ }
```

The handover now takes the server's own sealed bag, and `BagForSale` reads what is really in it (`TrueGrams`) and the grade it was sealed with, whatever the scale showed. The old way of passing in a weight stays only as `DebugOfferBag`, a test tool that gameplay doesn't call. `isfinite` is false for "not a number" and infinity, `!` means "not" and `||` means "or". So those, and absurdly large amounts, are turned away, and the price or the jar stays as it was. The automated tests check that a one gram bag can't be sold as an eighth.

## One impossible number could ruin the plant and its save

A pour, plant food or lamp setting that wasn't a real number (such as "not a number", from a bug or a modified game) could break the plant for the rest of the run and stop its pot from loading. Now the game refuses it and leaves the plant as it was. Odd trim scores and drying speeds are caught too.

*Fixed 21 December 2026.* [Pull request 40](https://github.com/SubparSalad/FeloniousActivity/pull/40), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5224d3cdf8aa).

**What was broken**

```diff
@@ PlantModel.cpp @@
  float AtLeast(float Value, float Floor)
  {
!     return Value < Floor ? Floor : Value;
  }

!     const float Poured = AtLeast(PotShare, 0.f);
      float NewWater = Plant.Water + Poured;
```

`AtLeast` stops a number going below a floor: if `Value` is under `Floor` it gives back `Floor`, and otherwise `Value`. That made a pour below zero count as nothing. But "not a number" isn't smaller than anything, so the test was false and it went straight through into the pot's water. Every sum with it comes out "not a number" too, so the water was broken for good, and a save holding it wouldn't load.

**What fixed it**

```diff
@@ PlantModel.cpp @@
+ bool IsReal(float Value)
+ {
+     return std::isfinite(Value);
+ }

+ if (!IsReal(PotShare))
+ {
+     return;
+ }
@@ PlantGrowthComponent.cpp @@
+ if (!FMath::IsFinite(PotShare))
+ {
+     // The model refuses it too; this says where it came from.
+     ReportProblem(TEXT("Add Water was given a pour that isn't a real number, …"));
```

`std::isfinite` is true for a real number and false for "not a number" and infinity, and `!` means "not". The pot now turns a bad pour away with a message on screen, and the plant rules underneath refuse it too. `return` leaves at once, so the water is never touched. Plant food, lamp numbers, trim scores and drying speed got the same kind of check, and the automated tests throw all three kinds of impossible number at the rules.

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
