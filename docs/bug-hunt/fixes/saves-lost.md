<!-- Made by Tools/bugs.py from the files in docs/bug-hunt/bugs/. Don't edit this page: change a bug file instead. -->

# Saves that lost something

Ordinary play, quitting and loading, where something was missing or changed afterwards.

[Home](../../../README.md) · [Project status](../../status.md) · [Roadmap](../../roadmap.md) · [Patch notes](../../patch-notes/README.md) · [Bug hunt](../README.md) · [How each bug was fixed](README.md) · [All docs](../../README.md)

**25 fixes, newest first.** Red lines were taken out, green lines were put in, and orange marks where the trouble was. New to reading code? [Start here](README.md#how-to-read-a-fix).

- [A later game's lamps were opened as cheap ones and saved over](#a-later-games-lamps-were-opened-as-cheap-ones-and-saved-over)
- [An older copy would forget a cross's family](#an-older-copy-would-forget-a-crosss-family)
- [Seeds in a second pot's buds weren't marked in the save](#seeds-in-a-second-pots-buds-werent-marked-in-the-save)
- [Taking a pot away lost its plant at the next reload](#taking-a-pot-away-lost-its-plant-at-the-next-reload)
- [A customer at the door would have vanished when you loaded](#a-customer-at-the-door-would-have-vanished-when-you-loaded)
- [A harvest made as the level started could be wiped away](#a-harvest-made-as-the-level-started-could-be-wiped-away)
- [A new run after an eviction could bring the old run back](#a-new-run-after-an-eviction-could-bring-the-old-run-back)
- [A raised lamp dropped back to 80 cm after loading](#a-raised-lamp-dropped-back-to-80-cm-after-loading)
- [A run started after the game opened got no Continue button](#a-run-started-after-the-game-opened-got-no-continue-button)
- [A stand-in plant could be harvested for a second crop](#a-stand-in-plant-could-be-harvested-for-a-second-crop)
- [A tray with a save problem took a harvest and lost it](#a-tray-with-a-save-problem-took-a-harvest-and-lost-it)
- [A trust level set for testing was forgotten after loading](#a-trust-level-set-for-testing-was-forgotten-after-loading)
- [After a delete went wrong, the new run couldn't be read back](#after-a-delete-went-wrong-the-new-run-couldnt-be-read-back)
- [Continue would have been offered with nothing to continue](#continue-would-have-been-offered-with-nothing-to-continue)
- [Heat that started on day 5 thought it was the first morning](#heat-that-started-on-day-5-thought-it-was-the-first-morning)
- [The phone forgot its texts when you loaded](#the-phone-forgot-its-texts-when-you-loaded)
- [A full disk stopped the saving without telling you](#a-full-disk-stopped-the-saving-without-telling-you)
- [A night that couldn't be saved would have locked you in](#a-night-that-couldnt-be-saved-would-have-locked-you-in)
- [A once-only warning could come again after loading](#a-once-only-warning-could-come-again-after-loading)
- [A save that couldn't be opened was treated as no save](#a-save-that-couldnt-be-opened-was-treated-as-no-save)
- [A saved plant could vanish when the lamp started before the pot](#a-saved-plant-could-vanish-when-the-lamp-started-before-the-pot)
- [An update could break an older save's cars and traffic stops](#an-update-could-break-an-older-saves-cars-and-traffic-stops)
- [Deleting the save could leave a damaged one behind](#deleting-the-save-could-leave-a-damaged-one-behind)
- [Version one's save picked up zeros for pre-rolls](#version-ones-save-picked-up-zeros-for-pre-rolls)
- [A second window or copy of the game could write over the save](#a-second-window-or-copy-of-the-game-could-write-over-the-save)

## A later game's lamps were opened as cheap ones and saved over

A save with a kind of lamp this page doesn't know opened as if it had the two cheap lamps, and saving again wrote over what was there. The page now says the save is from a newer game.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5f47eecdd506).

**What was broken**

```diff
@@ GameSave.cpp @@
- Loaded.LampCm = Lamps.Lamps[0].HeightCm;
- Loaded.Lamp2Cm = Lamps.Lamps.size() > 1 ? Lamps.Lamps[1].HeightCm : 0.f;
```

The save says which lamp hangs on which hook. These two lines read only the heights and took the first entry as the left lamp, whatever it was.

**What fixed it**

```diff
@@ GameSave.cpp @@
+ if (!bTwo || Hook < 0 || bHung[Hook] || Lamp.GearRow != LampRow || !Lamp.bOn)
+ {
+   OutWhy = "NewerSave";
+   return Loaded;
+ }
```

Every entry has to be a lamp this page writes: the right kind, on one of its two hooks, each hook once. Anything else is refused, so nothing is written over.

## An older copy would forget a cross's family

The sticker book's new parents and generation were saved without saying the book was newer, so an older copy of the game would have opened it and written it back without them.

*Fixed 24 December 2026.*

**What was broken**

```diff
@@ Stickers.cpp @@
- return SaveSim::FinishSection(StickersVersion, Out);
```

Every part of a save carries a version number. A game that meets a number higher than the one it knows refuses the save and leaves it alone. The book was still marked version 1 after it learned to hold a cross's parents, so an older copy read it happily, skipped what it didn't know and saved the book without it.

**What fixed it**

```diff
@@ Stickers.cpp @@
+ const bool bFamily = std::any_of(Names.begin(), Names.end(), [](const FNamedProduct& Product) { return !Product.Parents.empty(); });
+ return SaveSim::FinishSection(bFamily ? StickersVersion : std::uint16_t(1), Out);
```

`any_of` asks whether any name in the book has parents. Only then is the book marked 2, which an older copy refuses. A book without a family is marked 1 and is saved exactly as before.

## Seeds in a second pot's buds weren't marked in the save

A save with seeded buds in the second or third pot wasn't marked as needing a game that knows seeds, so an older copy of the page could open it and lose them. It is now marked, whichever pot they are in.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5f47eecdd506).

**What was broken**

```diff
@@ GameSave.cpp @@
- Out[{ ExtrasType, "" }] = SaveSim::FinishSection(R.Closet.LampOnHour != R.Closet.LampOffHour || R.ThePot().Genes.bSeeded ? ExtrasVersion
```

The number written at the front of this part of the save tells an older game whether it can open it. `ThePot()` is the first pot, so seeds in the others didn't count.

**What fixed it**

```diff
@@ GameSave.cpp @@
+ Out[{ ExtrasType, "" }] = SaveSim::FinishSection(R.Closet.LampOnHour != R.Closet.LampOffHour || std::any_of(R.Pots.begin(), R.Pots.end(), [](const FRunPot& Any) { return Any.Genes.bSeeded; }) ? ExtrasVersion
```

`any_of` looks through every pot and says yes if one of them has seeds.

## Taking a pot away lost its plant at the next reload

In the Sandbox you could take a pot away while a plant was in it. It stayed on screen, but after saving and coming back it was gone, and the next save wrote an empty pot over it. A pot with soil or a plant in it now stays.

*Fixed 24 December 2026.* [Pull request 464](https://github.com/SubparSalad/FeloniousActivity/pull/464), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/5f47eecdd506).

**What was broken**

```diff
@@ Closet.cpp @@
  StopPouring();
  LetGoOfLamp();
! R.Gear[Row] = Words[2][0] - '0';
```

This line sets how many extra pots are owned, and nothing asked whether the pot being given up was empty. The game kept the plant on screen, but loading a save only opens as many pots as are owned.

**What fixed it**

```diff
@@ Closet.cpp @@
+ if (R.Pots[Index].bPlanted || R.Pots[Index].bSoil)
+ {
+   Refuse("PotInUse"); // a pot with something in it isn't taken away
+   return;
+ }
```

Before the number changes, the game now looks at every pot that would go. If one has soil or a plant, it says no and stops there.

## A customer at the door would have vanished when you loaded

Quit with a customer at your door, load again, and the hallway would have been empty: the order was still open, but the knock is announced once, when it happens, and the figure outside was to be put there by that knock alone. Now the game can say at any moment who is standing at the door, since when and with what hello, and the hallway follows that list. Whoever was there when you quit is there again, once, without knocking anew, and can still be sold to. The figure itself isn't built yet: the build guide now makes it follow the list.

*Fixed 23 December 2026.* [Pull request 224](https://github.com/SubparSalad/FeloniousActivity/pull/224), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/3e65c12ad4e7).

**What was broken**

```diff
@@ EconomyModel.cpp @@
  case EOrderStatus::Accepted:
  {
      Order.Status = EOrderStatus::AtDoor;
  …
      FEvent Event = EventFor(Economy, Setup, Order, EEventType::VisitorArrived, ELine::DoorHello);
  …
!     OutEvents.push_back(Event);
```

This runs at the minute a customer comes. It writes on their order that they are at the door, and `push_back` puts a piece of news on a list: a visitor arrived, and this is their hello. The plan for the hallway was to put a figure there when that news came. The order is kept in the save. News isn't, because it is sent once and then it's over. So after loading, the order said "at the door", no news came, and nobody would have stood there. Hearing about something when it happens isn't the same as knowing how things are.

**What fixed it**

```diff
@@ EconomyModel.cpp @@
+     for (const FOrder& Order : Economy.Orders)
+     {
+         if ((Order.Status != EOrderStatus::AtDoor && Order.Status != EOrderStatus::Haggling)
  …
+         FEvent Knock = EventFor(Economy, Setup, Order, EEventType::VisitorArrived, ELine::DoorHello);
  …
+         Knocks.push_back(Knock);
```

This is part of `VisitorsAtDoor`, a new function that can be asked at any moment. `for` goes through all the orders. Whoever is neither at the door nor haggling is passed over: `!=` means "is not" and `&&` means "and". For everybody else it makes the news of their knock again, with who they are, since when they are there and their hello. The hallway asks it when the game starts and after every change, and shows exactly the people on that list. The news itself only plays the knock.

## A harvest made as the level started could be wiped away

A harvest made while the level was still starting, before the drying tray had read its save, was taken anyway. A moment later the tray read its save and could put what was there back over the new buds, while the pot had already been saved as empty. Now a tray that saves refuses a harvest until it has started, and the plant stays in its pot. This is in the Unreal code, which hasn't been built yet, so no player met it.

*Fixed 23 December 2026.* [Pull request 240](https://github.com/SubparSalad/FeloniousActivity/pull/240), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8fccc029015b).

**What was broken**

```diff
@@ ProductBatchComponent.cpp @@
! if (!HasServerAuthority() || bHasBatch)
  …
  Model = Saved.Batch;
  bHasBatch = Saved.bHasBatch;
```

The things in a level start one by one, in no fixed order, and each gets its `BeginPlay` when its turn comes. The first line is the tray deciding whether to take a harvest. A tray that hasn't started yet looks empty, so it said yes. Then its `BeginPlay` read the save, and the last two lines put the saved contents in place of whatever it held, even when what was saved was an empty tray.

**What fixed it**

```diff
@@ ProductBatchComponent.cpp @@
+ if (bSaveAndLoad && !HasBegunPlay())
+ {
+   ReportProblem(TEXT("a harvest came while this tray wasn't in play …"));
+   return false;
+ }
```

`HasBegunPlay` is Unreal's answer to "has this thing started yet?", and `!` means "not". A tray with `Save And Load` ticked now says no until it has. The pot hears `false` and keeps its plant, and a red message explains why.

## A new run after an eviction could bring the old run back

Starting a new run after an eviction could bring the old run straight back. Between pressing Start over and the room opening again, the old room went on saving its money every in-game minute and its plant every in-game hour, so the new run began with the evicted run's money and orders and was evicted again. Now a deleted run can't save any more, however long its room stays open, and it can't write over the new run either. The fix is tested outside Unreal and hasn't been tried in Unreal yet.

*Fixed 23 December 2026.* [Pull request 224](https://github.com/SubparSalad/FeloniousActivity/pull/224), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/b4d6551d4502), [2](https://github.com/SubparSalad/FeloniousActivity/commit/87b7939873f1).

**What was broken**

```diff
@@ SaveGameSubsystem.cpp @@
! const bool bDeleted = Store->DeleteSave();
  …
! if (!MayUseSave() || !Store || !Store->CanWrite())
```

The first line is in `DeleteSave`. It deletes the files and starts an empty save, ready to be written to. The second is the gate that saves pass through later, in `Commit`. It asked whether this game may use the save, whether there is one and whether it can be written (`!` means "not" and `||` means "or"), and never who was asking. The old room keeps running until the next one opens, so its money and plant went straight into the new save.

**What fixed it**

```diff
@@ SaveGameSubsystem.cpp @@
+ ++RunNumber;
  …
+ if (!IsThisRun(FromRun))
+ {
+   return false;
+ }
@@ EconomyComponent.cpp @@
+ SaveRun = Save->GetRunNumber(); …
  …
+ Save->WriteSection(SaveSim::Section::Money, …, SaveRun);
```

`DeleteSave` now raises a run number every time (`++` adds one). The money side, the pot and the tray note the number when they start and hand it back with every save. A save with an old number gets `return false`, which leaves before anything is written. A first try in the same pull request noted which level was open instead, but Unreal can carry some things from one level into the next, and those could still have written the old run back.

## A raised lamp dropped back to 80 cm after loading

A lamp you had raised would have dropped back to 80 cm every time the game was loaded, and a tall plant under it could burn to death in a few in-game days. The height was saved with the plant, but the lamp, as the build guide described it, never asked for it and hung itself where it hangs on day 1. Now the lamp asks the pot which notch it was left on and hangs there, whichever of the two starts first. In a new run it still starts at 80 cm.

*Fixed 23 December 2026.* [Pull request 238](https://github.com/SubparSalad/FeloniousActivity/pull/238), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/c537aed66fd1).

**What was broken**

```diff
@@ weeks-05-09.md @@
- 6. **Event BeginPlay → Switch Has Authority → Authority:** set **Notch** to the starting notch, …: notch 11, 80 cm above the soil, …
```

The lamp isn't built yet. This is step 6 of the guide for building it, which says what the lamp does when the level starts (`BeginPlay`): hang on the starting notch. The lamp then tells the pot its height, and the pot believes what its lamp says over what the save holds. So the saved height was written over with 80 cm.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
+ int32 UPlantGrowthComponent::GetLampStartNotch(const FEquipmentRow& LampRow) const

+         const SaveSim::FSection* Section = Save ? Save->FindSection(SaveSim::Section::Plant, GetSaveKey()) : nullptr;

+     return PlantSim::LampStartNotch(Chain, Saved.LampHeightAboveSoilCm);
@@ PlantModel.cpp @@
+     const float HangsAtCm = IsReal(LeftAtCm) && LeftAtCm > 0.f ? LeftAtCm : Chain.StartCm;
```

`GetLampStartNotch` is a new question the lamp can ask the pot: which notch should I start on? The pot reads the height from the save itself, because the lamp may ask before the pot has loaded anything. `a ? b : c` means "b if a is true, otherwise c", and `&&` means "and". Here that is the height the lamp was left at if there is one, and the day-1 height if not.

```diff
@@ weeks-05-09.md @@
+ 6. **Hang the lamp where it was left.** When the game starts, the lamp asks the pot which notch to start on. …
```

Step 6 of the guide now has the lamp ask that question, instead of picking its own notch. The lamp still tells the pot its height, but after a load it is now the height it was left at.

## A run started after the game opened got no Continue button

The save only worked out once, when the game started, whether there was a run to continue. A run you started after that and left for the title screen would have had no Continue button, and New run would have deleted it without asking. The title screen isn't built yet, so nobody lost a run. Now the save answers for what it holds at that moment.

*Fixed 23 December 2026.* [Pull request 230](https://github.com/SubparSalad/FeloniousActivity/pull/230), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/baae4f4c167a).

**What was broken**

```diff
@@ SaveGameSubsystem.cpp @@
  bool USaveGameSubsystem::HasLoadedSave()
  {
      EnsureLoaded();
-     return MayUseSave() && LoadReport.bLoaded && LoadReport.bFoundSave;
  }
```

`HasLoadedSave` answers the title screen's question: is there a run to continue? `LoadReport` is a note written when the game first opens the save, and `bFoundSave` in it means a save was there at that moment. `&&` means "and", so a no there made the whole answer no. Playing and saving never changed that note.

**What fixed it**

```diff
@@ SaveGameSubsystem.cpp @@
+     return MayUseSave() && Store && LoadReport.bLoaded && SaveSim::HoldsRun(Store->All());
@@ SaveSections.cpp @@
+ bool HoldsRun(const FSections& Sections)
+ {
+     for (const auto& Each : Sections)
+     {
+         if (Each.first.Type != Section::RunInfo)
+         {
+             return true;
+         }
+     }
+     return false;
+ }
```

The save is made of sections, such as one for the clock and one for each pot. `Store` is the part of the game that handles the save files, and `Store->All()` is every section as it is right now. `HoldsRun` looks at them one at a time (`for` repeats the lines inside it for each one) and says yes at the first one that isn't run info. `!=` means "is not". Run info is a small note about which build opened the save, which the game writes by itself, so on its own it isn't a run.

## A stand-in plant could be harvested for a second crop

When a saved plant couldn't be loaded, because its strain had been renamed in the table, the pot showed a stand-in seed and kept the real plant in the save. The stand-in could be grown and harvested, and its buds were saved. Once the table was put right, one plant had given two crops. Now a pot that isn't being saved refuses a harvest and says why.

*Fixed 23 December 2026.* [Pull request 240](https://github.com/SubparSalad/FeloniousActivity/pull/240), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/8fccc029015b).

**What was broken**

```diff
@@ PlantGrowthComponent.cpp @@
      if (!LoadRows())
      {
          bKeepSaveUntouched = true;
  …
! if (!HasServerAuthority() || !bRowsLoaded || !bHasPlant || Batch == nullptr || Batch->HasProduct())
  {
      return false;
  }
```

When the saved strain isn't in the table, the pot sets `bKeepSaveUntouched`, a yes or no note that means "leave the saved plant alone", and a new seed shows in its place. The other lines are from `HarvestInto`, which cuts the plant, and they list its reasons to refuse (`||` means "or", `!` in front of a name means "not"). That note wasn't one of them. So the stand-in could be cut into the tray, which saved its buds, while the save kept the real plant.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
+ if (bKeepSaveUntouched)
+ {

+     ReportProblem(TEXT("this pot isn't being saved … so its plant can't be harvested: …"));
+     return false;
+ }
```

Now `HarvestInto` also looks at the note before it cuts. `ReportProblem` shows a message in red that says why, and `return false` leaves with a "no" before anything is cut.

## A tray with a save problem took a harvest and lost it

A drying tray whose saved buds couldn't be loaded, or that had no rules table while it was set to save, still took a harvest, which was then lost. Now it refuses, the plant stays in its pot, and a red message says what to do.

*Fixed 23 December 2026.* [Pull request 209](https://github.com/SubparSalad/FeloniousActivity/pull/209), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/06a99bd840fc).

**What was broken**

```diff
@@ ProductBatchComponent.cpp @@
! if (!HasServerAuthority() || bHasBatch)
  …
! if (!bSaveAndLoad || bKeepSaveUntouched || !HasServerAuthority())
```

The first line is the tray deciding whether to take a harvest, and all it asked about itself was whether it was already full (`!` means "not" and `||` means "or"). The second is the tray deciding whether to save. `bKeepSaveUntouched` is a note it makes when it can't load the buds in its save, so that they are never written over. So the tray took the new buds, the pot was saved as empty, and the new buds were never saved anywhere.

A tray without its `Rules Table` set did save them, but then it couldn't load them back.

**What fixed it**

```diff
@@ ProductBatchComponent.cpp @@
+ if (bKeepSaveUntouched)
+ {
+   ReportProblem(TEXT("the buds saved here couldn't be loaded, …"));
+   return false;
+ }
  …
+ if (bSaveAndLoad && (RulesTable == nullptr || …))
```

Both checks are now made before the tray takes anything (`&&` means "and", and `== nullptr` asks whether no table is set). `return false` tells the pot no, and the pot keeps its plant after a no. `ReportProblem` puts a red message on screen that says what to do.

## A trust level set for testing was forgotten after loading

Setting a regular's trust with the debug call changed it without saving it, so a load right after would have brought the old number back. It is now saved like any other change.

*Fixed 23 December 2026.* [Pull request 209](https://github.com/SubparSalad/FeloniousActivity/pull/209), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/06a99bd840fc).

**What was broken**

```diff
@@ EconomyComponent.cpp @@
  void UEconomyComponent::DebugSetTrust(FName Customer, float Trust)
  …
! Model.Regulars[…].Trust = FMath::Clamp(…);
```

`DebugSetTrust` is a tool for testing. It sets how much a regular customer trusts you, from 0 to 100, so you can try out what trust changes. It put the new number into the game's memory and stopped there. Nothing wrote the save, so until something else did, a load would bring the old number back.

**What fixed it**

```diff
@@ EconomyComponent.cpp @@
+ Publish({}); // so the change is saved and shown, as with Debug Set Cash
```

`Publish` is where a change to your money, orders and regulars ends up. It refreshes what players see and writes the save. `Debug Set Cash` already called it, and now the trust tool does too. The comment says "shown" as well, but players are never sent the trust number, so saving is what counts here. The empty `{}` means there are no events to announce.

## After a delete went wrong, the new run couldn't be read back

When deleting the save for a new run couldn't quite finish, as on a full disk, the game would have gone on saving the new run but read nothing back until it was closed and opened again. If the room had loaded again before then, everything would have started from scratch, on top of what the new run had saved. Now what is saved after such a delete is found again.

*Fixed 23 December 2026.* [Pull request 230](https://github.com/SubparSalad/FeloniousActivity/pull/230), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/baae4f4c167a).

**What was broken**

```diff
@@ SaveGameSubsystem.cpp @@
      LoadReport = SaveSim::FLoadReport();
-     if (bDeleted)
-     {
-         LoadReport.bLoaded = true;
-         LoadReport.bCanWrite = true;
-     }
```

This is the end of **Delete Save**, which clears the way for a new run. The first line throws away the old notes about the save, so `bLoaded`, which means "what is in the save may be read", goes back to no. `if` runs the lines between `{` and `}` only when its test is true, so it was set to yes again only if the delete finished completely. When the old files were gone but the fresh one couldn't be written, the game could still save but no longer read.

**What fixed it**

```diff
@@ SaveGameSubsystem.cpp @@
+     LoadReport.bLoaded = Store->CanWrite();
+     LoadReport.bCanWrite = Store->CanWrite();
```

`Store` is the part that handles the save files, and `CanWrite` asks it whether it can still save. That answer now decides, instead of whether the delete finished. If new changes can be written, they can be read back too.

## Continue would have been offered with nothing to continue

The next time the game started, the title screen would have offered Continue with nothing to continue: after a first launch that was closed at the title, or after deleting the save without beginning a new run. The game took the save's files for a run, and those are written at every start. Now Continue is only offered when the save holds a run. The title screen isn't built yet, so nobody saw this happen.

*Fixed 23 December 2026.* [Pull request 224](https://github.com/SubparSalad/FeloniousActivity/pull/224), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/87b7939873f1), [2](https://github.com/SubparSalad/FeloniousActivity/commit/b39104cbfed3).

**What was broken**

```diff
@@ SaveGameSubsystem.cpp @@
  Store->Put(SaveSim::Section::RunInfo, "", SaveSim::WriteRunInfo(Info));
  …
- return MayUseSave() && LoadReport.bLoaded && LoadReport.bFoundSave;
```

Every time the game opens its save, the first line writes a note there saying which version of the game opened it. The second line is how `HasLoadedSave` answered the question that Continue goes by. `bFoundSave` means "there were save files", and after any start there are. So a run that nobody had started counted as one.

**What fixed it**

```diff
@@ SaveSections.cpp @@
+ for (const auto& Saved : Sections)
+ {
+   if (Saved.first.Type != Section::RunInfo)
+   {
+     return true;
+   }
+ }
+ return false;
```

```diff
@@ SaveGameSubsystem.cpp @@
+ return MayUseSave() && … && SaveSim::HoldsRun(Store->All());
```

The first block is inside `HoldsRun`, which is new. A `for` loop goes through the parts of the save one at a time. `!=` means "is not", so as soon as it meets a part other than `RunInfo`, where that note lives, it answers `true`: there is a run here. If there is no such part the answer is no. Continue now needs a yes from `HoldsRun` (`&&` means "and"), where it used to ask whether there were files.

## Heat that started on day 5 thought it was the first morning

A run that got its heat part way through started heat's clock at 7 on day 1, whatever day the run was on. That happened when a save held no heat yet or its heat couldn't be read. From then on late visits didn't count as night visits, mornings came at the wrong hour and an inspection was dated in the past. The long game's balance test did the same with every place it rented after day 1. Now heat started part way through is told the run's own time, and starts on that day and hour.

*Fixed 23 December 2026.* every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/466b38fc4dc3), [2](https://github.com/SubparSalad/FeloniousActivity/commit/7951bda7cf06).

**What was broken**

```diff
@@ HeatModel.cpp @@
  FHeat NewHeat(const FData& Data, std::uint64_t Seed)
  {
  …
- Heat.Minute = WakeUpMinute(Data.Rules);
  …
- StartDay(Heat, DayOf(Heat.Minute));
```

`NewHeat` makes the heat of a run in which nothing has happened yet. Heat keeps a clock of its own, `Heat.Minute`, and this code set it to the wake-up hour of day 1. That is right on the first morning. But a save can also have no heat in it, or heat that can't be read, and then the game makes new heat on day 5, or day 50. The code took it for granted that new heat means a new run.

**What fixed it**

```diff
@@ HeatModel.cpp @@
+ FHeat NewHeat(const FData& Data, std::uint64_t Seed, std::int64_t Now)
  {
  …
+ // Heat runs in whole hours: started mid-hour, its hours would never line up with the clock's.
+ Heat.Minute = FloorDiv(Within, MinutesPerHour) * MinutesPerHour;
  …
+ // The day of the last wake-up, as AdvanceGameHour counts it: after midnight, still yesterday's.
+ StartDay(Heat, DayOf(Heat.Minute - Wake));
```

The names between the brackets after `NewHeat` are what a caller has to tell it, and there is a new one, `Now`: the time of the run. `Within` is that time again, kept from being earlier than the first morning. `FloorDiv` divides and drops what is left over, so the second line rounds down to a whole hour. The last line works out the day. At 3 in the night it is still the day you woke up on, so it takes the wake-up time off first.

## The phone forgot its texts when you loaded

The phone forgot after loading. Open orders came back, but texts you had already answered, the rent reminder and "rent taken" were gone, and nothing remembered which texts you had read. They were sent once and never saved. Now there is a log of the phone's texts, which of them were read and how each order ended, and the save keeps it, each order together with its text. The phone isn't in the Unreal game yet: it will be built on this log.

*Fixed 23 December 2026.* [Pull request 224](https://github.com/SubparSalad/FeloniousActivity/pull/224), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/b2c7634d93bb), [2](https://github.com/SubparSalad/FeloniousActivity/commit/9713f1746196).

**What was broken**

```diff
@@ EconomyComponent.cpp @@
  for (const FEconomyEvent& Event : Events)
  {
!     OnEconomyEvent.Broadcast(Event);
  }
```

This is how the game says that something happened: a customer texted, or the rent was taken. `for` goes through the news one by one, and `Broadcast` calls each piece out, once, to whoever is listening right then. The phone was meant to show a text when it heard one called out. But nobody wrote any of it down. After loading, nothing is called out again, so all that a phone could still find was the orders that were open.

**What fixed it**

```diff
@@ PhoneLog.h @@
+ // Everything the phone remembers. Server only, and saved whole.
+ struct FLog
+ {
+     std::vector<FText> Texts;    // oldest first
+     std::vector<FText> OnTheWay; // written, and not there yet: nobody sees these
+     std::vector<FCard> Cards;    // the open orders, and the ended ones that a text is still about
+ };
```

A `struct` keeps several things together under one name, and a `std::vector` is a list. So this is the phone's memory: the texts that came, those that are still on their way, and a card for each order. Each text also remembers whether you read it, and each card how its order ended.

```diff
@@ PhoneSaveSections.cpp @@
+ FSection WritePhone(const PhoneSim::FLog& Log)
+ {
+     return WriteSectionWith(PhoneVersion, Log, …);
+ }
```

`WritePhone` turns that memory into a part of the save, and `ReadPhone` turns it back. An older save has no such part. Its open orders each get a card, and the older texts are gone. The phone itself still has to be built in Unreal: it gets this memory from its first day.

```diff
@@ EconomyComponent.cpp @@
+ // Whatever is saved by those who hear of this change below is saved with it, as one action. The
+ // phone's log writes an order's text down that way, so a crash can't keep one and lose the other.
+ FSaveActionScope SaveAction(USaveGameSubsystem::Get(this));
```

The order is saved by the money side and its text by the phone, one after the other. Had the game crashed between the two, the order would have come back without its text. While a `SaveAction` exists, everything that wants to be saved waits, and then goes to the disk in one go.

## A full disk stopped the saving without telling you

If the disk filled up while you played, the game only noted it in its log, so nothing on screen could tell you that your progress had stopped being saved. Its other messages about the save were finished English sentences that couldn't be translated. Now every kind of save trouble has its own line of screen text for the menus to show, and the one for a full disk goes away by itself once saving works again. The menus aren't built yet, so nobody saw this happen.

*Fixed 22 December 2026.* [Pull request 172](https://github.com/SubparSalad/FeloniousActivity/pull/172), every line of the change in 2 parts: [1](https://github.com/SubparSalad/FeloniousActivity/commit/b6c3ca421e42), [2](https://github.com/SubparSalad/FeloniousActivity/commit/1587202c28e5).

**What was broken**

```diff
@@ SaveGameSubsystem.cpp @@
- FString USaveGameSubsystem::GetProblem()
- return MayUseSave() ? FString(… LoadReport.Problem …) : FString();
  …
! UE_LOG(…, TEXT("Save: a change couldn't be written; …"));
```

`GetProblem` is what a menu would ask to find out what is wrong with the save. It handed back `LoadReport.Problem`, an English sentence that was mostly filled in while the save was loading. A write that failed later, on a full disk, never got into it. That failure only reached `UE_LOG`, which writes a line into a log file that a player doesn't read.

**What fixed it**

```diff
@@ SaveStore.cpp @@
+ return bNeedsCompact ? ESaveProblem::CantWrite : ESaveProblem::None;
  …
+ case ESaveProblem::CantWrite:
+   return "Save_CantWrite";
```

```diff
@@ DT_ScreenText.csv @@
+ Save_CantWrite,1,Screen,The game can't save. Check that the disk isn't full.,…
```

The game now works out what is wrong at the moment a menu asks. `bNeedsCompact` is yes while the last change still isn't safely on the disk. `? :` is a short "if": yes picks the first answer and no picks the second. A `case` line means "when the answer is this one", and the `return` under it hands back the name of a row in the table of screen text, where the words can be translated. The same pull request also told the pause menu's guide to hide "Your run is saved as you play" while there is trouble.

## A night that couldn't be saved would have locked you in

As the screens were planned, a night that couldn't be saved would have left Wake up greyed out for good, and New run would not have asked before throwing away a save that the game couldn't open. Now Wake up works after a failed save, with a red line that says why, and New run asks first. The screens aren't built yet, so nobody saw this happen.

*Fixed 22 December 2026.* [Pull request 172](https://github.com/SubparSalad/FeloniousActivity/pull/172), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/4fffc0efaf59).

**What was broken**

```diff
@@ end-of-the-day.md @@
- … WakeUp can't be pressed until Saved shows, …
```

This guide says what to build for the end of the day. The Wake up button waited for the word "Saved", which only shows after a save that worked. With a full disk that never comes, so the button would have stayed grey.

```diff
@@ ui/README.md @@
- … With a save, New run asks first, and the safe answer has focus.
```

A damaged save, or one from a newer version of the game, can't be continued, so it didn't count as "a save" here. New run would have deleted it without a question.

```diff
@@ SaveStore.cpp @@
- WhyNoWriting = bAllGone ? ESaveProblem::None : ESaveProblem::CantWrite;
```

This line picks which trouble to report (`? :` is a short "if"), and after a failed delete it picked the one that blames the disk. A full disk never stops a delete, but on Windows another program holding a file can.

**What fixed it**

```diff
@@ end-of-the-day.md @@
+ … until the night's save has been tried. … Either way WakeUp works from that moment, …
```

The button now waits for the save to be tried, not for it to work. After a failed save the trouble is written in red where "Saved" would be.

```diff
@@ ui/README.md @@
+ … It also asks when a save is there that the game can't open, …
```

New run now asks about a save that the game can't open, too.

```diff
@@ SaveStore.cpp @@
+ WhyNoWriting = bAllGone ? ESaveProblem::None : ESaveProblem::CantRead;
```

A failed delete now says "another program is using the save", which fits the cause. The same change also taught the text check to catch a misspelled name in curly brackets, such as `{Dya}` for `{Day}`, which a player would have read as it stands.

## A once-only warning could come again after loading

A warning that should come only once in a run, such as the inspection notice, could have come a second time after loading, if Unreal gave a heat level's name back with other capitals. Heat belongs to demo version 2, so nobody has met this in a game. Now the name is found again whatever its capitals.

*Fixed 22 December 2026.* [Pull request 143](https://github.com/SubparSalad/FeloniousActivity/pull/143), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/ac83a3bd8c2d).

**What was broken**

```diff
@@ HeatSaveSections.cpp @@
  int LevelIndexOf(const std::vector<std::string>& LevelNames, const std::string& Name)
  {
      const int Count = UsableLevels(LevelNames);
      for (int Index = 0; Index < Count; ++Index)
      {
-         if (LevelNames[static_cast<std::size_t>(Index)] == Name)
```

The save writes down, by name, which heat levels have already given their once-only warning, such as `Talked`. On loading, `LevelIndexOf` looks for each saved name in the game's list of levels. `==` compares text letter by letter, so to it `Talked` and `talked` are different. Unreal ignores capitals in names, and a packaged game (the finished build players get) may hand one back spelled differently. Then the level wasn't found, the game forgot the warning had happened, and it could come again.

**What fixed it**

```diff
@@ HeatSaveSections.cpp @@
+         if (SameRowName(LevelNames[static_cast<std::size_t>(Index)], Name))
```

`SameRowName` compares two names as if every capital were a small letter, which is how Unreal sees them. Other parts of the save, such as the one for regulars, already used it. The heat part had been left with `==`.

## A save that couldn't be opened was treated as no save

A save file that was there but couldn't be opened for a moment (a virus scan or a cloud-sync program had it, or the disk gave an error) was treated as a missing one. The game started an empty run and wrote it over the real one, or quietly fell back to the older backup and dropped the newest changes. Now it shows a message, changes nothing, and the run is there on the next start.

*Fixed 22 December 2026.* [Pull request 76](https://github.com/SubparSalad/FeloniousActivity/pull/76), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/7fe2c8a94c00).

**What was broken**

```diff
@@ SaveStore.cpp @@
      for (const std::string& Name : Candidates)
      {
          FBytes Data;
          if (!Storage.Read(Name, Data))
          {
!             continue;
          }
```

The game looks for the save in a few files, one after another. `Read` says no both when a file isn't there and when it is there but won't open. The `!` means "not", so the `if` asks whether the read failed. `continue` then skips to the next file, so a locked file counted as a missing one. The file of newest changes was read the same way. With nothing left to load, the game took it for a first start. With the main file locked and the backup fine, it loaded the older backup.

**What fixed it**

```diff
@@ SaveStore.cpp @@
+     if (Storage.Exists(Name))
+     {
+         if (Name == BackupName())
+         {
+             bBackupUnreadable = true;
+         }
+         else if (Unreadable.empty())
+         {
+             Unreadable = Name;
+         }
+     }

+ if (!Unreadable.empty())
+ {
+     Refuse(Unreadable);
+     return Report;
+ }
```

`Exists` only asks whether there is a file by that name, so "won't open" can now be told apart from "not there". The name of such a file is kept in `Unreadable` (the backup gets a note of its own), and `!Unreadable.empty()` means "a name is in there". Then `Refuse` sets the message to show, and `return` leaves before anything is written. A locked backup beside a good main file is let through, because the backup is always the older of the two.

## A saved plant could vanish when the lamp started before the pot

A saved plant could have been gone when you opened the game again. If the lamp happened to start before the pot, the pot wrote itself down as empty before it had read its own save. Now the pot writes nothing until it has read its save. This was found before the first build in Unreal.

*Fixed 22 December 2026.* [Pull request 143](https://github.com/SubparSalad/FeloniousActivity/pull/143), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/16628dd5512c).

**What was broken**

```diff
@@ PlantGrowthComponent.cpp @@
      bLampOn = bInLampOn;
!     WriteToSave();

-     if (!bSaveAndLoad || bKeepSaveUntouched || !HasServerAuthority())
```

When the level starts, the lamp tells the pot about itself, and the pot then saves (`WriteToSave`). The last line is inside `WriteToSave` and lists the reasons for not saving. `||` means "or" and `!` in front of a name means "not". "I haven't read my save yet" wasn't one of the reasons. Things in a level start in no fixed order, so when the lamp went first, the pot had no plant yet. It wrote that empty pot over the saved one, and then loaded what it had written.

**What fixed it**

```diff
@@ PlantGrowthComponent.cpp @@
      LoadRows();
+     bSaveRead = true;

+     if (!bSaveAndLoad || !bSaveRead || bKeepSaveUntouched || !HasServerAuthority())
```

`bSaveRead` is a new yes or no note that starts as no. It turns to yes in `BeginPlay`, the code the pot runs when the level starts, right before it reads its save. Until then `WriteToSave` now leaves at once. The same change also keeps what the lamp said, instead of putting the lamp from the save back over it.

## An update could break an older save's cars and traffic stops

After an update that renamed a reason for a traffic stop, or added a new kind of car fault, an older save would have gone wrong. If the save was made during a stop for the renamed reason, its whole road part was refused as damaged. A new fault broke a car from an older save the first time it was driven. Now a stop like that is over, and a new fault never breaks a car from an older save. Driving belongs to a later stage that nobody can play yet.

*Fixed 22 December 2026.* [Pull request 139](https://github.com/SubparSalad/FeloniousActivity/pull/139), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/07d5d30d8f46).

**What was broken**

```diff
@@ RoadSaveSections.cpp @@
-     Fields.NamedAmounts(5, BreaksAt, ReasonNames); // …
```

`BreaksAt` says, for each car, how far it can drive before each part breaks, and -1 means never. The save lists those numbers by the name of the fault. A fault added after the save was made wasn't on the list, so its number stayed at 0. The game read that as a part due to break at 0 meters.

```diff
@@ RoadSaveSections.cpp @@
-     Fields.Check(Step == EStep::None || Reason != EReason::Count); // …
```

This line says that a stop which is going on has to have a reason. It reads "there is no stop, or there is a reason": `==` means "is", `!=` means "is not", `||` means "or", and `EReason::Count` stands for no reason. `Check` means "if this isn't true, this part of the save is damaged". A renamed reason couldn't be found on loading, so a healthy save failed the check.

**What fixed it**

```diff
@@ RoadSaveSections.cpp @@
+     Fields.NamedAmounts(5, BreaksAt, ReasonNames, -1.0); // …
+     Fields.CheckNames(Step == EStep::None || Reason != EReason::Count); // …
+     Fields.ObjectOrNone(7, Stop, [](auto& Inner, auto& One) { StopFields(Inner, One); }); // …
@@ FieldList.h @@
+         for (TValue& Value : Values)
+         {
+             Value = Unnamed;
+         }

+             if (!Fields.KnowsEveryName())
+             {
+                 Value = T{};
+             }
```

Every car part now starts at -1, "never", before the saved numbers are copied in. `CheckNames` is a gentler check. When it fails, that means "there is a name here that this version doesn't know", not "this is damaged". `ObjectOrNone` reads the stop, and if it does not know every name in it (`!` means "not"), it swaps the stop for a blank one (`T{}`). The rest of the road loads.

## Deleting the save could leave a damaged one behind

If another program had one of the save's files open while you deleted the save for a new run, the game deleted the others anyway, and the next start could call the save damaged and refuse to save. Now it stops at the first file it can't delete, what is left still loads as the old run or a slightly older copy of it, and you can delete it once the other program lets go.

*Fixed 22 December 2026.* [Pull request 87](https://github.com/SubparSalad/FeloniousActivity/pull/87), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6093ed6257c4).

**What was broken**

```diff
@@ SaveStore.cpp @@
  for (const std::string& Name : { JournalName(), …, SnapshotName() })
  {
-   bAllGone = Storage.Remove(Name) && bAllGone;
  }
```

A save is a few files: a snapshot of the whole run, a journal of the changes made since, and the snapshot from before as a backup. This `for` loop deletes them one after another, and `bAllGone` keeps track of whether every delete has worked so far. `Storage.Remove` deletes one file and answers yes or no. It stood first on its line, so it ran for every file, even after one had failed. If another program held the journal, everything else went, and a journal with no snapshot looks like a damaged save.

**What fixed it**

```diff
@@ SaveStore.cpp @@
+ bAllGone = bAllGone && Storage.Remove(Name);
```

`&&` means "and". C++ reads it from the left and stops as soon as one side is no, because the answer can't be yes any more. With `bAllGone` first, nothing else is deleted after the first failure. The journal is first in the list and the snapshot last, so what is left can always be loaded. An automated test pretends each file in turn is held, and checks that.

## Version one's save picked up zeros for pre-rolls

When pre-rolls were added, saves started carrying zeros for them, version one's too, though it has no pre-rolls. Nothing was lost, but a later feature is meant to leave version one's save exactly as it was, so this was put right before the pre-rolls change was merged. Now pre-rolls are only written down when there are some.

*Fixed 22 December 2026.* [Pull request 140](https://github.com/SubparSalad/FeloniousActivity/pull/140), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/6f16afbb80a0).

**What was broken**

```diff
@@ EconomySaveSections.cpp @@
! Object.WriteInt32(LedgerField::PreRollsSold, Ledger.PreRollsSold);

! Object.WriteInt32(OrderField::PreRolls, Order.PreRolls);
```

These lines write down how many pre-rolls were sold, in each day's tally and on each order. `WriteInt32` adds a whole number to the save, and these did it every time, even when the number was 0. Version one has no pre-rolls, so its save grew entries that said nothing.

**What fixed it**

```diff
@@ EconomySaveSections.cpp @@
+ if (Ledger.PreRollsSold != 0) // …
+ {
+     Object.WriteInt32(LedgerField::PreRollsSold, Ledger.PreRollsSold);
+ }

+ if (Order.PreRolls != 0) // the same way
+ {
+     Object.WriteInt32(OrderField::PreRolls, Order.PreRolls);
+ }
```

`if` runs the lines between `{` and `}` only when its test is true, and `!=` means "is not". Now the number is written only when there is one to write. Loading a save without it leaves the number at 0, so nothing is lost.

## A second window or copy of the game could write over the save

A guest's game could open the save the way the host's does. In the editor's two-player test, where both windows share one save folder, that meant the guest's window could write over the host's run or delete it, and two copies of the game on one computer could write over each other the same way. Now a guest's game never opens the save, and when two copies open it, only the one that opened it last keeps saving.

*Fixed 21 December 2026.* [Pull request 40](https://github.com/SubparSalad/FeloniousActivity/pull/40), [every line of the change](https://github.com/SubparSalad/FeloniousActivity/commit/1eb2d596e5bf).

**What was broken**

```diff
@@ SaveGameSubsystem.cpp @@
- if (bLoadAttempted)
  …
- if (!Store)
```

The first line guards the opening of the save, which happens the first time anything asks for it. The second is in `DeleteSave`, which went ahead whenever a save was open (`!` means "not"). This part of the game runs on every player's computer, the guest's too, and neither line asked which kind it was on.

```diff
@@ SaveStore.cpp @@
- if (!bCanWrite)
```

And before tidying up the save files, the game only asked whether it may write at all. It had no way to notice that another copy had opened the same files since.

**What fixed it**

```diff
@@ SaveGameSubsystem.cpp @@
+ return World != nullptr && World->GetNetMode() != NM_Client;
  …
+ if (bLoadAttempted || !IsServerCopy())
  …
+ if (!IsServerCopy() || !Store)
```

`GetNetMode` says what part this copy of the game plays, and `NM_Client` means a guest. The new `IsServerCopy` is yes only when a level is running and this copy is not a guest (`&&` means "and", `!=` means "is not" and `nullptr` means nothing). The ways into the save now ask it first (`||` means "or"), so for a guest the save is never opened.

```diff
@@ SaveStore.cpp @@
+ if (!bCanWrite || !StillOwnsSave())
```

Each copy now writes a number of its own into a small file beside the save when it opens it. `StillOwnsSave` reads that file back before writing. If another copy's number is there, this copy stops saving and says so.

---

*A script makes this page from one small file for each bug, once a week. [How to explain a fix](../how-to.md#explain-the-fix).*
