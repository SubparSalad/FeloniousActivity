When the pot said its plant had changed stage or died, anything that listened and then asked what the plant looks like was shown the plant from before the change: told "ripe", it still saw a flowering plant. The debug room's broken nights did the same: told of male flowers, the look didn't show them yet. Now the look is up to date before the news is told.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/240
Commit: 8fccc029015b
Title: News from the pot arrived before the plant's new look
Page: growing

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
  const uint32 Events = PlantSim::AdvanceGameHour(Model, ModelStrain, ModelRules, Light);

  if (Events & PlantSim::Event::StageChanged)
  {
!   OnStageChanged.Broadcast(static_cast<EPlantStage>(Model.Stage));
  }
  …
! PublishLook();
  …
- BroadcastNightEvents(PlantSim::NightPassed(Model, ModelStrain, ModelRules, true));
```

The pot keeps the real plant in `Model` and a picture of it in `Look`, which is what `Get Look` hands to anything that asks. `Broadcast` tells every listener at once, before the next line runs. But the picture was only redrawn in `PublishLook`, after all the hours were done, so a listener who asked on hearing the news got the plant from before it. The last line is the debug room's broken nights, which passed a night and told its news in one step.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
  const uint32 Events = PlantSim::AdvanceGameHour(Model, ModelStrain, ModelRules, Light);
+ // A listener may ask Get Look, so the look is brought up to date before the news is told.
+ // Players are sent it, and On Look Changed fires, once the whole skip is done.
+ Look = FPlantLook::FromModel(PlantSim::LookOf(Model, ModelStrain, ModelRules));
  …
+ const uint32 Events = PlantSim::NightPassed(Model, ModelStrain, ModelRules, true);
+ Look = FPlantLook::FromModel(PlantSim::LookOf(Model, ModelStrain, ModelRules));
+ BroadcastNightEvents(Events);
```

`LookOf` works out how the plant looks now, and the new line stores that in `Look` right after each hour or night, before any news goes out. `Events` notes what happened, so it can be announced once the picture is ready. Players are still sent the look only once, when the whole skip is over.
