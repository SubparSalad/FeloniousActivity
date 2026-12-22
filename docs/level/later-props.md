# Later props in the studio

Where the fixed props of demo versions 2 to 5 go, so nothing in version one's room has to move when they arrive. **Nothing here is for version one:** place each version's props when you build that version. The [studio layout](studio-layout.md) has version one's own table, and [Models for demo versions 2 to 5](../../SourceArt/later-models.md) lists every model with its size and pivot.

## How to use it

1. **Import the version's models.** In Unreal, press **Ctrl+Space** to open the Content Drawer and open the folder under `FeloniousActivity` that matches the model's folder in `SourceArt/`, such as `Environment/Studio`. If it's missing, right-click → **New Folder**. Click **Import**, pick the `.glb` files (hold **Ctrl** to pick several), click **Open**, leave the options as they are and click **Import**. [The model list](../../SourceArt/later-models.md#every-model) says which folder each one is in.
2. **Place the first one:** the first row of your version's table. Drag it from the Content Drawer into the room. In **Details → Transform**, type its Location. **Yaw** is the third box of Rotation: leave the first two at 0. Type the Scale only if the row has one.
3. **Check which way it faces.** Its front should look into the room. If it only does with another Yaw, such as 90 or 180 more, add that same number to every Yaw on this page, as in [the check with version one's door](studio-blockout.md). Tell Claude, so the tables can be fixed.
4. **Place the rest** the same way, and rename each actor (click it, press **F2**) to its name in the table.
5. Where a row says **Delete first**, click that gray cube in the Outliner and press **Delete**. The model takes its place.
6. Where a row says **attach**, find it in the Outliner and drag it onto what it rides on, once it's in place.
7. **Try it with Play:** walk past the bed, the sink and the closet, and open both doors. Nothing should catch you or stick out of a wall.
8. **Save** with **Ctrl+Shift+S**, then commit in VS Code's Source Control panel with a message such as `art: the version 2 props are in the room`.

The positions live in [later-props.csv](later-props.csv). After changing one, run `python3 Tools/later-props.py` in VS Code's terminal, which checks the names and fills in the tables below. They were checked for overlaps and looked at in a 3D viewer, not in Unreal yet.

## Pick one, not all

- **The window** takes the curtains, the blinds or the foil. Only show the one you own, or the one that's up. The tomato plant moves to the top of the fridge meanwhile.
- **The gifts** show up one at a time, as people give them.
- **The filter kit or the fan box:** the box is for whoever doesn't own the kit.
- **The tent** holds pots or the drying line, not both.

## The hole under the floorboard

The stash needs a real opening. Delete the cube called `Floor` and add these four (**Place Actors → Cube**), which leave exactly the board's opening free. Give them the floor's material. Then `SM_FloorHole` fits in it.

| Name | Location X, Y, Z | Scale |
| --- | --- | --- |
| `Floor_West` | -290, 0, -10 | 0.6, 5.4, 0.2 |
| `Floor_East` | 60, 0, -10 | 5.2, 5.4, 0.2 |
| `Floor_South` | -230, -127.5, -10 | 0.6, 2.85, 0.2 |
| `Floor_North` | -230, 152.5, -10 | 0.6, 2.35, 0.2 |

Until you do that, leave `SM_FloorHole` out and place the board at Z 0.

## The door's parts

The peephole and the deadbolt have to swing with the front door, so they go inside its Blueprint, not in the level:

1. Open `BP_FrontDoor`. In the Components panel, click `Door`.
2. Click **Add → Static Mesh**, name it `DoorViewer` and set its mesh to `SM_DoorViewer`. It should sit under `Door` in the list. If not, drag it onto `Door`.
3. Type its Location from the table. Do the same for the other three, clicking `Door` again each time first.
4. Click **Compile**, then **Save**.
5. Open `BP_ClosetDoor`, which gets the same four. Click each one, untick **Visible** and set **Collision Presets** to **NoCollision**, as you did with `Chain`.
6. Press **Play** and open the front door: all four should swing with it.

| Part | Mesh | Location on the door | To lock |
| --- | --- | --- | --- |
| `DoorViewer` | `SM_DoorViewer` | 50, 2.5, 160.1 | |
| `Deadbolt` | `SM_Deadbolt` | 93.5, 2.5, 124.7 | |
| `Deadbolt_Turn` | `SM_Deadbolt_Turn` | 93.5, 2.5, 124.7 | Turn it around Y by 90 |
| `DeadboltBolt` | `SM_DeadboltBolt` | 93.5, 2.5, 124.7 | Slide it 2.5 along X |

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
| `DoorViewer` | `SM_DoorViewer` | -200, -250, 160 | 0 |  | Part of BP_FrontDoor, not of the level: see [The door's parts](#the-doors-parts) |
| `Deadbolt` | `SM_Deadbolt` | -156.5, -250, 125 | 0 |  | Part of BP_FrontDoor, not of the level: see [The door's parts](#the-doors-parts) |
| `Deadbolt_Turn` | `SM_Deadbolt_Turn` | -156.5, -250, 125 | 0 |  | Part of BP_FrontDoor, not of the level: see [The door's parts](#the-doors-parts). Turn it around Y by 90 to lock |
| `DeadboltBolt` | `SM_DeadboltBolt` | -156.5, -250, 125 | 0 |  | Part of BP_FrontDoor, not of the level: see [The door's parts](#the-doors-parts). Slide it 2.5 along X to lock |
| `SmokeAlarm` | `SM_SmokeAlarm` | -120, -120, 260 | 0 |  | Ms. Varga looks at it from Spot_InsideDoor |
| `ClipFan` | `SM_ClipFan` | 245, 191, 98.5 | 180 |  | Clamped to the closet shelf. It blows level, just over the top of the plant |
| `ClipFan_Blades` | `SM_ClipFan_Blades` | 245, 191, 98.5 | 180 |  | Same place. Spin it |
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
| `PatrolCar` | `SM_PatrolCar` | 100, 1595, -1000 | -90 |  | A sample, parked across the street where you can see it. Down by your own wall it is hidden under the window |
| `Car_A` | `SM_Car` | 620, 1595, -1000 | -90 |  | Ordinary parked cars, so a car on its own never means police. Give each its own color |
| `Car_B` | `SM_Car` | -760, 1595, -1000 | -90 |  |  |
| `BuildingBin` | `SM_BuildingBin` | 500, 330, -1000 | 0 |  | Against the building's wall. Put it in the lobby once there is one |
| `BuildingBin_Lid` | `SM_BuildingBin_Lid` | 500, 291, -903 | 0 |  |  |

### Version 3

| Name | Model | Location X, Y, Z | Yaw | Scale | Notes |
| --- | --- | --- | --- | --- | --- |
| `WallCalendar` | `SM_WallCalendar` | 220, 115, 165 | 90 |  | Under the clock |

### Version 4

| Name | Model | Location X, Y, Z | Yaw | Scale | Notes |
| --- | --- | --- | --- | --- | --- |
| `GrowTent` | `SM_GrowTent_2x4` | 76, -218.5, 0 | 0 |  | GrowTent_2x4. Against the wall behind the table |
| `GrowTent_Flap` | `SM_GrowTent_Flap_Open` | 76, -218.5, 0 | 0 |  | Swap in SM_GrowTent_Flap when it's zipped shut |
| `Tent_Pot_A` | `SM_Pot_Fabric11L` | 48, -216, 1.3 | 0 |  |  |
| `Tent_Pot_B` | `SM_Pot_Fabric11L` | 104, -216, 1.3 | 0 |  | The second plant's own pot |
| `Tent_Lamp` | `SM_GrowLamp_SP200` | 76, -218.5, 120 | 0 |  | A sample height. It hangs from the tent's bars at Z 172 on SM_LampHanger |
| `DryingLine` | `SM_DryingLine` | 19, -204, 160 | 0 | 1.14, 1, 1 | Inside the tent once it's empty: dark and out of sight |
| `HangingBranch` | `SM_HangingBranch` | 56, -204, 155.3 | 0 |  | A sample: up to eight fit along the line |
| `LineClip` | `SM_LineClip` | 56, -204, 155.8 | 0 |  |  |
| `OutletTimer` | `SM_OutletTimer` | -20, 249.2, 30 | 180 |  | On the outlet. LampPlug moves 3.6 further from the wall and 2 down, into the timer |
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
| `Blinds` | `SM_Blinds` | -100, 250, 210 | 180 |  | Instead of the curtains. SM_Blinds_Raised goes at the same place. Turn Window_Light down while they're closed |
| `WindowFoil` | `SM_WindowFoil` | -100, 250, 90 | 180 |  | Window_Foil. Not together with the curtains or the blinds. Set Window_Light to 0 while it's up: the light sits on the room's side of the foil |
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
| `Gift_TomatoPlant` | `SM_Gift_TomatoPlant` | -65, 249.6, 93 | 180 |  | On the windowsill. Move it to the fridge's top (270, -40, 170) while the curtains, the blinds or the foil cover the window: the sill isn't deep enough for both |
| `Gift_VendingLabel` | `SM_Gift_VendingLabel` | 15, 250, 160 | 180 |  |  |
| `Gift_Drawing` | `SM_Gift_Drawing` | 235, -42, 102 | 90 |  | On the fridge door: attach it |

<!-- made by the script: end -->
