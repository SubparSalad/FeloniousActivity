Heat can sag by up to two fifths and climb back with nothing changed in the room. It happens when a cause of heat is set to linger for weeks: the list of marks fills, the oldest are merged into one, and that one runs out all at once. Today's numbers never fill the list (smell lasts five days), so it only shows if a cause is tuned to last much longer. Heat arrives with demo version 2 and isn't in the game yet. Fixed by merging the two marks closest in time.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: 57995cb659cb
Title: Heat sagged after months of the same smell
Page: police

## What was broken

```diff
@@ HeatModel.cpp @@
- for (int Older = 0; Older < Heat.MarkCount; ++Older)

- for (int Newer = Older + 1; Newer < Heat.MarkCount; ++Newer)

- if (Into.Event != From.Event)
```

Heat is a list of marks. Each mark says what somebody noticed and when, and gets weaker every day until it's gone. The list holds 512 of them. When it's full, two marks of the same kind are added together to make room for a new one.

These lines look for the two to add together. `for` repeats what's below it, counting up from the start of the list, where the oldest marks are. So it always found the very oldest mark and added it to the next one. The next time, that swollen mark was the oldest again. After a few weeks one mark held a large part of all the heat, and on the day it ran out, all of that went at once.

## What fixed it

```diff
@@ HeatModel.cpp @@
+ const std::int64_t Apart = std::abs(Heat.Marks[Index].AddedAtMinute - Heat.Marks[LastOf[Event]].AddedAtMinute);
+ if (Older < 0 || Apart < Closest)
+ {
+   Older = LastOf[Event];
+   Newer = Index;
+   Closest = Apart;
+ }
```

`Apart` is how many minutes lie between a mark and the one of its kind before it. The code now goes through the whole list once and remembers the pair with the least time between them. Two marks made an hour apart fade almost together, so one mark can stand in for both and nobody can tell. The adding up is spread over the list, and no single mark grows out of proportion. In a test of 200 days with the same smell, heat was up to 42% too low before and less than 1% off now.
