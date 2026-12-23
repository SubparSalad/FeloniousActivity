On the full demo's rules the buds behind the stash jar were cut wet and never dried, so they were too damp to sell
and scored low. Nobody could see it yet: nothing played on those rules asks for a jar. The jar's buds are now dried
first.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Commit: e956e8be40cb
Title: The stash jar held buds too wet to sell
Page: growing

## What was broken

```diff
@@ DayModel.cpp @@
  if (!PlantSim::Harvest(Grown, Strain, Rules, Rules.DefaultTrimQuality, Cut))
  {
      return false;
  }
  const float Weight = PlantSim::WeightGrams(Cut);
```

`StartingJar` grows a plant for you off screen, cuts it, and weighs what goes in the jar. `Harvest` cuts buds as wet
as the rules say, and on the full demo's rules that is three quarters water. Nothing hung them up to dry, so the
jar was filled straight from the cut.

## What fixed it

```diff
@@ DayModel.cpp @@
+ if (Cut.Moisture > Rules.DryMoisture) // cut wet
+ {
+     …
+     while (Watched.BiologySpeed > 0.f && Cut.DryProgress < 1.f && Cut.DryingHours < Longest)
+     {
+         PlantSim::AdvanceBatchGameHour(Cut, Watched, 1.f);
+     }
+     …
+     PlantSim::MoveToJar(Cut);
+ }
```

Now, if the cut came out wet, the game lets the hours pass until the buds are dry, then moves them to the jar.
`while` repeats the line inside it as long as its condition holds, and `Longest` stops it after 90 days of
drying, so a rules row that can't dry buds can't freeze the game.
