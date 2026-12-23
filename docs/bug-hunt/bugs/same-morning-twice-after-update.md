If an update moved the wake-up hour later, a game saved between the old hour and the new one got the same morning twice: heat's log of the day started over, and the police could knock on the very day the inspection notice went up. Moved earlier, one day got no morning at all. Now every day has one morning, whatever the hour and whenever the save was made. Heat belongs to demo version 2, which can't be played yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/229
Commit: 8b0258970be9
Title: Changing the wake-up hour gave a save two mornings, or none
Page: police

## What was broken

```diff
@@ HeatModel.cpp @@
  const std::int64_t LastWake = …;
- if (LastWake > From)
  {
-     StartDay(Heat, Data, DayOf(LastWake));
```

`LastWake` is the latest wake-up time so far, and `From` is where heat's clock was an hour ago. So this asked whether the wake-up hour had passed in the last hour, and never which day the log was already on. If an update moved the hour from 7 to 9 after a morning had started, 9 came along and the same day started again, with a fresh log and another chance of a knock. Moved earlier, the new time could already be behind a loaded save, and that day got no morning.

## What fixed it

```diff
@@ HeatModel.cpp @@
+ const int WakeDay = DayOf(LastWake);
+ if (WakeDay > Heat.Today.Day || (LastWake > From && WakeDay < Heat.Today.Day))
  {
+     StartDay(Heat, Data, WakeDay);
```

`Heat.Today.Day` is the day the log is on, and now the log decides. If the latest wake-up belongs to a later day, that day starts. If the log is already on that day, nothing happens, whatever the hour says. The part after `||`, which means "or", puts right a broken save whose log claims a day in the future. A new test moves the hour both ways between a save and its load.
