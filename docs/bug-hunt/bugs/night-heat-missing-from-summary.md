The day's summary couldn't show the heat picked up between midnight and waking up. Heat's log of the day started over at wake-up, after the summary had been made at midnight, so what came in between was on no summary at all: a lamp that shone through the window all night showed as a quarter of what it added, less than one sale at the door. The choice was where that heat should show, and it is made: it counts in the next day's summary. That is easy to change later. Now the log's heat runs from midnight to midnight and the finished day is handed over as midnight passes, so every bit of heat is on one summary. Heat belongs to demo version 2, which can't be played yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/243
Commit: 764af0a69e01
Title: Heat picked up after midnight was on no day's summary
Page: police

## What was broken

```diff
@@ HeatModel.cpp @@
- void StartDay(FHeat& Heat, const FData& Data, int Day)
  {
-     Heat.Today = FDayLog{};
      Heat.Today.Day = Day;
  …
-     StartDay(Heat, Data, WakeDay);
```

`Today` is heat's log for the day: how much heat each thing added, how many visitors came and which close calls happened. `FDayLog{}` is a brand-new, empty log, so this line threw the old one away. `StartDay` ran at the wake-up hour, but the game makes the day's summary at midnight. Anything added between midnight and waking up went into a log that was emptied before a summary could show it.

## What fixed it

```diff
@@ HeatModel.cpp @@
+ if (DayOf(Heat.Minute) != DayOf(From))
+ {
+     Report.bDayEnded = true;
+     Report.Yesterday = Heat.Today;
+     StartSummary(Heat, Data);
+ }
```

`DayOf` gives the day number of a time, so the two differ (`!=`) only when midnight passed in this hour. Then the report carries a copy of the finished log, `Yesterday`, and `StartSummary` starts the heat part afresh for the new day. `StartDay` still runs at wake-up, but it now clears only the visitors and close calls. A new test plays six days, with a lamp showing through the window one night, and checks that every bit of heat lands on a summary.
