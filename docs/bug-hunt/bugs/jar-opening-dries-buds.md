Opening a curing jar over and over dried the buds on the spot: fifteen openings in a row turned buds fresh off the plant into buds ready to sell. Now a jar never dries them faster than hanging them in a good spot would, and it still saves a batch that went in a little too damp. Curing in jars isn't playable yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/154
Commit: 0dd8461d7871
Title: Opening a jar over and over dried fresh buds at once
Page: growing

## What was broken

```diff
@@ PlantModel.cpp @@
  void Burp(FBatch& Batch, const FRules& Rules)

-     Batch.Moisture -= Clamp01(Rules.BurpExchange) * (Batch.Moisture - Rules.RoomMoisture);
```

`Burp` runs when you open a jar to let the damp air out, and `Moisture` is how much water is still in the buds. `-=` takes an amount away, here 15 percent (`BurpExchange`) of the gap between the buds and the room. It did that at every opening, whether any time had passed or not. So fifteen openings with the clock standing still made fresh buds dry enough to sell.

## What fixed it

```diff
@@ PlantModel.cpp @@
+ const float Aired = Batch.Moisture - … * (Batch.Moisture - Rules.RoomMoisture);

+ const float DryHours = Rules.IdealDryDays * static_cast<float>(HoursPerDay);
+ const float OnTheLine = Batch.DryProgress + (DryHours > 0.f ? Batch.CureHours / DryHours : 0.f);
+ Batch.Moisture = Smaller(Batch.Moisture, Larger(Aired, MoistureForProgress(OnTheLine, Rules)));
```

`Aired` is how damp the buds would be after this opening, worked out the old way. `OnTheLine` is how far their drying would have got if their time in the jar had been spent hanging in a good spot, and `MoistureForProgress` turns that into how damp they would be. `Larger` picks the damper of the two, so openings can't get them drier than that, and `Smaller` makes sure an opening never adds water. The automated tests open a wet jar a hundred times in a row and find the water still there, and check that a jar closed a little too soon can still be saved.
