A damaged save can't slip impossible numbers into the game any more. Cash, a time or a count at the very top of its range used to load as good, then overflow on the next sale or hour, and a plant with a near-endless amount of water stopped being a number as it grew, so the game wrote a save it then refused to load. Every saved number now has a limit far past anything a real run can reach.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/91
Commit: d7bada0e4ecc
Title: Impossibly big numbers in a damaged save loaded as good
Page: saves-damaged

## What was broken

```diff
@@ EconomySaveSections.cpp @@
- if (Economy.Minute < 0 || Economy.Cash < 0 || Price < 0
```

When a save is loaded, each number is checked before it is believed. For money and time, this only asked whether the number was below zero. So a jar holding the largest amount the computer can count passed. The next sale would push it past that, which is called overflowing, and the total would turn into nonsense.

```diff
@@ SaveSections.cpp @@
- bAllFinite = bAllFinite && std::isfinite(Value);
```

For the plant's numbers with decimals, the only question was whether each one was a real number: `std::isfinite` says no to infinity and to "not a number". A near-endless amount of water is still a real number. As the plant grew, the sums turned into "not a number", the game saved that, and the next load refused it.

## What fixed it

```diff
@@ SaveLimits.h @@
+ inline constexpr std::int64_t HighestCents = 100'000'000'000'000'000; // a million billion dollars
  …
+ inline bool IsCents(std::int64_t Value) { return Value >= 0 && Value <= HighestCents; }
  …
+ inline bool IsNumber(double Value) { return std::isfinite(Value) && std::fabs(Value) <= HighestNumber; }
```

`SaveLimits.h` is a new file with one ceiling for each kind of number, such as money, days, minutes and counts. Every ceiling is far past anything a run can reach, so a good save is never refused, and low enough that play can go on from it for years without overflowing. `&&` means "and". The apostrophes only break a long number into groups. `std::fabs` drops a minus sign, so a huge number below zero is refused too.

```diff
@@ EconomySaveSections.cpp @@
+ if (!bIsMoney || !Limits::IsMinute(Economy.Minute) || !Limits::IsCents(Economy.Cash) || !Limits::IsCents(Price)
```

For money and time, loading now asks both that a number isn't below zero and that it isn't over its ceiling. The plant, the tray, the clock and the other parts of the save use the same limits.
