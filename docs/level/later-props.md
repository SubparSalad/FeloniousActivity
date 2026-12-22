# Later props in the studio

Where the fixed props of demo versions 2 to 5 go, so nothing in version one's room has to move when they arrive. **Nothing here is for version one:** place each version's props when you build that version. The [studio layout](studio-layout.md) has version one's own table, and [Models for demo versions 2 to 5](../../SourceArt/later-models.md) lists every model with its size and pivot.

## How to use it

1. Drag the version's models from `SourceArt/` into the same folder under `Content/FeloniousActivity/`.
2. For each row, drag the model into the level, type its Location, Yaw and Scale into the Details panel, and rename the actor (F2) to its name.
3. Where a row says **Delete first**, it takes the place of a gray cube from version one's table.
4. Rows that say **attach** ride on something that moves. In the Outliner, drag them onto it once they're in place.

Try it with **Play**: walk past the bed, the sink and the closet, and open both doors. Nothing should catch you or stick out of a wall.

The positions live in [later-props.csv](later-props.csv). After changing one, run `python3 Tools/later-props.py`, which checks the names and fills in the tables below. They were checked for overlaps and looked at in a 3D viewer, not in Unreal yet.

## Pick one, not all

- **The window** takes the curtains, the blinds or the foil. Only show the one you own, or the one that's up.
- **The gifts** show up one at a time, as people give them.
- **The filter kit or the fan box:** the box is for whoever doesn't own the kit.
- **The tent** holds pots or the drying line, not both.

## The hole under the floorboard

The stash needs a real opening. Replace the cube called `Floor` with four cubes around X -260 to -200 and Y 15 to 35, then put `SM_FloorHole` in it. Until then, leave `SM_FloorHole` out and place the board at Z 0.

## The tables

<!-- made by the script: start -->

### Version 2

