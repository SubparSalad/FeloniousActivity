With two packets of seeds and several pots, the game could not tell the page which packet could go into which pot, so a packet could look unusable when another pot was free. Each pot now says so for every packet.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 5f47eecdd506
Title: The page could not tell which seed fits which pot
Page: browser-runs

## What was broken

```diff
@@ GameView.cpp @@
  Pots.Raw("pot", PotText(Index)).Raw("can", Can1).Close();
```

Each pot sent one answer for seeds, about the starter packet only. The other packet's answer was about the first pot only.

## What fixed it

```diff
@@ GameView.cpp @@
+ Pots.Array("kinds");
  …
+   Pots.Object().Str("seed", Kind.Row).Str("can", Can("seed", WhyNotSeed(Kind.Row, Index))).Close();
```

Each pot now carries a short list: for every packet owned, whether it can be planted here, and if not, why.
