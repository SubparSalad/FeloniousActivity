A damaged save with a clock years ahead could make the rival crew live through every day in between, all in one go. Now they skip to the day the clock says and carry on from there. These are the rivals of stage 3, which aren't in the game yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/174
Commit: 6f3832087cf3
Title: A damaged save could make the rival crew play years in one go
Page: saves-damaged

## What was broken

```diff
@@ RivalModel.cpp @@
  const FMinute Until = std::min(Minute, MaxMinute);
! while (true)
  {
      const FMinute Daily = DecisionOn(Data, Rivals.DecidedDay + 1);
      …
      if (Next > Until)
      {
          break;
      }
      …
          ++Rivals.DecidedDay;
          PlayDay(Rivals, Data, Around, Rivals.DecidedDay, OutEvents);
```

The rival crew is a computer player that competes with you for customers, and `PlayDay` is one day of its life: the books close, customers choose a side, and it may plan a move against you. `AdvanceTo` brings the crew up to a given minute, and `while (true)` goes round until something says `break`, here once the next thing due, a new day or a planned move, is later than that minute. `DecidedDay`, the last day played, is saved apart from the crew's clock, so a damaged save can have them years apart while each number still looks believable. If the crew was then asked to catch up to that clock, the loop would play every day in between, one after another, in a single step.

## What fixed it

```diff
@@ RivalModel.cpp @@
+ // Never more than a day behind its own clock, unless a save was damaged: don't play the years between.
+ Rivals.DecidedDay = std::max(Rivals.DecidedDay, HeatSim::DayOf(std::min(Rivals.Minute, MaxMinute)) - 1);
```

`DayOf` works out which day a minute is on. `std::min` picks the smaller of two numbers and `std::max` the bigger. In ordinary play the last day played is never more than a day behind the crew's clock, so this changes nothing. When a damaged save has it further back, it jumps up to the day before the clock's, and the loop has a day or so to play instead of years of them.
