The run's record of the highest heat level can sit one level above anything the game ever showed. The hour's smell and light leaks are counted at full strength, before the hour's fading. Only the save reads the record so far. Heat arrives with demo version 2 and isn't in the game yet. Fixed by leaving the hour's leaks out until its report.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 57995cb659cb
Title: The highest heat level could be one the game never showed
Page: police

## What was broken

```diff
@@ HeatModel.cpp @@
  Mark.AddedAtMinute = Heat.Minute;
- UpdateHighestLevel(Heat, Data);
  return Amount;
```

`UpdateHighestLevel` looks at the heat right now and writes its level down if it's the highest so far. It ran every time a mark was added. That's right for a sale, because the game shows the new heat at once. But the smell that leaks during an hour is added first, then the whole hour of fading is taken off, and only then does the hour's report show the heat. In between it could go over a line that nobody ever saw it cross.

## What fixed it

```diff
@@ HeatModel.cpp @@
+ float RecordMark(FHeat& Heat, const FData& Data, EHeatEvent Event, float Amount)
+ {
+   const float Added = AddMark(Heat, Data, Event, Amount);
+   if (Added > 0.f)
+   {
+     UpdateHighestLevel(Heat, Data);
+   }
+   return Added;
+ }
```

There are now two ways to add a mark. `AddMark` only adds it, and the hour's smell, light and noise use that: the end of the hour looks at the level, after the fading. `RecordMark` adds it and looks at once, for what happens at one moment, such as a sale or a visitor.
