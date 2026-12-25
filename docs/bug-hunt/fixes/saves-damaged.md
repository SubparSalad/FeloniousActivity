<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Damaged saves and impossible numbers

What the game does with a save file that was damaged or edited by hand, and with numbers too wild for any save to hold.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**22 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A newer plant in a second pot read as a broken save](#a-newer-plant-in-a-second-pot-read-as-a-broken-save)
- [A bag with a made-up grade stopped the cash and orders loading](#a-bag-with-a-made-up-grade-stopped-the-cash-and-orders-loading)
- [A giant lamp number made the saved plant impossible to load](#a-giant-lamp-number-made-the-saved-plant-impossible-to-load)
- [A pot that had stopped saving still offered its harvest](#a-pot-that-had-stopped-saving-still-offered-its-harvest)
- [A rent day set far off made the cash and orders impossible to load](#a-rent-day-set-far-off-made-the-cash-and-orders-impossible-to-load)
- [A save copy pasted back over the folder loaded a third moment](#a-save-copy-pasted-back-over-the-folder-loaded-a-third-moment)
- [A save edited by hand could lose everything you did after loading it](#a-save-edited-by-hand-could-lose-everything-you-did-after-loading-it)
- [A test bag or a far-off minute made a save that would not load](#a-test-bag-or-a-far-off-minute-made-a-save-that-would-not-load)
- [An edited save could cut bud with no strength number](#an-edited-save-could-cut-bud-with-no-strength-number)
- [An edited save could leave a pot that would not save again](#an-edited-save-could-leave-a-pot-that-would-not-save-again)
- [Changes from another copy of the save could be mixed into yours](#changes-from-another-copy-of-the-save-could-be-mixed-into-yours)
- [The game saved numbers too big for it to load again](#the-game-saved-numbers-too-big-for-it-to-load-again)
- [A bag you had sold could come back after a damaged save](#a-bag-you-had-sold-could-come-back-after-a-damaged-save)
- [A damaged save could hold a traffic stop with no reason](#a-damaged-save-could-hold-a-traffic-stop-with-no-reason)
- [A damaged save could make the rival crew play years in one go](#a-damaged-save-could-make-the-rival-crew-play-years-in-one-go)
- [A damaged save said one change was lost, even when it was a hundred](#a-damaged-save-said-one-change-was-lost-even-when-it-was-a-hundred)
- [A damaged save with wild money loaded once and never again](#a-damaged-save-with-wild-money-loaded-once-and-never-again)
- [A full week at a front could make a save that wouldn't load](#a-full-week-at-a-front-could-make-a-save-that-wouldnt-load)
- [A garbled save could load as a brand new cash jar or an empty pot](#a-garbled-save-could-load-as-a-brand-new-cash-jar-or-an-empty-pot)
- [A save with more Nerve than there can be loaded as good](#a-save-with-more-nerve-than-there-can-be-loaded-as-good)
- [An older game could write over a newer game's damaged save](#an-older-game-could-write-over-a-newer-games-damaged-save)
- [Impossibly big numbers in a damaged save loaded as good](#impossibly-big-numbers-in-a-damaged-save-loaded-as-good)

## A newer plant in a second pot read as a broken save

A save with a plant this page can't grow in the second or third pot said it couldn't be read. It now says it is from a newer game, as for the first pot.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5f47eecdd506).

**What was broken**

```diff
@@ GameSave.cpp @@
- if (!SaveSim::ReadPlant(*Section, Saved, Problem) || !PutIn(InPot, Saved))
- {
-   OutWhy = "BadSave";
```

Two different troubles shared one answer: bytes that can't be read, and a plant this page has never heard of.

**What fixed it**

```diff
@@ GameSave.cpp @@
+ if (!PutIn(InPot, Saved))
+ {
+   OutWhy = "NewerSave";
```

They are asked one after the other now, and the unknown plant gets its own answer, "from a newer game".

## A bag with a made-up grade stopped the cash and orders loading

A bag offered with a grade that isn't one of the five could end up in the save, on an order still being haggled over or in what a regular remembered. While it was there, the cash, the orders and the regulars all refused to load. Only a debug call or a slip in a Blueprint could make such a bag. It is now refused at the door.

*Fixed 23 December 2026.* [Pull request 240](https://github.com/SubparSalad/FeloniousActivity/pull/240), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8fccc029015b).

**What was broken**

```diff
@@ EconomyComponent.cpp @@
  if (!HasServerAuthority() || !bRowsLoaded)
  {
      return EEconomyOfferResult::NotAtDoor;
  }
  …
! const EconomySim::EOfferResult Result = EconomySim::OfferBag(Model, Setup, OrderId, Bag, Events);
```

Every bag offered to a customer goes through this code. The `!` line hands it on to the selling rules, and nothing above it looked at the bag's grade. While a customer haggles, their order keeps the bag, and from version 3 the regular who buys a bag also remembers its grade. So a grade outside the five could go into the save. Loading refuses such a grade as damage, and with it the whole cash and orders part.

**What fixed it**

```diff
@@ EconomyComponent.cpp @@
+ const int32 Grade = static_cast<int32>(Bag.Grade);
+ if (Grade < 0 || Grade >= EconomySim::GradeCount)
+ {
+     ReportProblem(TEXT("a bag was offered with a grade that isn't one of the five (Shake to Exotic), …
+     return EEconomyOfferResult::NotAtDoor;
+ }
```

`static_cast<int32>` turns the grade into a plain number so it can be checked. `GradeCount` is 5, so anything below 0 or from 5 up is refused (`||` means "or"). A message says why, and `return` leaves before the order, the customer or the save is touched.

## A giant lamp number made the saved plant impossible to load

A lamp setting that was a real number but in the trillions was accepted, saved with the pot, and then refused on loading, so the plant was gone for good. The pot now turns such a number down and keeps the lamp it had.

*Fixed 23 December 2026.* [Pull request 240](https://github.com/SubparSalad/FeloniousActivity/pull/240), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8fccc029015b).

**What was broken**

```diff
@@ PlantGrowthComponent.cpp @@
- if (!PlantSim::IsUsableLamp(PlantSim::FLamp{ InLamp.LightOutput, … }, InLampHeightAboveSoilCm))
  {
-     ReportProblem(TEXT("Set Lamp was given a number that isn't a real number, so the lamp was left as it was."));
      return;
  }
  Lamp = InLamp;
```

This is the code that changes the lamp over a pot. `!` means "not": the lamp was turned away only when `IsUsableLamp` said no, and it asked only that each number was a real one, not infinity or "not a number". Loading a save has a second rule: nothing bigger than a trillion. So a number like ten trillion passed here, went into the save with the pot, and was refused every time the game tried to load it. Only a slip in a Blueprint or a modified game would send one.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
+ const bool bFitsInASave = SaveSim::Limits::IsNumber(InLamp.LightOutput) && SaveSim::Limits::IsNumber(InLamp.BestDistanceCm)
+     && SaveSim::Limits::IsNumber(InLamp.BurnDistanceCm) && SaveSim::Limits::IsNumber(InLampHeightAboveSoilCm);
+ if (!bFitsInASave || !PlantSim::IsUsableLamp(PlantSim::FLamp{ InLamp.LightOutput, … }, InLampHeightAboveSoilCm))
  {
      …
      return;
  }
```

`IsNumber` is the same test that loading uses, so a number that couldn't be loaded back is now refused on the way in. `&&` means "and", `||` means "or". When it is refused, `return` leaves before anything changes, so the pot keeps the lamp it had and a message says why.

## A pot that had stopped saving still offered its harvest

A pot that has stopped saving (its saved plant couldn't be loaded, or a number in it got too big for a save) refused to be harvested, but Can Harvest still said yes, so a prompt built on it offered a cut that did nothing. The tray did the same: it showed its grams and gave none. Now Can Harvest says no for such a pot, on a guest's PC too, and the tray has Can Take Product to ask before offering its buds.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c3379042789d).

**What was broken**

```diff
@@ PlantGrowthComponent.cpp @@
  bool UPlantGrowthComponent::CanHarvest() const
  {
-     if (!Look.bHasPlant)
      {
          return false;
      }
```

The words over a plant ask `CanHarvest` whether to offer a cut. `!` means "not", so this says no when there is no plant, and goes on to look for buds when there is one. Cutting asks one more question: is this pot still being saved? If it isn't, the cut is refused, or one plant could give two crops, one now and one from the save. `CanHarvest` never asked that. So the game offered the harvest, you pressed the key, and nothing happened.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
+     // A pot that isn't being saved refuses the cut (Harvest Into says why), so don't offer one.
+     if (!Look.bHasPlant || Look.bNotBeingSaved)
      {
          return false;
      }
```

`||` means "or": no plant, or a pot that isn't being saved, and the answer is no.

```diff
@@ PlantGrowthComponent.cpp @@
+ void UPlantGrowthComponent::StopSaving()
+ {
+     // Only the server knows this, so it is sent with the look: a guest's PC has to know it too.
+     bKeepSaveUntouched = true;
+     Look.bNotBeingSaved = true;
```

`Look` is what every player's PC is told about the plant, such as its height and its buds. Saving happens on the host's PC only, so a guest's PC had no way to know that it had stopped. Now the look says so too. The tray had the same fault and got the same cure.

## A rent day set far off made the cash and orders impossible to load

If the bills table was changed so that rent was due more than two million days away, or rents came that far apart, the run saved, but its cash and orders could never be loaded again. A big enough gap even overflowed the day counter. Now the game refuses a first rent day or a gap longer than a year when the run starts, the same limit the data check uses.

*Fixed 23 December 2026.* [Pull request 224](https://github.com/SubparSalad/FeloniousActivity/pull/224), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/15357f38be2d).

**What was broken**

```diff
@@ EconomyModel.cpp @@
- if (Bill.IntervalDays < 1)
  {
-     Problems.push_back(Where + "IntervalDays must be 1 or more");
  }
- if (Bill.FirstDueDay < 1)
  {
-     Problems.push_back(Where + "FirstDueDay must be 1 or later");
  }
```

Before a run starts, the game checks the bills table, `DT_Bills`, which says when each bill, such as rent, is first due (`FirstDueDay`) and how many days pass between payments (`IntervalDays`). `Problems.push_back` adds a complaint to a list, and the game won't start a run while the list has anything in it. Both checks only asked that the number wasn't too small, so rent first due on day 3,000,000 passed. That day number went into the save, but loading takes any day past two million for damage, so the cash and orders could never be loaded again.

```diff
@@ EconomyModel.cpp @@
! State.NextDueDay += std::max(1, Bill.IntervalDays);
```

Each time rent is paid, this line adds the gap to the next due day. With a gap close to the biggest number the counter holds, about two billion, the sum doesn't fit, which is called overflowing.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+ constexpr int MostDays = 365;
+ if (Bill.IntervalDays < 1 || Bill.IntervalDays > MostDays)
  {
+     Problems.push_back(Where + "IntervalDays must be 1 to 365");
  }
+ if (Bill.FirstDueDay < 1 || Bill.FirstDueDay > MostDays)
  {
+     Problems.push_back(Where + "FirstDueDay must be 1 to 365");
  }
```

`MostDays` is a name for 365, the limit the project's data check, `Tools/check-data.py`, already held this table to. `||` means "or", so a number is now refused if it is under 1 or over 365. A table like that is now reported before the run begins, so no run saves a rent day it can't load. The automated tests try 365, which is accepted, and 366, which is reported.

## A save copy pasted back over the folder loaded a third moment

Putting a kept copy of your save back by pasting it over the save folder could load neither the copy nor the run you had left. It loaded a third moment: the spare file the newer run had left in the folder. The same happened when only the main file was put back. Now the copy you put back is the run that loads, the game's log says which file it passed over, and that file is kept as `Run.fasave.other` in case it was the run you wanted.

*Fixed 23 December 2026.* [Pull request 224](https://github.com/SubparSalad/FeloniousActivity/pull/224), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/6faf600925b4), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b39104cbfed3).

**What was broken**

```diff
@@ SaveStore.cpp @@
  // .next file, so every candidate is read and the newest good one wins.
  …
  const std::string Candidates[] = { SnapshotName(), NextName(), BackupName() };
  …
! if (!bFoundGood || ReadSequence > Sequence)
```

A save is a few files: the main one, a spare that is the main file from one tidy-up earlier, and a journal of the newest changes. The loader read each copy it found and kept the one with the highest change number (`ReadSequence`), meaning the newest. That's right after a crash, but pasting a kept copy over the folder only replaces files with the same names. So when the copy had no spare of its own, or only the main file was put back, the newer run's spare stayed behind, and if its number was higher, it won.

**What fixed it**

```diff
@@ SaveStore.cpp @@
+ if (Name == BackupName() && bMainGood)
+ {
+     if (ReadSequence > MainSequence)
+     {
+         …
+         Report.Notes.push_back(Name + " is from a later moment than " + SnapshotName() + …);
+     }
+     continue;
+ }
  …
+ if (bSparePassedOver && Storage.Rename(BackupName(), OtherCopyName()))
```

`bMainGood` notes that the main file was read and was fine. After that the spare is never chosen over it, because a spare that claims to be newer must come from another copy of the run, and `continue` skips the line that would pick it. The spare still counts when the main file is missing or damaged. A later change added the last line, which renames the passed-over file to `Run.fasave.other`, so a wrong guess can't throw anything away.

## A save edited by hand could lose everything you did after loading it

A save file edited by hand to claim the very highest change number loaded like any other, and then everything you did afterwards could be gone at the next start, without a word. Somebody passing a save around could do that to whoever opened it. Now the game has its own limit, far below that highest number. A file that claims more is refused as damaged, and with a file exactly at the limit the game stops saving and marks the save as damaged, so your changes aren't lost in silence.

*Fixed 23 December 2026.* [Pull request 224](https://github.com/SubparSalad/FeloniousActivity/pull/224), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/05ba144c3495), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b39104cbfed3).

**What was broken**

```diff
@@ SaveStore.cpp @@
! const std::uint64_t LastSequence = Body.U64();
  …
  ++Sequence;
  return AppendRecord(EncodeJournalRecord(Sequence, Effective));
  …
  if (Record.Sequence <= Sequence)
  {
      continue; // already in the snapshot
  }
```

Every change the game saves gets a number one higher than the last, so loading can tell which changes the full save already holds. The first line read the full save's number from the file and took it as true, whatever it said. `++` adds one, and adding one to the biggest number the counter can hold, about 18 billion billion, wraps round to 0. So the next changes got numbers far below the file's, and `continue` skipped them at the next start as already included.

**What fixed it**

```diff
@@ SaveStore.h @@
+ inline constexpr std::uint64_t HighestSequence = std::uint64_t(1) << 62;
```

```diff
@@ SaveStore.cpp @@
+ if (LastSequence > HighestSequence)
+ {
+     return EDecode::Damaged; // not a number the game ever wrote
+ }
```

`<< 62` doubles the number 1 sixty-two times, which puts `HighestSequence` at a quarter of the biggest number. That is still far more changes than any game will ever make. A file that claims more was made by hand, so it now counts as damaged: the backup is tried, and with no good copy the file is left as it is and nothing loads.

```diff
@@ SaveStore.cpp @@
+ if (Sequence >= HighestSequence)
+ {
+     bCanWrite = false;
+     WhyNoWriting = ESaveProblem::Damaged;
+     return false;
+ }
```

A second commit closed the gap at the limit itself. A file that claims exactly the limit may still load, but the next change would get a number the next start refuses. So the game now stops saving first and marks the save as damaged.

## A test bag or a far-off minute made a save that would not load

Offering a test bag with a safety score that wasn't a number, or moving the money clock further on than a save can hold, could write a save that would not load again: its cash and orders were refused at the next start. Now both calls are turned down, with a red message that says why.

*Fixed 23 December 2026.* [Pull request 209](https://github.com/SubparSalad/FeloniousActivity/pull/209), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/06a99bd840fc).

**What was broken**

```diff
@@ EconomyComponent.cpp @@
  void UEconomyComponent::AdvanceToMinute(int64 Minute)
  {
      …
!     EconomySim::AdvanceTo(Model, Setup, Minute, Events);
  …
- Bag.Safety = Safety;
```

This part of the game keeps the cash and the orders, and saves them as they change. `AdvanceToMinute` runs its clock on to the minute it is given, and the test call `Debug Offer Bag` makes up a bag with whatever safety score it is handed. Neither looked at the value, and when a customer haggles, the order keeps that bag, score and all. Loading does look: it refuses a minute further off than a save can hold, and a safety score that is below zero or isn't a real number. So the game saved what it would later turn away.

**What fixed it**

```diff
@@ EconomyComponent.cpp @@
+ if (!SaveSim::Limits::IsMinute(Minute))
+ {
+     …
+     ReportProblem(…);
+     return;
+ }
  …
+ if (!FMath::IsFinite(Safety))
+ {
+     …
+     ReportProblem(…);
+     return EEconomyOfferResult::NotAtDoor;
+ }
+ Bag.Safety = FMath::Clamp(Safety, 0.f, 100.f);
```

`IsMinute` is the same question loading asks about a minute, and `!` means "not". A minute that fails it gets a red message from `ReportProblem`, and `return` leaves before the clock moves. `IsFinite` asks whether the score is an ordinary number, and not infinity or the computer's "not a number". An ordinary one is then squeezed between 0 and 100 by `Clamp`, so a score below zero can't get in either.

## An edited save could cut bud with no strength number

A save edited by hand with impossible totals for the flowering weeks cut a harvest whose strength was not a number, so the bag had no real grade. The averages are now held between nothing and full before they are used.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/2521b6e4630c).

**What was broken**

```diff
@@ PlantModel.cpp @@
- const float AverageStress = bHasStats ? Plant.FlowerStressSum / Plant.FlowerStatHours : Plant.Stress;
- const float AverageLight = bHasStats ? Plant.FlowerLightSum / Plant.FlowerStatHours : Plant.LastDailyLight;
```

While a plant flowers, the game adds up how stressed it was and how much light it got, hour by hour. At the cut it
divides each total by the hours to get an average between 0 and 1. A file could hold totals so wrong that the
division gave "infinity", and the strength sum after it then had no answer.

**What fixed it**

```diff
@@ PlantModel.cpp @@
+ const float AverageStress = bHasStats ? Clamp01(Plant.FlowerStressSum / Plant.FlowerStatHours) : Plant.Stress;
+ const float AverageLight = bHasStats ? Clamp01(Plant.FlowerLightSum / Plant.FlowerStatHours) : Plant.LastDailyLight;
```

`Clamp01` squeezes each average into the range 0 to 1, which is where every real average already is.

## An edited save could leave a pot that would not save again

A save edited by hand to give a ripe plant an impossible size made a pot that the game could no longer save: within an hour its bud weight became a huge number below zero. Buds now grow from a size between nothing and full, whatever the save says.

*Fixed 23 December 2026.* [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6145e800d2a4).

**What was broken**

```diff
@@ PlantModel.cpp @@
- Plant.BudGrams += … * Plant.Frame * BudCare * Creep * Hours / FloweringHours;
```

`Frame` is how big the plant has grown, from 0 (nothing) to 1 (full size). The game keeps it in that range while
the plant grows, but a ripe plant has stopped growing, so a wrong number from a file was used as it was. A size of
minus a million million made the buds "grow" backwards just as fast.

**What fixed it**

```diff
@@ PlantModel.cpp @@
+ Plant.BudGrams += … * Clamp01(Plant.Frame) * BudCare * Creep * Hours / FloweringHours;
```

`Clamp01` squeezes a number into the range 0 to 1. Every plant the game grew itself is already in that range, so
nothing changes for them.

## Changes from another copy of the save could be mixed into yours

If one file of another copy of the same run landed in the save folder on its own (copied by hand, or by a sync program that moves one file at a time) and that file was the list of latest changes, the game could put the other copy's changes on top of this one's: cash from one moment, bags from another. It only happened when the other copy's change numbers happened to follow on from this one's. Now the list of changes says which save file it goes on from, and beside any other save file it is left out. If it held newer changes than the save, the game's log says so and a copy of the list is kept. A save from before this fix still loads, latest changes included.

*Fixed 23 December 2026.* [Pull request 224](https://github.com/SubparSalad/FeloniousActivity/pull/224), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/95f0e8528c4c).

**What was broken**

```diff
@@ SaveStore.cpp @@
-     if (bMissing || Record.Sequence != Sequence + 1)
      {
  …
          continue;
      }
      Sequence = Record.Sequence;
      ++Report.JournalRecordsApplied;
```

A save is two files: a snapshot with everything in it, and a journal, which is the list of changes made since. Every change has a number, `Record.Sequence`. This code skips a change (`continue` goes on to the next one) unless its number is exactly one higher than the last: `!=` means "is not". So it took "the numbers follow on" to mean "this journal belongs to this snapshot". But another copy of the run counts its changes in the same way. If its journal landed beside this snapshot, and its numbers happened to follow on, its changes went on top of the wrong save.

**What fixed it**

```diff
@@ SaveStore.cpp @@
+     const FBytes Header = EncodeJournalHeader(SnapshotMark(Snapshot));
```

The game empties the journal each time it writes a new snapshot. Now it also writes a mark at the start: a number worked out from everything that is in the snapshot. Two different snapshots don't share one, short of a chance of one in four billion.

```diff
@@ SaveStore.cpp @@
+     return Said == Mark ? EJournalOf::ThisSnapshot : EJournalOf::AnotherSnapshot;
  …
+     if (bMissing || JournalOf == EJournalOf::AnotherSnapshot)
      {
  …
          continue;
      }
```

When it loads, the game works out the mark of the snapshot it just read and compares it with what the journal said. `==` asks "are these the same?", and the two answers after the `?` are for yes and for no. The changes of a journal that belongs to another snapshot are all skipped, whatever their numbers are.

## The game saved numbers too big for it to load again

Plant food or a drying speed in the trillions left the plant or the buds with a number that loading refuses, and the game wrote it down anyway: the pot or the tray was lost at the next start. Now the pot and the tray read their part of the save back before they write it. If it wouldn't load, they keep the last save, say so in red, and hand nothing on until Play is pressed again.

*Fixed 23 December 2026.* [Pull request 240](https://github.com/SubparSalad/FeloniousActivity/pull/240), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8fccc029015b).

**What was broken**

```diff
@@ PlantGrowthComponent.cpp @@
- Save->WriteSection(SaveSim::Section::Plant, GetSaveKey(), SaveSim::WritePlant(Pot), SaveRun);
@@ ProductBatchComponent.cpp @@
- Save->WriteSection(SaveSim::Section::Batch, GetSaveKey(), SaveSim::WriteBatch(Container), SaveRun);
```

`WriteSection` puts one part of the game into the save, here the pot or the drying tray. Each handed its numbers straight over without asking whether they could be read back. Loading does ask, and refuses any number past its limit, which is a trillion for numbers like these. So the huge numbers left by too much plant food or a huge drying speed were saved happily and turned down at the next start.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
+ SaveSim::FSection Section = SaveSim::WritePlant(Pot);
  …
+ if (!SaveSim::ReadPlant(Section, ReadBack, Problem))
+ {
+     bKeepSaveUntouched = true;
+     …
+     return;
+ }
+ Save->WriteSection(SaveSim::Section::Plant, GetSaveKey(), MoveTemp(Section), SaveRun);
```

The pot now packs its numbers into a `Section` and reads it straight back with `ReadPlant`, the same function loading uses. If that fails, a red message appears and `return` leaves before anything is written, so the save keeps what it held. `bKeepSaveUntouched` is a yes-or-no note that means "leave this one's save alone", and the tray does the same with `ReadBatch`.

```diff
@@ PlantGrowthComponent.cpp @@
+ if (bKeepSaveUntouched)
+ {
+     …
+     return false;
+ }
@@ ProductBatchComponent.cpp @@
+ if (bKeepSaveUntouched)
+ {
+     …
+     return 0.f;
+ }
```

While that note is up, the pot can't be harvested and nothing can be taken from the tray. Without this, the save would still hold the plant or the buds you had taken, and the next load would give them to you a second time.

## A bag you had sold could come back after a damaged save

After the main save file was damaged, changes from the lost save could slip into the new one on a later start, so a bag you had sold might turn up again. It only happened when another program kept hold of the save files while you played on. Now new changes are numbered after the leftover ones, so the leftovers are never used.

*Fixed 22 December 2026.* [Pull request 108](https://github.com/SubparSalad/FeloniousActivity/pull/108), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4c3e7c09b194).

**What was broken**

```diff
@@ SaveStore.cpp @@
- if (Record.Sequence != Sequence + 1)
  {
      …
      Report.Notes.push_back("The newest changes couldn't be used because the main save file …");
-     break;
  }
```

The journal lists every change since the main file was written, each numbered one higher than the last. With the main file damaged, the game fell back to the older spare, saw that the next change in the journal skipped some numbers, and rightly used none of them. But `break` left the loop right there, so the game forgot how high those numbers went and numbered new changes from the spare's count again. If another program held the files, the old journal couldn't be emptied, and at a later start an old change could carry exactly the number that came next.

**What fixed it**

```diff
@@ SaveStore.cpp @@
+ if (LeftOut > 0 || Record.Sequence != Sequence + 1)
  {
      …
+     LeftOut = std::max(LeftOut, Record.Sequence);
+     continue;
  }
  …
+ Sequence = std::max(Sequence, LeftOut);
```

`continue` moves on to the next change instead of leaving the loop, so the leftovers are read but never used, and `LeftOut` keeps the highest number among them. `std::max` picks the bigger of two numbers, and the last line moves the save's count past the leftovers. New changes now get numbers none of them has, so an old change can never pass for the next one.

## A damaged save could hold a traffic stop with no reason

A damaged save could hold a traffic stop with no reason for it, and ending that stop could make the game read past the end of its list of reasons. Now such a stop is treated as over when the save loads, and the rest of the run carries on. These are the traffic stops of stage 3, which aren't in the game yet.

*Fixed 22 December 2026.* [Pull request 139](https://github.com/SubparSalad/FeloniousActivity/pull/139), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/44bfc950aab7).

**What was broken**

```diff
@@ RoadSaveSections.cpp @@
  Fields.Named(1, Step, StepNames);
! Fields.Named(2, Reason, ReasonNames); // missing for none
```

A traffic stop is saved with its `Step`, how far along it is, and its `Reason`, why the officer stopped you. "No reason" is a value of its own, which is right when there is no stop. Loading never checked that the two agreed, so a damaged save could hold a stop that was under way with no reason. Ending it could look the reason up in the list of nine, where "no reason" stands for a tenth place that isn't there, and read whatever happened to be next in memory.

**What fixed it**

```diff
@@ RoadSaveSections.cpp @@
+ Fields.Check(Step == EStep::None || Reason != EReason::Count); // the officer's reason is looked up when the stop ends
```

`Fields.Check` says what must be true for this part of the save to count as good. `==` asks "is it the same", `!=` asks "is it different" and `||` means "or", so it reads: there is no stop, or there is a reason. At first, failing the check refused the whole road part of the save as damaged. A later change made it gentler, so that only the stop is dropped and the rest loads.

## A damaged save could make the rival crew play years in one go

A damaged save with a clock years ahead could make the rival crew live through every day in between, all in one go. Now they skip to the day the clock says and carry on from there. These are the rivals of stage 3, which aren't in the game yet.

*Fixed 22 December 2026.* [Pull request 174](https://github.com/SubparSalad/FeloniousActivity/pull/174), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6f3832087cf3).

**What was broken**

```diff
@@ RivalModel.cpp @@
  const FMinute Until = std::min(Minute, MaxMinute);
! while (true)
  {
      const FMinute Daily = DecisionOn(Data, Rivals.DecidedDay + 1);
      …
      if (Next > Until)
      {
          break;
      }
      …
          ++Rivals.DecidedDay;
          PlayDay(Rivals, Data, Around, Rivals.DecidedDay, OutEvents);
```

The rival crew is a computer player that competes with you for customers, and `PlayDay` is one day of its life: the books close, customers choose a side, and it may plan a move against you. `AdvanceTo` brings the crew up to a given minute, and `while (true)` goes round until something says `break`, here once the next thing due, a new day or a planned move, is later than that minute. `DecidedDay`, the last day played, is saved apart from the crew's clock, so a damaged save can have them years apart while each number still looks believable. If the crew was then asked to catch up to that clock, the loop would play every day in between, one after another, in a single step.

**What fixed it**

```diff
@@ RivalModel.cpp @@
+ // Never more than a day behind its own clock, unless a save was damaged: don't play the years between.
+ Rivals.DecidedDay = std::max(Rivals.DecidedDay, HeatSim::DayOf(std::min(Rivals.Minute, MaxMinute)) - 1);
```

`DayOf` works out which day a minute is on. `std::min` picks the smaller of two numbers and `std::max` the bigger. In ordinary play the last day played is never more than a day behind the crew's clock, so this changes nothing. When a damaged save has it further back, it jumps up to the day before the clock's, and the loop has a day or so to play instead of years of them.

## A damaged save said one change was lost, even when it was a hundred

If the list of changes since the last full save was damaged partway, the log said only the last change was lost, even when it was a hundred. One damaged bit in a save's version number could make the game refuse it as made by a newer version without trying the backup, and if the game had stopped while saving, a power cut at the next start could catch it writing over its newest copy. Now the log counts what was lost, the backup loads, and the newest copy is moved into place first.

*Fixed 22 December 2026.* [Pull request 162](https://github.com/SubparSalad/FeloniousActivity/pull/162), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c4361797ed0e).

**What was broken**

```diff
@@ SaveStore.cpp @@
  if (!ReadRecord(Cursor, Record))
  {
      Report.JournalBytesDropped = Cursor.Remaining();
  …
-     Report.Notes.push_back("The last change in the journal was cut off (" + …
-         + " bytes) and was dropped; everything before it was kept.");
  …
      break;
  }
```

The journal is the list of changes made since the last full save. This code reads it one change at a time, and `break` stops the reading at the first change it can't make sense of, so every change after that one is skipped too. The message was written for the everyday case, a last change left half written when the power went out. It said "the last change" even when a hundred had gone.

```diff
@@ SaveStore.cpp @@
  const EDecode Header = ReadHeader(Cursor, KindSnapshot);
- if (Header != EDecode::Ok)
  {
      return Header;
  }
- // Check the whole file before reading any of it.
  …
- if (Crc32(Data.data(), BodyEnd) != ChecksumCursor.U32())
```

The second mistake was one of order. `ReadHeader` reads the first few bytes of the save, including a version number for how the file is laid out. `!=` means "is not", so anything but a clean answer went straight back through `return`, "made by a newer game" included. The check for damage, the line with the `Crc32` checksum, came further down and never got a turn. One damaged bit (a single 0 or 1) in the version number could make a broken save look like a newer one.

**What fixed it**

```diff
@@ SaveStore.cpp @@
+ const std::uint64_t Lost = CountLostChanges(Cursor, Record.Sequence, std::max(Sequence, LeftOut));
  …
+ if (LeftOut == 0 && Lost > 1)
  {
+     Report.Notes.push_back("The journal is damaged partway, so the last " + std::to_string(Lost) + " changes" + …
+         + " are lost; everything before them was kept.");
  }
```

Each change in the journal carries a number, so a new function, `CountLostChanges`, looks past the damaged part for whole changes and works out how many are gone. The message now says that number. When more than one change is lost, a copy of the damaged journal is also kept as `Run.fajournal.damaged`, to send with a bug report.

```diff
@@ SaveStore.cpp @@
+ if (!EndsInItsChecksum(Data))
  {
      return EDecode::Damaged;
  }
+ if (Header == EDecode::Newer)
  {
+     return Header;
  }
```

A checksum is a number worked out from every byte of a file, so it stops matching when a byte changes. `!` means "not": a file that doesn't match is damaged, whatever its version number says, and the backup is tried. Only a file that matches is believed when it claims to be newer. The same change also made the game try to put the newest copy in its place before it writes anything over it.

## A damaged save with wild money loaded once and never again

A damaged save with a wild price or a wild week at the laundromat loaded once, but the game then saved numbers it would not read back, so it never loaded again. Now a wild price is remembered and still loads, and a wild week is refused as damaged from the start.

*Fixed 22 December 2026.* [Pull request 139](https://github.com/SubparSalad/FeloniousActivity/pull/139), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/83e492584bd7).

**What was broken**

```diff
@@ RegularsSave.cpp @@
- || !Limits::IsAmount(Regular.LastPaidPerGram)
@@ BankSaveSections.cpp @@
! Fields.Cents(1, RealSales);
! Fields.Cents(2, CashThroughTill);
! Fields.Cents(3, ExtraSupplies);
```

A regular remembers the price per gram they last paid. An order may cost as much as the most money a save can hold, but the loader let that memory be no bigger than a trillion cents. The laundromat closes its books every week, and extra supplies make room for four times their cost in sales. So a week with huge amounts loaded fine, then closed on books bigger than a save allows.

**What fixed it**

```diff
@@ SaveLimits.h @@
+ inline bool IsCentsNumber(double Value) { … && Value <= static_cast<double>(HighestCents); }
@@ RegularsSave.cpp @@
+ || !Limits::IsCentsNumber(Regular.LastPaidPerGram)
@@ BankSaveSections.cpp @@
+ inline constexpr std::int64_t HighestInAWeek = Limits::HighestCents / 1000;
  …
+ Fields.Check(RealSales <= HighestInAWeek && CashThroughTill <= HighestInAWeek && ExtraSupplies <= HighestInAWeek);
```

The two fixes pull in opposite directions. The remembered price may now be as big as the most money a save can hold, using a new question, `IsCentsNumber`: a real number, not below zero and not past `HighestCents`. A week's sales, till money and extra supplies are now held to a thousandth of that, so even four times over they stay far below the limit. A memory about a price or a debt got the same wider room.

## A full week at a front could make a save that wouldn't load

A front business's week could be pushed past the biggest amount a save may hold, and the save written after that was refused when it was loaded. The limit is a trillion dollars in one week, far past any real run, and a test is what found it. Now a full week takes no more money, so the next save still loads.

*Fixed 22 December 2026.* [Pull request 169](https://github.com/SubparSalad/FeloniousActivity/pull/169), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/dcad8d3ac484).

**What was broken**

```diff
@@ LaunderingModel.cpp @@
  if (Amount <= 0)
  {
      return EResult::BadAmount;
  }
- Money.Fronts[static_cast<size_t>(Front)].ThisWeek.RealSales += Amount;
  return EResult::Done;
```

This code writes down what a front business took in during the week, and `+=` adds the new amount to that total. It only asked whether the amount was above zero, never whether the total would still fit. The save does ask that when it is loaded, and it refuses a week over the limit as damaged. So the game could add its way past the limit, save, and never load that save again. The two other places that add to a week had the same gap.

**What fixed it**

```diff
@@ LaunderingModel.cpp @@
+ bool FitsInWeek(FCents Already, FCents Amount)
  {
+     return Amount <= MostInAWeek - Already;
  }
  …
+ FCents& Week = Money.Fronts[static_cast<size_t>(Front)].ThisWeek.RealSales;
+ if (!FitsInWeek(Week, Amount))
  {
+     return EResult::NoRoom;
  }
+ Week += Amount;
```

`FitsInWeek` asks whether the new amount fits in the room that is left. It takes away instead of adding, because adding a huge amount could overflow, which means going past the biggest number that kind of value can hold. `FCents&` makes `Week` the real total and not a copy of it. If the amount doesn't fit, the game answers `NoRoom` and adds nothing. The save now reads the same limit, `MostInAWeek`, so the two can't drift apart.

## A garbled save could load as a brand new cash jar or an empty pot

A save with garbled or misplaced data in it could load without a word, as if parts of it were new: a cash jar back at a new game's money, or an empty pot or tray. Now the game refuses such a save with a message and leaves it as it is.

*Fixed 22 December 2026.* [Pull request 91](https://github.com/SubparSalad/FeloniousActivity/pull/91), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d7bada0e4ecc).

**What was broken**

```diff
@@ EconomySaveSections.cpp @@
- Money.ReadInt64(MoneyField::Minute, Economy.Minute);
- Money.ReadInt64(MoneyField::Cash, Economy.Cash);
```

To load your money, the game builds a brand new economy and writes your saved numbers over it. `ReadInt64` answers true if it found the number and false if not, and these lines threw the answer away. So when the cash part of the save held something else, the jar kept a new game's money and nothing was said. The pot and the tray threw away their answers the same way and loaded as empty.

```diff
@@ EconomySaveSections.cpp @@
  FFieldReader Object;
- if (!In.ReadObject(Tag, Object))
  {
      return true; // not saved: keeps its fresh value
  }
```

This reads one day's totals. `!` means "not", so the code took a "no" from `ReadObject` to mean the day had never been saved. It also said no when the value was there but was the wrong kind of thing. And when the contents were garbled it said yes and handed back an empty result, which nothing checked. Either way the day started over.

**What fixed it**

```diff
@@ EconomySaveSections.cpp @@
+ const bool bIsMoney = Money.ReadInt64(MoneyField::Minute, Economy.Minute) && Money.ReadInt64(MoneyField::Cash, Economy.Cash);
  …
+ if (!bIsMoney || !Limits::IsMinute(Economy.Minute) || …
  {
      OutProblem = "The cash jar in the save is damaged.";
      return false;
  }
```

The answers are kept now. `&&` means "and", so `bIsMoney` is true only when both numbers are really there. Every save has them, so without them these bytes are not a cash jar, and loading is refused.

```diff
@@ EconomySaveSections.cpp @@
+ if (!In.Has(Tag))
  {
      return true; // not saved: keeps its fresh value
  }
+ FFieldReader Object;
+ if (!In.ReadObject(Tag, Object) || !Object.IsValid())
+ {
+     return false;
+ }
```

`Has` asks only whether the value is there at all. A day that is truly missing still starts fresh. `||` means "or", so a day that is there is now refused if it can't be read or is garbled. Customers, orders, bills, regulars and the scale got checks like these.

## A save with more Nerve than there can be loaded as good

Nerve measures how rattled you are, and 100 is the most there is. A damaged save holding more than that loaded without a word, and could leave you as rattled as it is possible to be. Now such a save is refused as damaged. Nerve is for demo version 2, which is not in the game yet.

*Fixed 22 December 2026.* [Pull request 137](https://github.com/SubparSalad/FeloniousActivity/pull/137), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6f52f024ae5a).

**What was broken**

```diff
@@ PlayerSaveSections.cpp @@
  auto& [Lasting, Jolt, JoltMinute] = Nerve;
! Fields.Amount(1, Lasting);
! Fields.Amount(2, Jolt);
@@ SaveRanges.txt @@
- player: Nerve.Lasting = 0 to 9.99999996e+11
- player: Nerve.Jolt = 0 to 9.99999996e+11
```

Nerve is saved in two parts, `Lasting`, which sleep eases, and `Jolt`, a fright that soon fades. `Fields.Amount` reads a number and asks only that it's a real one, not below zero and not absurdly large. The second file is a list the tests keep of what each saved number may be, and `9.99999996e+11` is a computer's way of writing nearly a trillion. The rules capped Nerve at 100 whenever they used it, which hid the odd number.

**What fixed it**

```diff
@@ PlayerSaveSections.cpp @@
+ Fields.Check(Lasting <= NerveSim::MaxNerve && Jolt <= NerveSim::MaxNerve);
@@ SaveRanges.txt @@
+ player: Nerve.Lasting = 0 to 100
+ player: Nerve.Jolt = 0 to 100
```

`MaxNerve` is the game's own name for 100, `<=` means "no more than" and `&&` means "and", so both parts have to fit. Loading now holds Nerve to the same limit as the rules do. The tests try loading 100.5 and expect it to be turned down.

## An older game could write over a newer game's damaged save

If a save from a newer version of the game was damaged, an older game could carry on from the backup and write over the newer files. On a nearly full disk, the spare copy of a damaged change list could also take the room the save itself needed. Now the older game leaves every file alone and asks you to update, and the copy is made only after the save is written.

*Fixed 22 December 2026.* [Pull request 162](https://github.com/SubparSalad/FeloniousActivity/pull/162), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/14b606f3cf39).

**What was broken**

```diff
@@ SaveStore.cpp @@
- // A journal is always written by the same version as its snapshot, which was
- // readable, so a journal that claims to be newer is damaged too.
- if (ReadHeader(Cursor, KindJournal) != EDecode::Ok)
```

The journal is the list of changes since the last full save. This code believed it always came from the same game version as the save loaded before it. But for a while after an update, the newer game's backup is still the older game's last save, and with the main file damaged, the backup is what gets loaded. So a newer journal was taken for a damaged one, and the older game tidied up over the newer files.

```diff
@@ SaveStore.cpp @@
- if (bKeepJournalCopy && Storage.Write(DamagedJournalName(), Journal))
  …
  Report.bCanWrite = Compact();
```

The second mistake was the order of the work. A copy of a damaged journal was written before `Compact` wrote the new save, so on a nearly full disk the copy could use up the room the save needed.

**What fixed it**

```diff
@@ SaveStore.cpp @@
+ if (JournalHeader == EDecode::Newer && Report.SnapshotFile == BackupName())
+ {
+     RefuseNewer();
+     return Report;
+ }
```

`==` asks whether two things are the same, and `&&` means "and". When the save about to be loaded is the backup and the journal says a newer game wrote it, the game now stops here. `RefuseNewer` prepares a message asking you to update, and `return` leaves before anything is written.

```diff
@@ SaveStore.cpp @@
  Report.bCanWrite = Compact();
  if (!Report.bCanWrite)
  …
+ else if (bKeepJournalCopy)
+ {
+     // Only now: the save comes first, and emptying the journal has made the room its copy takes.
+     if (Storage.Write(DamagedJournalName(), Journal))
```

The copy now comes after the save has been written, and only if that worked. If there is no room for the whole copy, whatever part did fit is deleted.

## Impossibly big numbers in a damaged save loaded as good

A damaged save can't slip impossible numbers into the game any more. Cash, a time or a count at the very top of its range used to load as good, then overflow on the next sale or hour. A flowering plant saved with near-endless health grew buds that weighed infinity, so the game wrote a save it then refused to load. Every saved number now has a limit far past anything a real run can reach.

*Fixed 22 December 2026.* [Pull request 91](https://github.com/SubparSalad/FeloniousActivity/pull/91), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/d7bada0e4ecc).

**What was broken**

```diff
@@ EconomySaveSections.cpp @@
- if (Economy.Minute < 0 || Economy.Cash < 0 || Price < 0
```

When a save is loaded, each number is checked before it is believed. For money and time, this only asked whether the number was below zero. So a jar holding the largest amount the computer can count passed. The next sale would push it past that, which is called overflowing, and the total would turn into nonsense.

```diff
@@ SaveSections.cpp @@
- bAllFinite = bAllFinite && std::isfinite(Value);
```

For the plant's numbers with decimals, the only question was whether each one was a real number: `std::isfinite` says no to infinity and to "not a number". A near-endless amount of health is still a real number. But each hour's growth is multiplied by health, so a flowering plant's bud weight became infinity, the game saved that, and the next load refused it.

**What fixed it**

```diff
@@ SaveLimits.h @@
+ inline constexpr std::int64_t HighestCents = 100'000'000'000'000'000; // a million billion dollars
  …
+ inline bool IsCents(std::int64_t Value) { return Value >= 0 && Value <= HighestCents; }
  …
+ inline bool IsNumber(double Value) { return std::isfinite(Value) && std::fabs(Value) <= HighestNumber; }
```

`SaveLimits.h` is a new file with one ceiling for each kind of number, such as money, days, minutes and counts. Every ceiling is far past anything a run can reach, so a good save is never refused, and low enough that play can go on from it for years without overflowing. `&&` means "and". The apostrophes only break a long number into groups. `std::fabs` drops a minus sign, so a huge number below zero is refused too.

```diff
@@ EconomySaveSections.cpp @@
+ if (!bIsMoney || !Limits::IsMinute(Economy.Minute) || !Limits::IsCents(Economy.Cash) || !Limits::IsCents(Price)
@@ SaveSections.cpp @@
+ bAllGood = bAllGood && Limits::IsNumber(Value);
  …
+ const bool bHealthOk = Plant.Health >= -Limits::HighestShare && Plant.Health <= Limits::HighestShare;
```

For money and time, loading now asks both that a number isn't below zero and that it isn't over its ceiling. The plant's decimals must now pass `IsNumber`, and health has a much lower ceiling, 1000, because growth is multiplied by it. The tray, the clock and the other parts of the save use the same limits.

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
