In the PC room, the plant only looked at the lamp as each game hour ended. Switching it on in a flowering plant's
night and off again before the hour was out left the night whole, where one a moment longer broke it. Now the pot
remembers that the lamp came on, and that hour counts as lit, so the night is broken.

Found: 2026-12-30
Fixed: 2026-12-30
Where: game rules
Commit: 74632056b37f
Title: Flicking the lamp on and off in the night did nothing
Page: growing

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
! const PlantSim::FLight Light = PlantSim::LightAtCanopy(ModelLamp, bLampOn, DistanceCm);
```

This line runs once at the end of each game hour and asks how much light the plant gets. `bLampOn` says whether
the lamp is on at that very moment, so anything done with the switch earlier in the hour was gone.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+ bLampCameOn |= bInLampOn && !bLampOn && bToldAboutLamp;
  …
+ if (bLampCameOn && !(Light.Intensity > 0.f) && !bRoomLightThisHour)
+ {
+   Light.Intensity = FlickedLampIntensity;
+ }
```

The first line notes a switch from off to on; `|=` means "stays true once it has been true". The rest gives an
hour that would read as dark a trace of light: enough to break a night, too little to grow on. The note is cleared
every hour.
