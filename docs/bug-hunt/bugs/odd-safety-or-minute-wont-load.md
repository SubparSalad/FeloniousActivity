Offering a test bag with a safety score that wasn't a number, or moving the money clock further on than a save can hold, could write a save that would not load again: its cash and orders were refused at the next start. Now both calls are turned down, with a red message that says why.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/209
Commit: 06a99bd840fc
Title: A test bag or a far-off minute made a save that would not load
Page: saves-damaged

## What was broken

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

## What fixed it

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
