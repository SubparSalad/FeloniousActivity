Crossing two steady strains gave seeds that grow almost alike, and the game scored them 0 out of 100 for Consistency, below bagseed. Their own seeds, which come out all different, scored about 50. It was the wrong way round: breeders know the first cross as the even one and the next as the scattered one. Now Quiet Neighbor with Rent Party scores about 87, and the next cross about 17. Part of the breeding rules for demo version 4, so nothing in today's game changes.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/273
Commit: f223459643e2, 5f876b0930e4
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
+ const float Gap = Genome.Copies[Trait][Slot][0] - Genome.Copies[Trait][Slot][1];
+ Sum += Gap * Gap;
  …
  Genome.FounderStability = 0.5f * (Mom.FounderStability + Father.FounderStability);
+ Child.Evenness = EvennessOfCross(Mom, Father, Rules);
  …
+ Out.Stability = 100.f * Clamp01(Genes.Evenness);
```

The score now looks at the parents. A parent hands over one of its two copies, so only a pair that differs can make its seeds differ, and a small gap matters less than a big one. `Gap` is that difference for one pair, and `Gap * Gap` squares it, which is how spread is added up. `EvennessOfCross` turns the total from both parents into a number from 0 to 1, on the same scale as a seed packet, and the seed keeps it as `Evenness`.

The first try only counted matching pairs in the parents. That put the first cross on top, but it scored crosses too low, down to 9 for a lot whose real spread earned 62. A review caught it by growing the seeds and measuring them. A test does that now: it breeds lots of 200 seeds, measures how far they really spread, and fails if the score is more than 2 points off. Older saves have no `Evenness`, so they load with their strain's Stability instead.
