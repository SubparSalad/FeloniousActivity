If rent came due while you were away and your money jar was empty, you could be thrown out
without being there to do anything about it. Now the only rent that can get you thrown out while
you're away is rent that was already overdue when you left.

Found: 2026-12-23
Fixed: 2026-12-24
Where: game rules
Commit: 93aa05ce0911, b8c18cdaf803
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

This function makes a copy of the game's setup, the bundle of rules and numbers the money code reads. In the copy only, the number of days late that gets you evicted is the biggest number an `int` (a whole number) can hold, so it is never reached. `const … &` means the original can be read but not changed.

A later review found that this went too far. Somebody with an empty jar who only looked in now and then might never pay, and never lose the home. So rent that was already overdue when you left gets no shelter:

```diff
@@ AwayModel.cpp @@
+ bool OwedOnLeaving(const EconomySim::FEconomy& Economy, int LeftDay)
  …
+ [LeftDay](…) { return Bill.NextDueDay < LeftDay; });
  …
+ const bool bSheltered = Back.bWasAway && !OwedOnLeaving(Economy, Back.LeftDay);
  …
+ EconomySim::AdvanceTo(Economy, bSheltered ? SetupForAwayHours(Setup) : Setup, …
```

`OwedOnLeaving` answers yes or no: was any bill due before the day the crew left? The server is to ask it before each batch of away hours, and use the ordinary rules, eviction and all, while the answer is yes. The last two lines are what happens when you join. `!` means "not", and `a ? b : c` means "if a, use b, otherwise c". So the gentle copy is only for a crew that was away and owed nothing.
