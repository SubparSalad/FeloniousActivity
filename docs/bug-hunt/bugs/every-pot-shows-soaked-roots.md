Soaking one pot showed soaked roots on every pot. Each pot now shows its own.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 5f47eecdd506
Title: One soaked pot made every pot look soaked
Page: browser-runs

## What was broken

```diff
@@ GameView.cpp @@
- Json.Bool("rootsSoaked", RootsSoaked());
```

`RootsSoaked()` with nothing between the brackets answers for the whole closet: is any pot soaked? Every pot was given that one answer.

## What fixed it

```diff
@@ GameView.cpp @@
+ Json.Bool("rootsSoaked", DaySim::RootsSoaked(Pot(Index), *W.PlantRules));
```

Now the question is asked about the one pot being described, `Pot(Index)`.
