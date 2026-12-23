The neighbor's follow-up visits came hours late. Her knock about too many visitors, her note after the deputy has gone and her visit in a power cut were meant to come five or ten minutes after what set them off. They came at any time before her evening ended, about two hours later on an average night. Now each comes its few minutes after its cause. These visits belong to demo version 2 and later, which can't be played yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/229
Commit: d05c32024664
Title: The neighbor's follow-up visits came hours late
Page: door-and-phone

## What was broken

```diff
@@ HallwayModel.cpp @@
  const FMinute Soonest = CauseMinute + Row.AfterMinutes;

- const FMinute Opens = std::max(StartOfDay(Day) + Row.FromMinute, Soonest);
- return Between(Roll(Seed, Day, Row.Name), Opens, StartOfDay(Day) + Row.ToMinute);
```

This picks the minute for a visit. `Soonest` is the minute of the cause plus the delay written in the table, such as ten minutes. `Roll` throws the game's dice for the day, and `Between` turns that throw into a minute between two others. So the delay was only the earliest a visit could happen, and the real minute could be anywhere from there to the end of that visit's hours.

## What fixed it

```diff
@@ HallwayModel.cpp @@
+ const FMinute Opens = StartOfDay(Day) + Row.FromMinute;
+ if (Row.AfterMinutes > 0 && Soonest >= Opens)
+ {
+     return Soonest;
+ }
+ return Between(Roll(Seed, Day, Row.Name), std::max(Opens, Soonest), …);
```

If the row names a delay, and the visit's hours have opened by then, `return Soonest` hands back exactly that minute and no dice are thrown. `&&` means both things have to be true. Visits with no delay still get their minute from the dice, and so does a visit whose delay runs out before its hours open. An automated test checks that the rows with a delay keep to it, whatever the dice say.
