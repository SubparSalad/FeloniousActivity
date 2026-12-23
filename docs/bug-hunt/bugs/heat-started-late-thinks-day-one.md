A run that got its heat part way through started heat's clock at 7 on day 1, whatever day the run was on. That happened when a save held no heat yet or its heat couldn't be read. From then on late visits didn't count as night visits, mornings came at the wrong hour and an inspection was dated in the past. The long game's balance test did the same with every place it rented after day 1. Now heat started part way through is told the run's own time, and starts on that day and hour.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Commit: 466b38fc4dc3, 7951bda7cf06
Title: Heat that started on day 5 thought it was the first morning
Page: saves-lost

## What was broken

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

## What fixed it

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
