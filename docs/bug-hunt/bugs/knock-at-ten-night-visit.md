A knock at exactly 10 p.m. could count as an evening visit instead of a night visit, because the customers went before heat on the hour. The order is written down now, heat first and then the customers, and the tests play it that way. This is for demo version 2, which isn't in the game yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/162
Commit: c4361797ed0e
Title: A knock at 10 p.m. sharp was counted as an evening visit
Page: police

## What was broken

```diff
@@ WholeGameTests.cpp @@
- EconomySim::AdvanceTo(Economy, Tables.Selling, Next, Events);
- CashSim::OpenToPay(JarBricks, Economy.Cash);
- HearEvents();
  if (Next == NextHour)
  {
-     RunHour();
  }
```

This comes from the test that plays every part of the game together, taking the place of the game's clock. `AdvanceTo` lets the customers act up to the time `Next`, `HearEvents` tells the other parts what happened, and `RunHour` moves heat into the new hour. On the hour, `Next` is 10:00 sharp, so a knock at that minute was heard while heat's own clock still said 9. Heat asks its own clock whether it is night.

## What fixed it

```diff
@@ WholeGameTests.cpp @@
  if (Next == NextHour)
  {
+     Sell(Next - 1);
+     RunHour(Next);
  }
+ Sell(Next);
```

`Sell` holds the three selling lines from before. On the hour, the customers now go only up to the minute before, then heat runs its hour, and then the customers get 10:00 itself. A note in `HeatModel.h` asks for the same order in the real clock, and a new test knocks on both sides of 10 p.m. with time jumping by 1, 7, 60 and 480 minutes.
