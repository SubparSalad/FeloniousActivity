A lamp you had raised would have dropped back to 80 cm every time the game was loaded, and a tall plant under it could burn to death in a few in-game days. The height was saved with the plant, but the lamp, as the build guide described it, never asked for it and hung itself where it hangs on day 1. Now the lamp asks the pot which notch it was left on and hangs there, whichever of the two starts first. In a new run it still starts at 80 cm.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/238
Commit: c537aed66fd1
Title: A raised lamp dropped back to 80 cm after loading
Page: saves-lost

## What was broken

```diff
@@ weeks-05-09.md @@
- 6. **Event BeginPlay → Switch Has Authority → Authority:** set **Notch** to the starting notch, …: notch 11, 80 cm above the soil, …
```

The lamp isn't built yet. This is step 6 of the guide for building it, which says what the lamp does when the level starts (`BeginPlay`): hang on the starting notch. The lamp then tells the pot its height, and the pot believes what its lamp says over what the save holds. So the saved height was written over with 80 cm.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+ int32 UPlantGrowthComponent::GetLampStartNotch(const FEquipmentRow& LampRow) const

+         const SaveSim::FSection* Section = Save ? Save->FindSection(SaveSim::Section::Plant, GetSaveKey()) : nullptr;

+     return PlantSim::LampStartNotch(Chain, Saved.LampHeightAboveSoilCm);
@@ PlantModel.cpp @@
+     const float HangsAtCm = IsReal(LeftAtCm) && LeftAtCm > 0.f ? LeftAtCm : Chain.StartCm;
```

`GetLampStartNotch` is a new question the lamp can ask the pot: which notch should I start on? The pot reads the height from the save itself, because the lamp may ask before the pot has loaded anything. `a ? b : c` means "b if a is true, otherwise c", and `&&` means "and". Here that is the height the lamp was left at if there is one, and the day-1 height if not.

```diff
@@ weeks-05-09.md @@
+ 6. **Hang the lamp where it was left.** When the game starts, the lamp asks the pot which notch to start on. …
```

Step 6 of the guide now has the lamp ask that question, instead of picking its own notch. The lamp still tells the pot its height, but after a load it is now the height it was left at.
