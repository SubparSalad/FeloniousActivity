A regular could text at a different time depending on nothing but how often the game's clock had ticked, so the same week didn't always play out the same way. Now the same choices give the same week, to the minute.

Found: 2026-12-21
Fixed: 2026-12-21
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/70
Commit: dbd8e205d6c8
Title: When a regular texted depended on how often the clock ticked
Page: people-and-words

## What was broken

```diff
@@ EconomyModel.cpp @@
- Ready = From + static_cast<FMinute>(std::ceil((1.0 - State.Urge) / Rate));
```

This works out when a regular next wants to order. `Urge` creeps from 0 towards 1 in as many small steps as the clock takes, and `std::ceil` rounds what's left of the wait up to a whole minute. A computer doesn't add up fractions perfectly. Lenny wants a bag every 4032 minutes, but it could come out a billionth of a minute over, and rounding up made it 4033. That one minute could move his text to another time.

## What fixed it

```diff
@@ EconomyModel.cpp @@
+ constexpr double WholeMinuteSlack = 1e-6;
  …
+ Ready = From + static_cast<FMinute>(std::ceil(… - WholeMinuteSlack));
```

`1e-6` means a millionth. Taking that much of a minute off before rounding swallows the leftover, and it is far too small to matter to a real wait. An automated test now plays three weeks of selling both ways, tick by tick and in big jumps, and expects the same result.
