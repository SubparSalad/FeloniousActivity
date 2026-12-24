If rent came due while you were away and your money jar was empty, you could be thrown out
without being there to do anything about it. Now that doesn't happen while you're away.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911
Title: You could be evicted while you were away
Page: money

## What was broken

```diff
@@ AwayModel.h @@
! int TakeBusinessHours(FAway& Away, const FRules& Rules, FSec Now);
```

This says how many hours of your businesses and bills the server should run while you're gone. The server ran them with the same rules as when you're there, eviction included. Rent comes out of the jar, and money in the bank or hidden away doesn't pay it by itself. With nobody there to fill the jar, the rent stayed unpaid until you lost the home.

## What fixed it

```diff
@@ AwayModel.cpp @@
+ EconomySim::FSetup SetupForAwayHours(const EconomySim::FSetup& Setup)
+ EconomySim::FSetup Out = Setup;
+ Out.Rules.EvictionDaysLate = std::numeric_limits<int>::max(); …
+ return Out;
```

The new function makes a copy of the game's setup, the bundle of rules and numbers the money code reads. In the copy only, the number of days late that gets you evicted is the biggest number an `int` can hold, so it is never reached. The server runs the away hours with this copy. `const … &` means the original can be read but not changed.
