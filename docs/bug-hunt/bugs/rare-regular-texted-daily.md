A regular whose order rate in the table is a hair above zero should hardly ever order. Instead they texted every day, because the wait until their next order was too big for a whole number to hold. The game's own regulars can't reach it. Now, once they have their first bag, such a regular waits.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/223
Commit: ef98819d9d08
Title: A regular who almost never orders texted every day
Page: people-and-words

## What was broken

```diff
@@ EconomyModel.cpp @@
- Ready = From + static_cast<FMinute>(std::ceil((1.0 - State.Urge) / Rate …
  }
  Ready = std::max(Ready, WindowStart);
```

This works out when a regular next wants to order. `State.Urge` is how much they want a bag, and at 1 they're ready to order. `Rate` is how fast it grows, set by `OrdersPerWeek`, so what's still missing divided by the rate is the wait. `static_cast<FMinute>` turns it into whole minutes, but C++ makes no promise about a number too big for that. Here it came out hugely negative, putting `Ready` long in the past, so `std::max`, which takes the later of two times, moved it up to the start of today's texting hours, and they texted every day they could afford to.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ const double Wait = std::ceil(…);
+ if (!(Wait < static_cast<double>(WindowEnd - From)))
+ {
+     continue;
+ }
+ Ready = From + static_cast<FMinute>(Wait);
```

The wait is now held as a `double`, a kind of number that can be enormous. `!` means "not". If the wait doesn't end before today's texting hours do, `continue` skips this regular for today. Only a wait that fits is ever turned into whole minutes.
