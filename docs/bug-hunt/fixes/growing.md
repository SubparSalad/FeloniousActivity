<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Growing, drying and bagging

The rules for the plant, the lamp, the jar, the scale and the bags.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**21 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A bag the scale read as right was marked light](#a-bag-the-scale-read-as-right-was-marked-light)
- [A lamp swapped during a long skip wasn't noticed](#a-lamp-swapped-during-a-long-skip-wasnt-noticed)
- [A lamp switching every six hours made a plant flower](#a-lamp-switching-every-six-hours-made-a-plant-flower)
- [A pinch on the scale counted buds the jar no longer had](#a-pinch-on-the-scale-counted-buds-the-jar-no-longer-had)
- [A ripe plant with no buds could be cut for an empty batch](#a-ripe-plant-with-no-buds-could-be-cut-for-an-empty-batch)
- [An empty pot went on growing after the harvest](#an-empty-pot-went-on-growing-after-the-harvest)
- [Every guest's computer grew a plant of its own](#every-guests-computer-grew-a-plant-of-its-own)
- [Guests ran their own drying tray and money](#guests-ran-their-own-drying-tray-and-money)
- [News from the pot arrived before the plant's new look](#news-from-the-pot-arrived-before-the-plants-new-look)
- [One bag could be paid for by two customers](#one-bag-could-be-paid-for-by-two-customers)
- [One plant could fill two drying trays](#one-plant-could-fill-two-drying-trays)
- [The jeweler's scale was held to one decimal place](#the-jewelers-scale-was-held-to-one-decimal-place)
- [The scale showed buds that had already left the jar](#the-scale-showed-buds-that-had-already-left-the-jar)
- [The words about ripeness and moldy bags were wrong](#the-words-about-ripeness-and-moldy-bags-were-wrong)
- [A fix moved the strain pick and made the first rent depend on it](#a-fix-moved-the-strain-pick-and-made-the-first-rent-depend-on-it)
- [Opening a jar over and over dried fresh buds at once](#opening-a-jar-over-and-over-dried-fresh-buds-at-once)
- [Pollen made a plant's buds swell by half on the spot](#pollen-made-a-plants-buds-swell-by-half-on-the-spot)
- [Selling buds still wet paid far better than drying them](#selling-buds-still-wet-paid-far-better-than-drying-them)
- [The strain pick came too late, and some scenes were mistimed](#the-strain-pick-came-too-late-and-some-scenes-were-mistimed)
- [A light bag could be sold as a full one](#a-light-bag-could-be-sold-as-a-full-one)
- [One impossible number could ruin the plant and its save](#one-impossible-number-could-ruin-the-plant-and-its-save)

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
