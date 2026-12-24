In the full demo, which can't be played yet, moving out for good asked for $300 left in the jar after the last
rent. Nobody could have managed it. A careful player with every upgrade is left with about $186, and $289 was the
most in 500 tries. The test that was meant to catch this stopped just before day 14's rent was taken, so it
counted $160 the player no longer had. The test now pays that rent, and moving out takes $140.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/357
Commit: 9ae7e7daaa37
Title: The good ending asked for more money than anybody could have
Page: money

## What was broken

```diff
@@ DemoPlaythroughTests.cpp @@
! 			for (Now = WakeUpHour * MinutesPerHour; EconomySim::DayOf(Now) <= Days && !Economy.bEvicted; Now += StepMinutes)
```

This loop plays the two weeks, ten game minutes at a time, and goes on while the day is 14 or less. The game takes
the rent at midnight, as a day ends. The midnight that ends day 14 is already the first minute of day 15, so the
loop stopped one step before it. Every simulated player kept the last rent, and nothing in the test counted how
many rents were paid, so it said "both rents are paid" when only one was. The good ending's $300 was chosen from
those numbers.

## What fixed it

```diff
@@ DemoPlaythroughTests.cpp @@
+ 			if (!Economy.bEvicted)
+ 			{
+ 				Now = EconomySim::StartOfDay(Days + 1);
+ 				LetTimePass();
+ 			}
```

After the loop, the test now moves the clock to that midnight and lets the game take the rent. `!` means "not", so
this is skipped for a player who has already lost the room.

```diff
@@ DemoPlaythroughTests.cpp @@
+ 				Result.RentsPaid += Event.Type == EconomySim::EEventType::BillPaid ? 1 : 0; // rent is the only bill in Selling()
```

The game reports each paid bill as an event, and this line counts them. `A ? 1 : 0` reads "1 if A is true,
otherwise 0". The test can now ask whether both rents were really paid, and not only whether nobody was thrown out.
The new sum is $300 less the $160 that was never taken: as hard to reach as it was meant to be. In the test's 50
runs, every careful player with the upgrades gets there and no plain player does.
