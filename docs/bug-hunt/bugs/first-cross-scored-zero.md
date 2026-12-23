Crossing two steady strains gave seeds that grow almost alike, and the game scored them 0 out of 100 for Consistency, below bagseed. Their own seeds, which come out all different, scored 43. It was the wrong way round: breeders know the first cross as the even one and the next as the scattered one. Now the first cross of two fully steady strains scores 100, and Quiet Neighbor with Rent Party scores 75. Part of the breeding rules for demo version 4, so nothing in today's game changes.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/273
Commit: f223459643e2
Title: The most even seeds scored worst for being even
Page: growing

## What was broken

```diff
@@ StrainGenetics.cpp @@
  float StabilityOf(const FPlantGenes& Genes, const FGeneticsRules& Rules)
  …
! if (Genes.Genome.Copies[Trait][Slot][0] == Genes.Genome.Copies[Trait][Slot][1])
  {
    ++Matching;
  }
  …
  const float Stable = StabilityOf(Genes, Rules);
! Out.Stability = 100.f * Stable;
```

A plant has two copies of every gene. `StabilityOf` counted how many pairs match inside this one plant. That says how even the plant's *children* will be, because matching pairs are always passed on the same. The score is meant to say how even the plant's own *seed lot* is, which depends on its parents. A first cross gets one copy from each of two different strains, so its pairs don't match, and it scored 0 although every seed in the lot is nearly the same.

## What fixed it

```diff
@@ StrainGenetics.cpp @@
  Genome.FounderStability = 0.5f * (Mom.FounderStability + Father.FounderStability);
+ Child.Evenness = 0.5f * (MatchingShare(Mom, Rules) + MatchingShare(Father, Rules));
  …
+ Out.Stability = 100.f * Clamp01(Genes.Evenness);
```

`MatchingShare` is the old count under a name that says what it does. It's now asked about the mother and the father when a seed is made, and `0.5f *` the two added together is their average. The seed keeps the answer as `Evenness`, and the score reads that. Growth speed still uses the plant's own pairs, because that is what inbreeding costs. Older saves have no `Evenness`, so they load with their strain's Stability instead.
