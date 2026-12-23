The check that refuses tables sending someone to your door while they're asleep or out had gaps. It didn't follow a
wait past midnight, and it treated the minute a note is slid under the door as free. Both the game's check and the data
check now count them, so a later change to the tables can't slip through there. Not tried in Unreal.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: 1311a338ea57, a048f8d54513
Title: The visit check forgot midnight and the note under the door
Page: people-and-words

## What was broken

```diff
@@ Hallway/HallwayModel.cpp @@
- Check(!bTheirs || !IsAway(Row.Place) || Row.FromMinute - Row.VaryMinutes >= Visit.ToMinute + Visit.WaitMinutes
-     || Row.ToMinute + Row.VaryMinutes <= Visit.FromMinute, Where,
```

The game counts time in minutes after midnight, so each day starts again at 0. This line compared a visit with one
day's sleep or errand only. A wait that ran to minute 1,460 never met a bedtime at minute 0. A note has a wait of 0,
so sliding it took no time at all.

## What fixed it

```diff
@@ Hallway/HallwayModel.cpp @@
+ const int AtTheEnd = Visit.IfNoAnswer == ENoAnswer::Note || Visit.IfNoAnswer == ENoAnswer::OwnKey ? 1 : 0;
+ const int Until = Visit.ToMinute + std::max(Visit.WaitMinutes + AtTheEnd, 1);
  …
+ const bool bNextDay = Earliest + DayMinutes < Until;
```

`a ? 1 : 0` means "1 if `a` is true, otherwise 0", here for a visitor who leaves a note or uses their key when nobody
answers. `std::max` picks the larger number, so even a bare note takes one minute. Adding `DayMinutes` to a bedtime
asks about tomorrow's: a `bool` is a plain yes or no.
