Some seeds grew into plants with a smell that isn't anywhere in their family. About 22 in 100 Short Notice seeds came out peppery or piney, though it is a fruity strain and a fruity plant can only carry fruity. Now each strain has its own smell and one it can hide, and a seed picks from those two. Only bagseed, whose parents nobody knows, can still be anything. Part of the breeding rules for demo version 4, so nothing in today's game changes.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/273
Commit: f223459643e2
Title: Some seeds had a smell from neither parent
Page: growing

## What was broken

```diff
@@ StrainGenetics.cpp @@
! EScent RandomScent(FRandom& Random)
  {
!   return static_cast<EScent>(Random.Below(ScentCount));
  }
  …
  Genome.ScentCopies[0] = RandomScent(Random);
  Genome.ScentCopies[1] = RandomScent(Random);
```

Every plant carries two copies of its smell, one from each parent. When a seed wasn't settled yet, both copies came from `RandomScent`, which picks any smell in the game. `Random.Below(ScentCount)` rolls a number below the count of smells, and nothing in that line knows which strain it's for. So a fruity strain could roll pepper.

## What fixed it

```diff
@@ StrainGenetics.cpp @@
+ EScent UnsettledScent(const FStrainLine& Line, FRandom& Random)
  {
+   if (Line.bHidesAnyScent)
+   {
+     return static_cast<EScent>(Random.Below(ScentCount));
+   }
+   return Random.Below(2) == 0 ? Line.Scent : Line.HiddenScent;
  }
```

The new function is handed `Line`, the strain's own sheet. `Random.Below(2)` is a coin toss: heads gives the strain's own smell, tails the one it hides. The `?` and `:` mean "if that's true, this one, otherwise that one". The hidden smell is a new column, `HiddenScent`, in the seed table, so it can be changed without touching code. Bagseed says `Any` there and keeps the old roll. A test grows thousands of seeds of each strain and fails if one smells of something its strain doesn't carry.
