Sealing bags out of a half-poured tray could leave the jar expecting more bud than was left, so the harvest never counted as jarred and couldn't cure. Now the jar is trimmed to what is left, and closes when nothing more can go in.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: d58df5be5831
Title: Bagging from a half-poured tray stopped the jar curing
Page: browser-runs

## What was broken

```diff
@@ Game.cpp @@
  Cue(FJson().Object().Str("cue", "BagSealed").Int("number", Sealed.Number).Close().Text());
! Saved();
```

This runs after a bag is sealed. It saved the game without telling the half-poured jar that bud had left the tray. The jar's count of poured grams could then be bigger than the whole harvest, and the rest it waited for didn't exist.

## What fixed it

```diff
@@ Game.cpp @@
+ ClampPour(*Tray);
@@ Drying.cpp @@
+ const float Loose = LooseGrams(Tray);
+ Look->second.Poured = Loose < Crumbs ? 0.f : std::min(Look->second.Poured, Loose);
+ if (Look->second.Poured > 0.f && Loose - Look->second.Poured <= PourDone)
+ {
+   JarHarvest(Tray);
+ }
```

`std::min` takes the smaller of two numbers, so the jar never holds more than there is. If nothing is left to pour, `JarHarvest` moves the harvest into its jar, where it cures.
