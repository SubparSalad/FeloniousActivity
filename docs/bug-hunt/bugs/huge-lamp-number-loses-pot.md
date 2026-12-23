A lamp setting that was a real number but in the trillions was accepted, saved with the pot, and then refused on loading, so the plant was gone for good. The pot now turns such a number down and keeps the lamp it had.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/240
Commit: 8fccc029015b
Title: A giant lamp number made the saved plant impossible to load
Page: saves-damaged

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
- if (!PlantSim::IsUsableLamp(PlantSim::FLamp{ InLamp.LightOutput, … }, InLampHeightAboveSoilCm))
  {
-     ReportProblem(TEXT("Set Lamp was given a number that isn't a real number, so the lamp was left as it was."));
      return;
  }
  Lamp = InLamp;
```

This is the code that changes the lamp over a pot. `!` means "not": the lamp was turned away only when `IsUsableLamp` said no, and it asked only that each number was a real one, not infinity or "not a number". Loading a save has a second rule: nothing bigger than a trillion. So a number like ten trillion passed here, went into the save with the pot, and was refused every time the game tried to load it. Only a slip in a Blueprint or a modified game would send one.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+ const bool bFitsInASave = SaveSim::Limits::IsNumber(InLamp.LightOutput) && SaveSim::Limits::IsNumber(InLamp.BestDistanceCm)
+     && SaveSim::Limits::IsNumber(InLamp.BurnDistanceCm) && SaveSim::Limits::IsNumber(InLampHeightAboveSoilCm);
+ if (!bFitsInASave || !PlantSim::IsUsableLamp(PlantSim::FLamp{ InLamp.LightOutput, … }, InLampHeightAboveSoilCm))
  {
      …
      return;
  }
```

`IsNumber` is the same test that loading uses, so a number that couldn't be loaded back is now refused on the way in. `&&` means "and", `||` means "or". When it is refused, `return` leaves before anything changes, so the pot keeps the lamp it had and a message says why.
