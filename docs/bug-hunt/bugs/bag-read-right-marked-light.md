A bag that the pocket scale read as exactly the order could still be marked light. It took one exact weight on a gram, a quarter or a half, so it was very rare. Now a bag that reads right on the pocket scale is never called light, unless the scale itself has worn and reads heavy.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/223
Commit: ef98819d9d08
Title: A bag the scale read as right was marked light
Page: growing

## What was broken

```diff
@@ CraftModel.cpp @@
  const float Miss = TrueGrams - TargetGrams;
- if (std::fabs(Miss) <= Positive(ExactBand))
  {
      return EBagVerdict::Exact;
  }
  return Miss < 0.f ? EBagVerdict::Light : EBagVerdict::Heavy;
```

This calls a sealed bag exact, light or heavy. `Miss` is the bag's true weight minus the order, and the bag was exact if the miss, with any minus sign dropped by `std::fabs`, was no more than `ExactBand` (0.05 g). But a computer can't hold every decimal number, so it keeps the nearest one it has. For a 1 g order, one weight a tiny bit under 0.95 g still showed as a clean 1.0 on the scale, yet its miss came out a hair wider than the band, so the bag was called light.

## What fixed it

```diff
@@ CraftModel.cpp @@
+ const float Heavier = …
+ const float Hair = 2.f * std::numeric_limits<float>::epsilon() * Heavier;
+ if (std::fabs(Miss) - Hair <= Positive(ExactBand))
```

`Heavier` is the bigger of the bag's weight and the order's weight. `epsilon` is the gap between 1 and the next number the computer can hold, and from it comes `Hair`, a tiny allowance for rounding at that weight. The hair is taken off the miss before comparing, so the weight a tiny bit under 0.95 g now counts as exact. A bag a thousandth of a gram outside the band is still light or heavy, and the automated tests check that on both edges.
