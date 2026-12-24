In a Sandbox run with loose seeds, a female that seeded herself after broken nights was later marked as having dark seeds, the colour that means they can sprout, although none of them can. Now they stay pale, and cutting her keeps none.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Title: Seeds that could never sprout turned dark
Page: browser-controls

## What was broken

```diff
@@ GameView.cpp @@
- Json.Str("seeded", PlantSim::SeedRipeness(InPot.Genes, InPot.Plant, *W.GeneticsRules) >= 1.f ? "dark" : "pale");
```

This line tells the page what colour a seeded plant's seeds are. `? :` picks one of two answers: `"dark"` if the question before it is true, `"pale"` if not. The question was only how old the seeds are (`SeedRipeness` reaches 1 after four weeks). But seeds a female made with her own pollen never sprout, at any age, so a plant left standing showed the sign of good seeds over seeds that were no good.

## What fixed it

```diff
@@ GameView.cpp @@
+ const bool bCanSprout = !InPot.Genes.bFatherSexReversed || W.GeneticsRules->bPlayerBreeding;
+ Json.Str("seeded", bCanSprout && PlantSim::SeedRipeness(InPot.Genes, InPot.Plant, *W.GeneticsRules) >= 1.f ? "dark" : "pale");
```

`bFatherSexReversed` is the simulation's note that the pollen came from a female. `!` means "not", `||` means "or" and `&&` means "and". So now the seeds are dark only if they can sprout at all and are old enough. It is the same question the simulation asks when it counts the seeds to keep, and the page had asked only half of it.
