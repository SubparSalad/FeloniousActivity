A damaged save could hold a traffic stop with no reason for it, and ending that stop could make the game read past the end of its list of reasons. Now such a stop is treated as over when the save loads, and the rest of the run carries on. These are the traffic stops of stage 3, which aren't in the game yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/139
Commit: 44bfc950aab7
Title: A damaged save could hold a traffic stop with no reason
Page: saves-damaged

## What was broken

```diff
@@ RoadSaveSections.cpp @@
  Fields.Named(1, Step, StepNames);
! Fields.Named(2, Reason, ReasonNames); // missing for none
```

A traffic stop is saved with its `Step`, how far along it is, and its `Reason`, why the officer stopped you. "No reason" is a value of its own, which is right when there is no stop. Loading never checked that the two agreed, so a damaged save could hold a stop that was under way with no reason. Ending it could look the reason up in the list of nine, where "no reason" stands for a tenth place that isn't there, and read whatever happened to be next in memory.

## What fixed it

```diff
@@ RoadSaveSections.cpp @@
+ Fields.Check(Step == EStep::None || Reason != EReason::Count); // the officer's reason is looked up when the stop ends
```

`Fields.Check` says what must be true for this part of the save to count as good. `==` asks "is it the same", `!=` asks "is it different" and `||` means "or", so it reads: there is no stop, or there is a reason. At first, failing the check refused the whole road part of the save as damaged. A later change made it gentler, so that only the stop is dropped and the rest loads.
