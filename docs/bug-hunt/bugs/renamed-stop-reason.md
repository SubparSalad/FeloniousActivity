After an update that renamed a reason for a traffic stop, or added a new kind of car fault, an older save would have gone wrong. If the save was made during a stop for the renamed reason, its whole road part was refused as damaged. A new fault broke a car from an older save the first time it was driven. Now a stop like that is over, and a new fault never breaks a car from an older save. Driving belongs to a later stage that nobody can play yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/139
Commit: 07d5d30d8f46
Title: An update could break an older save's cars and traffic stops
Page: saves-lost

## What was broken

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

## What fixed it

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