| Name | Model | Location X, Y, Z | Yaw | Scale | Notes |
| --- | --- | --- | --- | --- | --- |
| `Window_Frame` | `SM_Window_Frame` | -100, 250, 90 | 180 |  | Fills the window's opening |
| `Window_Sash` | `SM_Window_Sash` | -100, 250, 90 | 180 |  | Same place. Raise Z by up to 50 to open the window |
| `CurtainRod` | `SM_CurtainRod` | -100, 250, 218 | 180 |  | Shows when Curtains_Blackout is owned |
| `Curtain_East` | `SM_Curtain_Closed` | -18, 242, 218 | 180 |  | Swap in SM_Curtain_Open when they're pushed aside. Set both to NoCollision so you can stand at the window |
| `Curtain_West` | `SM_Curtain_Closed` | -182, 242, 218 | 180 | -1, 1, 1 | The same curtain turned around with Scale X -1 |
| `Mattress` | `SM_Mattress` | -300, 150, 0 | 0 |  | **Delete `Mattress` first.** Its pivot is the edge at the wall. Turn it around Y to look underneath |
| `BedPillow` | `SM_BedPillow` | -230, 222, 24 | 0 |  |  |
| `Blanket` | `SM_Blanket` | -229, 105, 24.3 | 0 |  |  |
| `Kitchenette` | `SM_Kitchenette` | 270, -160, 0 | 90 |  | **Delete `Counter` and `Sink` first.** The tap stays where it is |
| `KitchenDoor_A` | `SM_KitchenDoor` | 242, -249.5, 10.5 | 90 |  | Turn it around Z to open it |
| `KitchenDoor_B` | `SM_KitchenDoor` | 242, -160.5, 10.5 | 90 | -1, 1, 1 |  |
| `KitchenDoor_C` | `SM_KitchenDoor` | 242, -159.5, 10.5 | 90 |  | C and D open the space under the sink |
| `KitchenDoor_D` | `SM_KitchenDoor` | 242, -70.5, 10.5 | 90 | -1, 1, 1 |  |
| `KitchenDrawer_A` | `SM_KitchenDrawer` | 242, -227, 72.5 | 90 |  | Slide X down by up to 38 to open it |
| `KitchenDrawer_B` | `SM_KitchenDrawer` | 242, -182.5, 72.5 | 90 |  |  |
| `SinkPipe` | `SM_SinkPipe` | 270, -110, 72 | 90 |  | The pipe that leaks (#299) |
| `Bucket` | `SM_Bucket` | 268, -110, 11 | 90 |  | Shows while the pipe leaks. SM_Bucket_Water goes at the same place |
| `ShoeBox_UnderSink` | `SM_ShoeBox` | 270, -82, 11 | 0 |  | The box from under the sink. It moves into the floor hole with the stash recipe |
| `CerealBox` | `SM_CerealBox` | 282, -160, 90 | 90 |  | **Delete `CerealBox` first.** |
| `Floorboard` | `SM_Floorboard` | -260, 25, -2 | 0 |  | **Delete `Floorboard` first.** Flush with the floor. Z 0 until Floor has its opening. Turn it around Y to lift it |
| `FloorHole` | `SM_FloorHole` | -230, 25, 0 | 0 |  | Needs an opening in Floor from X -260 to -200 and Y 15 to 35: build Floor from four cubes around it |
| `ShoeBox_Stash` | `SM_ShoeBox` | -230, 25, -14 | 0 |  | Only once the stash is built |
| `TrashCan` | `SM_TrashCan` | 280, 15, 0 | 90 |  |  |
| `DoorViewer` | `SM_DoorViewer` | -200, -250, 160 | 0 |  | Attach it to FrontDoor so it swings along |
| `Deadbolt` | `SM_Deadbolt` | -156.5, -250, 125 | 0 |  | Attach it to FrontDoor |
| `Deadbolt_Turn` | `SM_Deadbolt_Turn` | -156.5, -250, 125 | 0 |  | Attach it to FrontDoor. Turn it around Y by 90 to lock |
| `DeadboltBolt` | `SM_DeadboltBolt` | -156.5, -250, 125 | 0 |  | Attach it to FrontDoor. Slide it 2.5 along X to lock |
| `SmokeAlarm` | `SM_SmokeAlarm` | -120, -120, 260 | 0 |  | Ms. Varga looks at it from Spot_InsideDoor |
| `ClipFan` | `SM_ClipFan` | 245, 197.5, 98.5 | 180 |  | Clamped to the closet shelf and aimed at the plant |
| `ClipFan_Blades` | `SM_ClipFan_Blades` | 245, 197.5, 98.5 | 180 |  | Same place. Spin it |
| `CarbonFilter` | `SM_CarbonFilter` | 285, 122, 245 | 180 |  | The filter kit is one straight run under the closet's ceiling: filter then fan then duct then grille |
| `ExhaustFan` | `SM_ExhaustFan_10cm` | 285, 152, 245 | 180 |  |  |
| `Duct` | `SM_Duct_10cm` | 285, 167, 245 | 180 | 1, 0.815, 1 |  |
| `DuctGrille` | `SM_DuctGrille` | 285, 250, 245 | 180 |  |  |
| `Streetlight_A` | `SM_Streetlight` | -600, 540, -1000 | 0 |  | The street is optional: these need Street_Ground |
| `Streetlight_B` | `SM_Streetlight` | 600, 540, -1000 | 0 |  |  |
| `Streetlight_C` | `SM_Streetlight` | -900, 1745, -1000 | 180 |  |  |
| `Streetlight_D` | `SM_Streetlight` | 300, 1745, -1000 | 180 |  |  |
| `BusShelter` | `SM_BusShelter` | -200, 1935, -1000 | 180 |  | Open toward the street and toward your window (#217) |
| `BusStopSign` | `SM_BusStopSign` | 20, 1760, -1000 | 180 |  |  |
| `PatrolCar` | `SM_PatrolCar` | 100, 985, -1000 | 90 |  | A sample. It drives past on the near lane or parks across the road |
| `BuildingBin` | `SM_BuildingBin` | 500, 330, -1000 | 0 |  | Against the building's wall. Put it in the lobby once there is one |
| `BuildingBin_Lid` | `SM_BuildingBin_Lid` | 500, 291, -903 | 0 |  |  |

### Version 3

| Name | Model | Location X, Y, Z | Yaw | Scale | Notes |
| --- | --- | --- | --- | --- | --- |
| `WallCalendar` | `SM_WallCalendar` | 220, 115, 165 | 90 |  | Under the clock |

### Version 4

| Name | Model | Location X, Y, Z | Yaw | Scale | Notes |
| --- | --- | --- | --- | --- | --- |
| `GrowTent` | `SM_GrowTent_2x4` | 80, -218.5, 0 | 0 |  | GrowTent_2x4. Against the wall behind the table |
| `GrowTent_Flap` | `SM_GrowTent_Flap_Open` | 80, -218.5, 0 | 0 |  | Swap in SM_GrowTent_Flap when it's zipped shut |
| `Tent_Pot_A` | `SM_Pot_Fabric11L` | 52, -216, 1.3 | 0 |  |  |
| `Tent_Pot_B` | `SM_Pot_Fabric11L` | 108, -216, 1.3 | 0 |  | The second plant's own pot |
| `Tent_Lamp` | `SM_GrowLamp_SP200` | 80, -218.5, 120 | 0 |  | A sample height. It hangs from the tent's bars at Z 172 on SM_LampHanger |
| `DryingLine` | `SM_DryingLine` | 23, -204, 160 | 0 | 1.14, 1, 1 | Inside the tent once it's empty: dark and out of sight |
| `HangingBranch` | `SM_HangingBranch` | 60, -204, 155.3 | 0 |  | A sample: up to eight fit along the line |
| `LineClip` | `SM_LineClip` | 60, -204, 155.8 | 0 |  |  |
| `OutletTimer` | `SM_OutletTimer` | -20, 249.2, 30 | 180 |  | On the outlet. LampPlug moves 3.6 further from the wall |
| `OutletTimer_Dial` | `SM_OutletTimer_Dial` | -20, 245.3, 31.2 | 180 |  |  |

### Version 5

| Name | Model | Location X, Y, Z | Yaw | Scale | Notes |
| --- | --- | --- | --- | --- | --- |
| `Fridge` | `SM_Fridge` | 267.5, -40, 0 | 90 |  | **Delete `Fridge` first.** |
| `Fridge_Door` | `SM_Fridge_Door` | 240, -69.8, 7 | 90 |  | Turn it around Z to open it. The other door carries Note_Welcome |
| `Fridge_FreezerDoor` | `SM_Fridge_FreezerDoor` | 240, -69.8, 120 | 90 |  | Attach Note_Welcome to it so the note swings along |
| `HotPlate` | `SM_HotPlate` | 270, -205, 90 | 90 |  | **Delete `HotPlate` first.** |
| `HotPlate_Knob` | `SM_HotPlate_Knob` | 256, -205, 94 | 90 |  |  |
| `Radio` | `SM_Radio` | -42, -238, 150 | 0 |  | **Delete `Radio` first.** On the cash jar's shelf |
| `Radio_Knob_Station` | `SM_Radio_Knob` | -38, -234.4, 154.5 | 0 |  |  |
| `Radio_Knob_Volume` | `SM_Radio_Knob` | -33.5, -234.4, 154.5 | 0 |  |  |
| `Mirror` | `SM_Mirror` | -300, -60, 150 | -90 |  |  |
| `Poster_Band` | `SM_Poster` | -300, 110, 170 | -90 |  | One mesh for all four. Each gets its own picture |
| `Poster_Travel` | `SM_Poster` | -300, 180, 170 | -90 |  |  |
| `Poster_Cat` | `SM_Poster` | 65, 250, 170 | 180 |  |  |
| `Poster_BusMap` | `SM_Poster` | 125, 250, 170 | 180 |  |  |
| `Blinds` | `SM_Blinds` | -100, 250, 210 | 180 |  | Instead of the curtains. SM_Blinds_Raised goes at the same place |
| `WindowFoil` | `SM_WindowFoil` | -100, 250, 90 | 180 |  | Window_Foil. Not together with the curtains or the blinds |
| `StringLights` | `SM_StringLights` | 0, 250, 246 | 180 |  |  |
| `FuseBox` | `SM_FuseBox` | -2, -250, 170 | 0 |  |  |
| `FuseBox_Door` | `SM_FuseBox_Door` | -16, -241, 151 | 0 |  |  |
| `FuseBox_Switch_1` | `SM_FuseBox_Switch` | -7, -243.4, 178 | 0 |  |  |
| `FuseBox_Switch_2` | `SM_FuseBox_Switch` | 3, -243.4, 178 | 0 |  |  |
| `FuseBox_Switch_3` | `SM_FuseBox_Switch` | -7, -243.4, 170 | 0 |  |  |
| `FuseBox_Switch_4` | `SM_FuseBox_Switch` | 3, -243.4, 170 | 0 |  |  |
| `FuseBox_Switch_5` | `SM_FuseBox_Switch` | -7, -243.4, 162 | 0 |  |  |
| `FuseBox_Switch_6` | `SM_FuseBox_Switch` | 3, -243.4, 162 | 0 |  |  |
| `Chair` | `SM_Chair` | 30, 222, 0 | 180 |  | Against the window wall. At the table it would block the spot you work from |
| `Rug` | `SM_Rug` | -212, -8, 0 | 0 |  | Over the loose floorboard |
| `WallShelf` | `SM_WallShelf` | 95, 250, 116 | 180 |  | For the gifts |
| `FanBox` | `SM_FanBox` | 275, 118, 0 | 0 |  | Exhaust_FanBox. For whoever doesn't own the filter kit |
| `FanBox_Blades` | `SM_FanBox_Blades` | 275, 103.6, 18 | 0 |  |  |
| `FilterPad` | `SM_FilterPad` | 275, 130, 3 | 0 |  |  |
| `Gift_Clock` | `SM_Gift_Clock` | 73, 238, 118 | 180 |  | On WallShelf |
| `Gift_Tin` | `SM_Gift_Tin` | 92, 239, 118 | 180 |  | On WallShelf. SM_Gift_Tin_Lid goes at the same place |
| `Gift_BusPhoto` | `SM_Gift_BusPhoto` | 114, 239, 118 | 180 |  | On WallShelf |
| `Gift_TomatoPlant` | `SM_Gift_TomatoPlant` | -65, 249.6, 93 | 180 |  | On the windowsill |
| `Gift_VendingLabel` | `SM_Gift_VendingLabel` | 15, 250, 160 | 180 |  |  |
| `Gift_Drawing` | `SM_Gift_Drawing` | 235, -42, 102 | 90 |  | On the fridge door: attach it |

<!-- made by the script: end -->
