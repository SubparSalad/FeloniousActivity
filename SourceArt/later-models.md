# Models for demo versions 2 to 5

195 gray-box models: the props versions two to five need, and the people who come to your door. They wait here until each version is built. Version one's own models are in [README.md](README.md#gray-box-models), and where the fixed ones go in the room is in [Later props in the studio](../docs/level/later-props.md).

**Version one can use six of them now:** Lenny, Kai and Nadia, each a body and a head, for [weeks 15 and 16](../docs/guides/build-weeks/weeks-14-18.md).

They're plain on purpose, stand-ins until the fun check. Nothing here has been opened in Unreal yet. The sizes come from the files, and each was looked at in a 3D viewer next to the room.

## Making them again

Two scripts make them, for $0 and with no AI service. Both need numpy once: `sudo pacman -S python-numpy`. Either takes part of a name to make only those files.

```fish
python3 Tools/make-later-models.py
python3 Tools/make-visitor-models.py
python3 Tools/later-props.py
```

Run them in VS Code's terminal (**Terminal → New Terminal**), which opens in the repository's folder.

The last one fills in the tables on this page and on [Later props in the studio](../docs/level/later-props.md) from the [asset log](asset-log.csv). The shapes and materials all three model scripts share are in `Tools/meshkit.py`.

## Good to know

- **Which way they face.** With Yaw 0 in Unreal, a prop's front looks toward +Y, the window side. That's worked out from version one's models and still has to be seen in the editor: if the first one you place looks the wrong way, tell Claude before placing the rest.
- **"The box's: place both at the same spot"** means the part shares the other model's pivot. Give both the same Location and Rotation and they fit.
- **Fills** (`SM_CuringJar_Fill`, `SM_WaterGlass_Fill`, `SM_Bucket_Water`) work like the cash jar's: Scale Z is how full it is.
- **One mesh, many pictures.** `SM_Poster`, `SM_StickyNote`, `SM_Newspaper` and the sheets in `Environment/Papers` have one flat picture area, so each poster or letter is a material, not a new model.
- **What's wrong with the plant** is a set of small models put on it, named after `ShapeSign` in [`DT_GrowProblems`](../Data/Growing/DT_GrowProblems.csv). `SM_Sign_WetCollapse` takes the plant's place, since a collapsed seedling isn't standing any more.
- **An ordinary car** (`SM_Car`) goes with the patrol car. If the only car in the street is a police car, any car means police.
- **Not here on purpose.** Your hands (#195) come with animated characters: see [Motions](../docs/animation/README.md). The grow journal (#293) is `SM_Notebook` with another cover, a fake bill (#179) is version one's `SM_Cash_Bill` with another picture, and new strains are `SM_SeedPacket` with another picture.
- **Dead gear** needs no model of its own: a fan that quit is the same fan with its blades standing still.

## The people at the door

Each person is a body and a separate head, so the head can turn to look at the peephole. `SM_Visitor_Lenny_Slippers` is Lenny on a bad day, and uses Lenny's own head.

1. In `BP_Visitor`, add the body and turn it to **Yaw -90**, so the person faces the way the Blueprint moves.
2. Add the head as a child of the body, at the location in the table.
3. The coat is its own slot, `Graybox_Coat`. Give each person a color there. Color is never the only way to tell them apart: each has their own height, hair and clothes.

What they carry is a child of the body too. These places were checked in a 3D viewer:

| Who | Head at (X, Y, Z) | Carries | At (X, Y, Z) |
| --- | --- | --- | --- |
| Lenny | 0, 6, 148 | `SM_GroceryBag` | 5, 37, 108 |
| Kai | 0, 1, 147 | | |
| Nadia | 0, 0, 140 | | |
| Mitch | 0, 0, 151 | | |
| Doreen | 0, 3, 134 | `SM_CoveredPlate` | -14, 36, 108 |
| Doreen, with the cat | | `SM_Cat_Sit` | 6, 28, 103 |
| Mr. Pruitt | 0, 3, 144 | `SM_EnvelopeBook` | 6, 29, 119 |
| Ms. Varga | 0, 0, 138 | `SM_Clipboard` | 6, 26, 107 |
| Ms. Varga, looking around | | `SM_Flashlight` | -12, 30, 111 |
| Sal | 0, 1, 147 | `SM_Toolbox` | -28, 8, 51 |
| Deputy Coombs | 0, 0, 155 | | |
| Tobes | 0, 0, 159 | | |
| Wren | 0, 0, 139 | `SM_Paper_Card` | -12, 34, 112 |
| Plumber | 0, 0, 150 | `SM_Toolbox` | -25, 7, 52 |
| Emmett | 0, 0, 149 | `SM_DeliveryCarton`, at **Yaw 90** | 28, 3, 154 |

The rival who leaves a card is never seen and has no model, and Denise only ever texts. Lawsuit, Mr. Pruitt's dog, has three poses and stands at his feet.

## Every model

<!-- made by the script: start -->

### Version 1: 6 models

| For | Model | What it is | Size (cm) | Pivot |
| --- | --- | --- | --- | --- |
| Kai at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Kai` | Kai's body, in a hoodie, both hands in its pocket. The head goes at X 0, Y 1, Z 147, the right hand is at X -4, Y 20, Z 90 and the left at X 4, Y 20, Z 90 | 58.7 × 32.4 × 152.2 | Between the feet, on the floor |
| Kai at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Kai_Head` | Kai's head. Turn it around Z to look left or right, up to 70 degrees | 17.0 × 22.6 × 28.9 | The bottom of the neck. The body's row says where it goes |
| Lenny at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Lenny` | Lenny's body, a little stooped, in a windbreaker, one arm around a grocery bag. The head goes at X 0, Y 6, Z 148, the right hand is at X -1, Y 33, Z 111 and the left at X 24, Y 10, Z 76 | 56.1 × 52.7 × 153.1 | Between the feet, on the floor |
| Lenny at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Lenny_Head` | Lenny's head. Turn it around Z to look left or right, up to 70 degrees | 16.5 × 22.2 × 27.1 | The bottom of the neck. The body's row says where it goes |
| Nadia at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Nadia` | Nadia's body, in a long coat, one wrist up to read her watch. The head goes at X 0, Y 0, Z 140, the right hand is at X -21, Y 5, Z 72 and the left at X 11, Y 29, Z 111 | 47.1 × 48.9 × 145.2 | Between the feet, on the floor |
| Nadia at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Nadia_Head` | Nadia's head. Turn it around Z to look left or right, up to 70 degrees | 18.2 × 22.3 × 26.8 | The bottom of the neck. The body's row says where it goes |

### Version 2: 73 models

| For | Model | What it is | Size (cm) | Pivot |
| --- | --- | --- | --- | --- |
| blackout curtains (Curtains_Blackout) | `Environment/Studio/SM_CurtainRod` | Curtain rod, 170 cm, on two brackets. It stands 8 cm off the wall | 177.0 × 10.0 × 8.0 | Middle of the rod's length, on the wall |
| blackout curtains (Curtains_Blackout) | `Environment/Studio/SM_Curtain_Closed` | One blackout curtain, 142 cm long, drawn, 82 cm wide: two of them cover the window. Set Scale X to -1 for the other side | 84.5 × 6.0 × 142.0 | Its top outer corner, on the middle of the rod. It hangs toward +X |
| blackout curtains (Curtains_Blackout) | `Environment/Studio/SM_Curtain_Open` | One blackout curtain, 142 cm long, pushed to the side, 24 cm wide. Set Scale X to -1 for the other side | 24.7 × 9.5 × 142.0 | Its top outer corner, on the middle of the rod. It hangs toward +X |
| Coombs at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Coombs` | Coombs's body, in uniform, thumbs in the belt, under a wide hat. The head goes at X 0, Y 0, Z 155, the right hand is at X -15, Y 22, Z 93 and the left at X 15, Y 22, Z 93 | 75.1 × 42.7 × 160.1 | Between the feet, on the floor |
| Coombs at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Coombs_Head` | Coombs's head. Turn it around Z to look left or right, up to 70 degrees | 31.9 × 36.4 × 32.3 | The bottom of the neck. The body's row says where it goes |
| Deputy Coombs's radio | `Characters/Visitors/SM_HandRadio` | Two-way radio, 12 cm plus its antenna | 6.0 × 3.5 × 24.3 | Center of the base, standing up |
| Doreen at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Doreen` | Doreen's body, in a quilted robe, one hand out for a plate and one arm for the cat. The head goes at X 0, Y 3, Z 134, the right hand is at X -14, Y 30, Z 106 and the left at X 2, Y 28, Z 101 | 51.5 × 52.0 × 139.1 | Between the feet, on the floor |
| Doreen at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Doreen_Head` | Doreen's head. Turn it around Z to look left or right, up to 70 degrees | 18.1 × 24.0 × 26.2 | The bottom of the neck. The body's row says where it goes |
| Doreen's plate (#165) | `Characters/Visitors/SM_BananaBread` | Banana bread, 21 x 11 x 8 cm, two slices already cut | 27.8 × 10.8 × 8.9 | Center of the base |
| Doreen's plate (#165) | `Characters/Visitors/SM_CoveredPlate` | A dinner plate covered in foil, 25 cm across | 25.0 × 25.0 × 8.0 | Center of the base |
| hiding small things (HidingSpot_Cereal) | `Environment/Studio/SM_CerealBox` | Family-size cereal box, 20 x 7 x 30 cm, its top flap a little open | 20.0 × 7.1 × 30.0 | Center of the base |
| Lenny's grocery bag, and groceries (#168) | `Characters/Visitors/SM_GroceryBag` | Paper grocery bag, 30 x 18 x 38 cm, with a loaf and greens showing | 30.6 × 18.4 × 48.5 | Center of the base |
| looking under the mattress (HidingSpot_Mattress) | `Environment/Studio/SM_BedPillow` | A flat pillow, 65 x 42 cm | 65.0 × 42.0 × 11.0 | Center of the base |
| looking under the mattress (HidingSpot_Mattress) | `Environment/Studio/SM_Blanket` | A blanket thrown back over the foot of the bed, 150 x 95 cm | 140.4 × 101.0 × 17.1 | Center of its underside. Put it on the mattress's top |
| looking under the mattress (HidingSpot_Mattress) | `Environment/Studio/SM_Mattress` | The mattress on the floor, 140 x 200 x 25 cm, with a dip where Ash sleeps | 140.0 × 200.0 × 24.7 | Bottom of its long edge at the wall, in the middle. It tips up when you turn it around Y |
| Mitch at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Mitch` | Mitch's body, in a new work jacket that still has its folds. The head goes at X 0, Y 0, Z 151, the right hand is at X -28, Y 5, Z 78 and the left at X 28, Y 5, Z 78 | 62.5 × 32.9 × 156.6 | Between the feet, on the floor |
| Mitch at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Mitch_Head` | Mitch's head. Turn it around Z to look left or right, up to 70 degrees | 16.8 × 22.7 × 28.6 | The bottom of the neck. The body's row says where it goes |
| Mr. Pruitt's envelope book (#271) | `Characters/Visitors/SM_EnvelopeBook` | The rent book: 20 x 11 cm, with an envelope for each unit and a strap | 20.0 × 11.4 × 3.1 | Center of the base |
| notes, bills and cards (#300, #302) | `Environment/Papers/SM_Envelope` | Long envelope, 24 x 10.5 cm, with an address window: the power bill, and Lenny's cash | 24.1 × 10.5 × 0.6 | Center of the base, lying face up |
| notes, bills and cards (#300, #302) | `Environment/Papers/SM_Newspaper` | Folded newspaper, 29 x 19 cm: the one Doreen comes out for | 29.0 × 19.4 × 1.8 | Center of the base |
| notes, bills and cards (#300, #302) | `Environment/Papers/SM_Paper_BusinessCard` | A business card: Deputy Coombs's and Mitch's. 8.9 x 5.1 cm, one picture across the sheet | 8.9 × 5.1 × 0.0 | Center, lying face up. Turn it 90 degrees around X to hang it on a wall |
| notes, bills and cards (#300, #302) | `Environment/Papers/SM_Paper_Card` | An index card: the rival's card and Nadia's rules. 12.7 x 7.6 cm, one picture across the sheet | 12.7 × 7.6 × 0.0 | Center, lying face up. Turn it 90 degrees around X to hang it on a wall |
| notes, bills and cards (#300, #302) | `Environment/Papers/SM_Paper_Letter` | A letter-size sheet: notices, the sheriff's flyer, the power bill. 21.6 x 27.9 cm, one picture across the sheet | 21.6 × 27.9 × 0.5 | Center, lying face up. Turn it 90 degrees around X to hang it on a wall |
| notes, bills and cards (#300, #302) | `Environment/Papers/SM_Paper_Note` | Notepaper: Doreen's notes under the door. 14 x 20.3 cm, one picture across the sheet | 14.0 × 20.3 × 0.4 | Center, lying face up. Turn it 90 degrees around X to hang it on a wall |
| patrols that rise with heat (#6, #257) | `Environment/Street/SM_PatrolCar` | Patrol car, 490 x 186 x 158 cm with its light bar | 212.0 × 492.1 × 158.0 | Center of the base |
| Plumber's job for you (#301) | `Characters/Visitors/SM_CardboardBox` | A taped box, 32 x 24 x 20 cm. You keep it. You don't open it | 32.2 × 24.0 × 20.1 | Center of the base |
| Pruitt at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Pruitt` | Pruitt's body, in a cardigan, both hands on his envelope book. The head goes at X 0, Y 3, Z 144, the right hand is at X 0, Y 27, Z 117 and the left at X 0, Y 27, Z 117 | 50.9 × 45.6 × 148.8 | Between the feet, on the floor |
| Pruitt at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Pruitt_Head` | Pruitt's head. Turn it around Z to look left or right, up to 70 degrees | 16.3 × 22.0 × 26.4 | The bottom of the neck. The body's row says where it goes |
| Sal at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Sal` | Sal's body, broad, in a work shirt and a cap, a hand down for his toolbox. The head goes at X 0, Y 1, Z 147, the right hand is at X -28, Y 6, Z 76 and the left at X 28, Y 6, Z 76 | 62.6 × 32.9 × 152.2 | Between the feet, on the floor |
| Sal at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Sal_Head` | Sal's head. Turn it around Z to look left or right, up to 70 degrees | 16.7 × 27.3 × 28.3 | The bottom of the neck. The body's row says where it goes |
| Sal the repairman (#299), and Plumber | `Characters/Visitors/SM_Toolbox` | Steel toolbox, 45 x 20 x 22 cm, its handle up | 45.6 × 21.2 × 24.3 | Center of the base |
| the animals in the building | `Characters/Visitors/SM_Cat_Sit` | Sergeant, Doreen's cat, sitting: 32 cm to the tips of the ears. It also fits in her left arm | 22.7 × 25.1 × 31.6 | Between its feet, on the floor |
| the animals in the building | `Characters/Visitors/SM_Cat_Walk` | Sergeant walking, 45 cm long without the tail, which is straight up | 12.4 × 44.9 × 42.1 | Between its feet, on the floor |
| the animals in the building | `Characters/Visitors/SM_Dog_Sit` | Lawsuit sitting on your floor | 11.1 × 27.3 × 22.8 | Between its feet, on the floor |
| the animals in the building | `Characters/Visitors/SM_Dog_Sniff` | Lawsuit with his nose to the floor, at the gap under your door | 8.9 × 28.6 × 20.4 | Between its feet, on the floor |
| the animals in the building | `Characters/Visitors/SM_Dog_Stand` | Lawsuit, Mr. Pruitt's dog, standing: 23 cm long without the tail and about 22 tall, the size of a loaf of bread | 8.9 × 30.0 × 21.6 | Between its feet, on the floor |
| the box that lines the stash (SmallBox) | `Environment/Studio/SM_ShoeBox` | Shoebox-sized box, open. It holds 4 liters, what the floorboard stash holds, and fits in the hole | 30.5 × 15.6 × 9.3 | Center of the base |
| the box that lines the stash (SmallBox) | `Environment/Studio/SM_ShoeBox_Lid` | The shoebox's lid | 31.2 × 16.2 × 2.0 | Center of its underside. It sits 7.6 cm above the box's base |
| the bus stop (#217) | `Environment/Street/SM_BusShelter` | Bus shelter, 320 x 140 x 245 cm, with a bench and a route board | 328.0 × 148.0 × 245.0 | Center of the base, open at the front |
| the bus stop (#217) | `Environment/Street/SM_BusStopSign` | Bus stop sign on a pole, 260 cm tall | 40.0 × 6.7 × 260.0 | Center of the base |
| the clip fan (Fan_Clip) | `Growing/SM_ClipFan` | Clip fan, 18 cm across, on a clamp for the closet shelf | 18.7 × 16.1 × 33.3 | Middle of the blades. The clamp's jaw is 20 cm lower and opens to the back |
| the clip fan (Fan_Clip) | `Growing/SM_ClipFan_Blades` | The clip fan's three blades | 13.7 × 3.5 × 15.7 | The fan's: place both at the same spot, then spin it around the axis toward the front |
| the deadbolt (#154, Lock_Deadbolt) | `Environment/Studio/SM_Deadbolt` | Deadbolt: the housing on the room side, its bolt, and the keyhole on the hallway side of a 5 cm door | 10.2 × 8.6 × 6.8 | Middle of the housing, on the room side of the door, 6.5 cm from the door's edge |
| the deadbolt (#154, Lock_Deadbolt) | `Environment/Studio/SM_DeadboltBolt` | The bolt that slides into the door frame. Slide it 2.5 cm along X to lock | 2.8 × 1.8 × 2.5 | The housing's: place both at the same spot. It shows past the door's edge |
| the deadbolt (#154, Lock_Deadbolt) | `Environment/Studio/SM_Deadbolt_Turn` | The deadbolt's thumb turn. Upright is unlocked: turn it a quarter to lock | 1.8 × 1.9 × 4.2 | The housing's: place both at the same spot, then turn it around the axis out of the door |
| the filter kit (Exhaust_FilterKit) | `Growing/SM_CarbonFilter` | Carbon filter for a 10 cm duct: a mesh drum 17.7 cm across and 30 long, on two straps | 18.6 × 30.0 × 24.3 | Its middle. The end that joins the fan is at the back |
| the filter kit (Exhaust_FilterKit) | `Growing/SM_DuctGrille` | Slatted grille, 15 cm, where the duct leaves the room | 15.0 × 1.7 × 15.0 | Center of the back, against the wall. The duct joins its front |
| the filter kit (Exhaust_FilterKit) | `Growing/SM_Duct_10cm` | Ribbed foil duct, 10 cm across and 1 m long | 10.6 × 100.0 × 10.6 | The middle of its front end. Scale Y is its length in meters |
| the filter kit (Exhaust_FilterKit) | `Growing/SM_ExhaustFan_10cm` | Inline fan for a 10 cm duct, 17 cm across and 30 long, on two straps that reach the ceiling 15 cm above | 17.9 × 30.0 × 25.5 | Its middle. Air goes in at the front and out at the back |
| the floorboard stash (#116, Stash_Floorboard) | `Environment/Studio/SM_FloorHole` | The space under the floorboard: 60 x 20 cm and 14 deep, between two joists. The Floor cube needs an opening here first | 62.0 × 24.0 × 14.9 | Middle of its top edge, level with the floor |
| the floorboard stash (#116, Stash_Floorboard) | `Environment/Studio/SM_Floorboard` | The loose floorboard, 60 x 20 cm, with a finger gap at one end | 59.4 × 19.6 × 2.1 | Bottom of its left end, so it lifts when you turn it around Y |
| the inspection (Ms. Varga) | `Characters/Visitors/SM_Clipboard` | Clipboard with the inspection form, 23 x 32 cm, and its pen | 23.0 × 32.4 × 1.7 | Center of the back, lying face up |
| the inspection (Ms. Varga) | `Characters/Visitors/SM_Flashlight` | Small flashlight, 13 cm long | 3.8 × 13.0 × 3.8 | Middle of its grip. The light leaves the front |
| the inspection (Ms. Varga) | `Characters/Visitors/SM_Pen` | Ballpoint pen, 14 cm, lying down | 14.0 × 0.9 × 1.0 | Middle of its length |
| the inspection (Ms. Varga) and the smoke alarm | `Environment/Studio/SM_SmokeAlarm` | Smoke alarm, 13 cm across, with a test button and a small light | 13.0 × 13.0 × 4.0 | Top center, against the ceiling |
| the leaking pipe (#299) | `Environment/Studio/SM_Bucket` | A bucket for the leak, 24 cm tall, with its handle down | 27.3 × 27.2 × 26.8 | Center of the base |
| the leaking pipe (#299) | `Environment/Studio/SM_Bucket_Water` | The water in the bucket. Scale Z is how full it is, from 0 to 1 | 23.8 × 23.8 × 19.1 | The bucket's: place both at the same spot |
| the leaking pipe (#299) | `Environment/Studio/SM_SinkPipe` | The bend under the sink, with the joint that drips. Drops fall 27 cm below the pivot | 5.8 × 31.9 × 25.9 | Middle of the drain, against the sink's underside. The pipe ends at the back of the cabinet |
| the peephole (#272, Peephole) | `Environment/Studio/SM_DoorViewer` | Door viewer through a 5 cm door: a brass ring and glass on both sides | 2.7 × 5.9 × 2.7 | Its middle, on the room side of the door. It goes 160 cm up, in the middle of the door |
| the pry bar (PryBar) | `Environment/Studio/SM_PryBar` | Pry bar, 38 cm, lying on its side: a hooked claw and a flat end | 37.2 × 13.6 × 1.4 | Middle of its length, on the floor |
| the window to the street (#257) | `Environment/Street/SM_Car` | An ordinary car, 490 x 186 x 147 cm. Give Graybox_Coat a color for each one, so the patrol car isn't the only car in town | 212.0 × 492.5 × 147.0 | Center of the base |
| the window to the street (#257) | `Environment/Street/SM_Streetlight` | Streetlight, 8 m tall, with an arm 160 cm long | 34.0 × 226.7 × 811.0 | Center of the base. The arm reaches toward the front |
| the window to the street (#257) | `Environment/Studio/SM_Window_Frame` | Window frame for the 120 x 120 cm opening, with its upper pane and an inside sill | 132.0 × 21.5 × 126.0 | Bottom middle of the opening, level with the wall inside the room |
| the window to the street (#257) | `Environment/Studio/SM_Window_Sash` | The lower pane, which slides up to open the window. Raise it on Z by up to 50 cm | 111.6 × 5.6 × 59.9 | The frame's: place both at the same spot |
| trash and what's in it (#287) | `Environment/Street/SM_BuildingBin` | The building's bin on wheels, 58 x 72 x 100 cm, open. Anyone may look inside | 58.0 × 75.5 × 97.0 | Center of the base |
| trash and what's in it (#287) | `Environment/Street/SM_BuildingBin_Lid` | The bin's lid | 59.0 × 74.0 × 5.0 | Middle of its hinge at the back. It sits 39 cm behind the bin's pivot and 97 cm up. Turn it around X to open it |
| trash and what's in it (#287) | `Environment/Studio/SM_TrashBag` | A full trash bag, tied at the top, about 45 cm across | 46.7 × 40.6 × 50.0 | Center of the base |
| trash and what's in it (#287) | `Environment/Studio/SM_TrashCan` | Kitchen trash can, 40 cm tall, with a bag folded over its rim | 30.6 × 30.6 × 40.0 | Center of the base |
| under the sink (#299) | `Environment/Studio/SM_KitchenDoor` | One cabinet door, 44 x 60 cm. The kitchenette takes four: turn two of them around by setting Scale X to -1 | 43.9 × 5.1 × 60.0 | Bottom of its hinge edge at the front of the cabinet. It swings when you turn it around Z |
| under the sink (#299) | `Environment/Studio/SM_KitchenDrawer` | One drawer, 42 x 13 cm and 45 deep. The kitchenette takes two. Slide it out along Y by up to 38 cm | 41.6 × 50.1 × 13.0 | Bottom center of its front |
| under the sink (#299) | `Environment/Studio/SM_Kitchenette` | The kitchenette's cabinet and worktop with its sink, 180 x 60 x 90 cm, empty behind the doors. It takes the place of the Counter and Sink cubes | 180.0 × 60.0 × 90.4 | Center of the base |
| Varga at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Varga` | Varga's body, one hand out with a flashlight, a clipboard on the other arm. The head goes at X 0, Y 0, Z 138, the right hand is at X -12, Y 28, Z 109 and the left at X 0, Y 26, Z 104 | 49.4 × 46.9 × 142.6 | Between the feet, on the floor |
| Varga at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Varga_Head` | Varga's head. Turn it around Z to look left or right, up to 70 degrees | 16.7 × 26.1 × 26.4 | The bottom of the neck. The body's row says where it goes |

### Version 3: 15 models

| For | Model | What it is | Size (cm) | Pivot |
| --- | --- | --- | --- | --- |
| a glass of water (#168) | `Characters/Player/SM_WaterGlass` | Drinking glass, 7.5 cm across and 12 tall | 7.4 × 7.4 × 12.0 | Center of the base |
| a glass of water (#168) | `Characters/Player/SM_WaterGlass_Fill` | The water in the glass. Scale Z is how full it is, from 0 to 1 | 6.6 × 6.6 × 8.9 | The glass's: place both at the same spot |
| banding cash into bricks (CashBrick, #69) | `Economy/SM_CashBrick` | A neat brick: $100 squared up with a rubber band around it | 15.6 × 6.8 × 1.0 | Center of the base |
| banding cash into bricks (CashBrick, #69) | `Economy/SM_CashBrick_Rushed` | A rushed brick: the notes stick out and it bulges on both sides of the band | 16.8 × 8.7 × 1.3 | Center of the base |
| banding cash into bricks (CashBrick, #69) | `Economy/SM_RubberBand` | One rubber band, 7 cm, lying loose | 7.4 × 5.4 × 0.2 | Center of the base |
| banding cash into bricks (RubberBands_100) | `Economy/SM_RubberBands_Bag` | A bag of 100 rubber bands, 11 x 14 cm | 11.0 × 14.3 × 2.6 | Center of the base |
| counting cash by hand (#69) | `Economy/SM_CashPile` | Loose bills in a heap, waiting to be counted, about 24 cm across | 21.5 × 19.9 × 3.8 | Center of the base |
| free samples (SampleBag) | `Products/SM_SampleBag` | A sample: half a gram in a small baggie, 4 x 5 cm | 4.0 × 5.2 × 1.1 | Center of the base |
| orders with requested times (#101) and paydays | `Environment/Papers/SM_WallCalendar` | Wall calendar, 30 x 45 cm: a picture above, the month below | 30.0 × 1.4 × 46.3 | The nail it hangs from, against the wall |
| the notebook of who owes what (#228), and the recipe notebook (C38) | `Environment/Papers/SM_Notebook` | Ash's notebook, 14 x 20 cm, shut, with an elastic around it | 14.6 × 20.6 × 1.7 | Center of the base |
| the notebook of who owes what (#228), and the recipe notebook (C38) | `Environment/Papers/SM_Notebook_Open` | The same notebook open flat, 28 x 20 cm. Each page has its own 0 to 1 picture | 28.8 × 20.4 × 1.3 | Center of the base |
| Tobes at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Tobes` | Tobes's body, tall, his hair swept up, in a very clean jacket. The head goes at X 0, Y 0, Z 159, the right hand is at X -25, Y 6, Z 82 and the left at X 25, Y 6, Z 82 | 57.5 × 31.7 × 164.5 | Between the feet, on the floor |
| Tobes at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Tobes_Head` | Tobes's head. Turn it around Z to look left or right, up to 70 degrees | 17.0 × 23.1 × 32.7 | The bottom of the neck. The body's row says where it goes |
| Wren at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Wren` | Wren's body, in a coat over a bar apron, a card in one hand. The head goes at X 0, Y 0, Z 139, the right hand is at X -12, Y 29, Z 110 and the left at X 21, Y 5, Z 72 | 47.5 × 48.2 × 144.4 | Between the feet, on the floor |
| Wren at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Wren_Head` | Wren's head. Turn it around Z to look left or right, up to 70 degrees | 16.8 × 22.2 × 29.7 | The bottom of the neck. The body's row says where it goes |

### Version 4: 54 models

| For | Model | What it is | Size (cm) | Pivot |
| --- | --- | --- | --- | --- |
| checking ripeness by eye (Loupe_60x, #16) | `Growing/SM_Loupe` | Folding loupe, 60x, open: 7 cm | 7.1 × 1.2 × 2.8 | Middle of the lens |
| cleaning the closet (Cleaner_Closet, #15) | `Growing/SM_ClosetCleaner` | Closet cleaner, 1 liter: a bottle 9.2 cm across and 23 tall | 9.3 × 9.3 × 23.0 | Center of the base |
| clones (#13) | `Growing/SM_Clone` | A cutting in a starter plug, 9 cm tall with three leaves | 10.1 × 7.5 × 10.0 | Center of the plug's base |
| clones (#13) | `Growing/SM_CloneDome` | The clear dome that keeps clones damp, 18 cm tall, with two vents | 25.6 × 17.6 × 13.9 | The tray's: place both at the same spot |
| clones (#13) | `Growing/SM_CloneTray` | Tray for six plugs, 26 x 18 cm. Plugs stand 8 cm apart, 0.8 cm up | 26.0 × 18.0 × 5.0 | Center of the base |
| curing (Jars_Cure, #17) | `Products/SM_CuringJar` | Glass jar, 1 liter: 10 cm across and 16 tall, open | 10.0 × 10.1 × 16.0 | Center of the base |
| curing (Jars_Cure, #17) | `Products/SM_CuringJar_Box` | Box of six jars, 34 x 23 x 18 cm | 34.0 × 23.0 × 18.0 | Center of the base |
| curing (Jars_Cure, #17) | `Products/SM_CuringJar_Fill` | The buds in the jar. Scale Z is how full it is, from 0 to 1 | 9.0 × 9.0 × 13.4 | The jar's: place both at the same spot |
| curing (Jars_Cure, #17) | `Products/SM_CuringJar_Lid` | The jar's lid. Lift it off to let the jar breathe | 8.8 × 8.8 × 2.1 | The jar's: place both at the same spot |
| deliveries at the door (Emmett) | `Characters/Visitors/SM_DeliveryCarton` | Delivery box, 45 x 30 x 28 cm, taped shut with a shipping label | 45.2 × 30.0 × 28.1 | Center of the base |
| deliveries at the door (Emmett) | `Characters/Visitors/SM_DeliveryCarton_Open` | The same box opened, its flaps out | 68.9 × 53.9 × 28.0 | Center of the base |
| drying the harvest (DryingLine, #17) | `Growing/SM_DryingLine` | Drying line between two hooks. Scale X is its length in meters | 101.6 × 1.6 × 6.0 | Its left end, where the hook screws in |
| drying the harvest (DryingLine, #17) | `Growing/SM_HangingBranch` | A cut branch hanging upside down, 32 cm, five buds and a few leaves on it | 7.1 × 4.9 × 33.0 | The cut end, where the clip holds it |
| drying the harvest (DryingLine, #17) | `Growing/SM_LineClip` | Wooden clip, 7 cm | 1.0 × 3.0 × 7.1 | Where it grips the line. It hangs below |
| Emmett at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Emmett` | Emmett's body, one hand up under a box on his shoulder, a phone strapped to the other wrist. The head goes at X 0, Y 0, Z 149, the right hand is at X -14, Y 31, Z 118 and the left at X 18, Y 9, Z 150 | 55.0 × 51.5 × 156.9 | Between the feet, on the floor |
| Emmett at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Emmett_Head` | Emmett's head. Turn it around Z to look left or right, up to 70 degrees | 16.7 × 27.4 × 28.6 | The bottom of the neck. The body's row says where it goes |
| filtered water (Filter_Water, #289) | `Growing/SM_WaterPitcher` | Filter pitcher, 25 x 11 x 26 cm. Water leaves it 14 cm to the right of the pivot | 28.3 × 11.0 × 26.0 | Center of the base |
| helpful bugs (Bugs_Helpful, #15) | `Growing/SM_BugsCup` | Paper cup with a mesh lid, 9 cm tall, and a few helpful bugs out for a walk | 8.9 × 7.6 × 9.2 | Center of the base |
| leaf spray (Spray_Leaf, #15) | `Growing/SM_LeafSpray` | Spray bottle, half a liter, 24 cm tall. The mist leaves 7 cm in front of the pivot and 22 up | 7.7 × 10.7 × 24.0 | Center of the base |
| male plants (#292) | `Growing/SM_Plant_Male` | A male plant in flower, about 52 cm: small round sacs hang in bunches where buds would be | 30.5 × 30.7 × 53.0 | Base of the stem, at soil level |
| plant food (Food_Plant, #289) | `Growing/SM_PlantFood` | Plant food, half a liter: a bottle 7.4 cm across and 17 tall | 7.5 × 7.5 × 17.0 | Center of the base |
| plant problems (#15, DT_GrowProblems) | `Growing/SM_Sign_EdgeCurl` | A leaf 17 cm long, its edges folded up like a taco: too hot | 17.0 × 11.7 × 2.8 | The stalk's end, where it joins the stem |
| plant problems (#15, DT_GrowProblems) | `Growing/SM_Sign_Flies` | A dozen tiny flies circling, 22 cm across: fungus gnats. Turn it slowly around Z | 16.5 × 18.8 × 7.8 | Middle of the swarm, 6 cm above the soil |
| plant problems (#15, DT_GrowProblems) | `Growing/SM_Sign_FuzzyBud` | A bud that has gone soft and sunk in on one side under gray fuzz, 6 cm: bud rot | 4.0 × 4.1 × 6.4 | Bottom of the bud |
| plant problems (#15, DT_GrowProblems) | `Growing/SM_Sign_LowerLeafDrop` | Four leaves that hung down and fell on the soil: it's hungry | 15.1 × 27.4 × 1.1 | Center of the soil's top. It reaches 13 cm out |
| plant problems (#15, DT_GrowProblems) | `Growing/SM_Sign_NewLeafTwist` | New leaves at the top, small and twisted: the soil's pH is off | 7.8 × 8.9 × 4.1 | Middle of the stem's tip |
| plant problems (#15, DT_GrowProblems) | `Growing/SM_Sign_PowderPatches` | A leaf 17 cm long with raised, dusty patches on it: powdery mildew | 17.0 × 11.7 × 1.5 | The stalk's end, where it joins the stem |
| plant problems (#15, DT_GrowProblems) | `Growing/SM_Sign_TipCurl` | A leaf 17 cm long with every tip curled up: too much plant food | 13.9 × 8.9 × 4.1 | The stalk's end, where it joins the stem |
| plant problems (#15, DT_GrowProblems) | `Growing/SM_Sign_Webbing` | Fine webs strung between two leaves and the stem, about 14 cm: spider mites | 12.6 × 6.1 × 13.1 | On the stem, between two leaves |
| plant problems (#15, DT_GrowProblems) | `Growing/SM_Sign_WetCollapse` | A whole plant hanging limp over wet soil, 20 cm tall: root rot. Swap it in for the plant | 19.4 × 10.2 × 21.4 | Base of the stem, at soil level |
| Plumber at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Plumber` | Plumber's body, bearded, in a clean work jacket, a hand down for the toolbox he never opens. The head goes at X 0, Y 0, Z 150, the right hand is at X -25, Y 5, Z 77 and the left at X 25, Y 5, Z 77 | 57.4 × 31.5 × 155.8 | Between the feet, on the floor |
| Plumber at the door (DT_HallPeople) | `Characters/Visitors/SM_Visitor_Plumber_Head` | Plumber's head. Turn it around Z to look left or right, up to 70 degrees | 16.7 × 22.6 × 28.5 | The bottom of the neck. The body's row says where it goes |
| pre-rolls (C22) | `Products/SM_PreRoll` | One pre-roll, 11 cm, twisted at the end | 11.2 × 1.0 × 1.0 | Middle of its length, on its side |
| pre-rolls (C22) | `Products/SM_RollingPapers` | Pack of 50 rolling papers, 11 x 3 cm, one paper showing | 11.0 × 4.4 × 1.1 | Center of the base |
| setting a scale right (Weight_Calibration) | `Products/SM_CalibrationWeight` | 50 g calibration weight, 1.8 cm across and 3 tall | 1.8 × 1.8 × 3.0 | Center of the base |
| smell-proof bags (MylarBag) | `Products/SM_MylarBag` | Smell-proof bag, 10 x 15 cm, filled and standing | 10.0 × 5.1 × 15.0 | Center of the base |
| sticky traps (Traps_Sticky, #15) | `Growing/SM_StickyTrap` | A yellow sticky card, 8 x 13 cm, on a stick in the soil. Flies land on both sides | 8.0 × 0.5 × 22.0 | Bottom of the stick, 4 cm into the soil |
| sticky traps (Traps_Sticky, #15) | `Growing/SM_StickyTrap_Flies` | The flies stuck on the card. Show it once the trap has worked | 7.1 × 0.5 × 11.7 | The trap's: place both at the same spot |
| the better scale (Scale_Jeweler) | `Products/SM_Scale_Jeweler` | Jeweler's scale, 10 x 13 cm, with a wind cover. Set buds on it at 2.6 cm | 10.0 × 13.0 × 5.5 | Center of the base |
| the first lamp upgrade (Lamp_SP100, #259) | `Growing/SM_GrowLamp_SP100` | LED board, 34 x 26 cm, twice as bright as the starter lamp | 34.0 × 26.0 × 4.8 | Top center, where it hangs |
| the grow tent (GrowTent_2x4, #276) | `Growing/SM_GrowTent_2x4` | Grow tent, 120 x 60 x 180 cm, with a bright lining, two bars to hang a lamp from and an open front | 120.0 × 61.1 × 180.0 | Center of the base |
| the grow tent (GrowTent_2x4, #276) | `Growing/SM_GrowTent_Flap` | The tent's front, zipped shut | 120.0 × 1.6 × 175.0 | The tent's: place both at the same spot |
| the grow tent (GrowTent_2x4, #276) | `Growing/SM_GrowTent_Flap_Open` | The tent's front rolled up and tied at the top | 112.0 × 10.1 × 9.9 | The tent's: place both at the same spot |
| the lamp for the tent (Lamp_SP200, #259) | `Growing/SM_GrowLamp_SP200` | Long LED board, 66 x 26 cm, for two plants | 66.0 × 26.0 × 4.8 | Top center, where it hangs |
| the outlet timer (Timer_Outlet) | `Growing/SM_OutletTimer` | Timer that plugs into the outlet, 7 x 11 cm, with a socket on its front, below the dial | 7.0 × 3.9 × 11.0 | Center of the back, on the outlet's face: 0.8 cm off the wall |
| the outlet timer (Timer_Outlet) | `Growing/SM_OutletTimer_Dial` | The timer's dial, which turns once a day | 4.7 × 0.9 × 4.7 | Middle of the dial, 1.2 cm above the timer's pivot and 3.9 in front |
| the pH test kit (Kit_pH) | `Growing/SM_PhKit` | The kit's tray, 14 x 9 cm, with its two bottles and a color card. The vial is separate | 14.0 × 9.0 × 6.8 | Center of the base |
| the pH test kit (Kit_pH) | `Growing/SM_PhVial` | Test vial, 7 cm tall. The water in it has its own slot, for the color it turns | 2.2 × 2.2 × 7.0 | Center of the base |
| the soil pH fixer (Fixer_Ph, #290) | `Growing/SM_PhFixer` | Soil pH fixer, a quarter liter: a bottle 6 cm across and 13 tall | 6.1 × 6.1 × 13.0 | Center of the base |
| the thermometer and humidity meter (Meter_ThermoHygro) | `Growing/SM_ClimateMeter` | Small meter, 7 x 7 cm, on its stand | 7.2 × 3.7 × 7.2 | Center of the base |
| topping (#291) | `Growing/SM_Plant_Topped_Flowering` | Flowering plant that was topped, about 38 cm: four tops the same height, each with a small bud | 41.9 × 41.3 × 37.6 | Base of the stem, at soil level |
| topping (#291) | `Growing/SM_Plant_Topped_Ripe` | Ripe plant that was topped, about 47 cm: four full tops, ready to harvest | 45.7 × 45.8 × 47.2 | Base of the stem, at soil level |
| topping (#291) | `Growing/SM_Plant_Topped_Vegetative` | Vegetative plant that was topped, about 26 cm: its top is cut, and four branches share the light | 29.6 × 30.0 × 26.0 | Base of the stem, at soil level |
| wiping the leaves (WipeLeaves, #15) | `Growing/SM_Cloth` | A folded cloth, 16 x 14 cm | 16.0 × 14.0 × 2.0 | Center of the base |

### Version 5: 47 models

| For | Model | What it is | Size (cm) | Pivot |
| --- | --- | --- | --- | --- |
| a rug over the loose board (#260) | `Environment/Studio/SM_Rug` | Rug, 160 x 110 cm, with a fringe. One picture across the top | 171.1 × 110.0 × 1.0 | Center of the base |
| a second shelf (#260) | `Environment/Studio/SM_WallShelf` | Wall shelf, 60 x 20 cm, on two brackets | 60.0 × 20.0 × 17.0 | Middle of its back edge, on the wall. Its top is 2 cm up |
| cooking (#168) | `Environment/Studio/SM_Bowl` | Bowl, 17 cm across and 7 tall. Noodles go in it 0.5 cm up, at 0.85 of their size | 17.0 × 17.0 × 7.0 | Center of the base |
| cooking (#168) | `Environment/Studio/SM_NoodlePacket` | Packet of instant noodles, 12 x 10 cm | 12.4 × 9.6 × 2.6 | Center of the base |
| cooking (#168) | `Environment/Studio/SM_Saucepan` | Saucepan, 18 cm across and 10 tall, its handle to the right | 34.4 × 18.6 × 11.0 | Center of the base |
| cooking (#168) | `Environment/Studio/SM_Saucepan_Noodles` | Noodles in water, for the pan or the bowl | 17.3 × 17.3 × 1.6 | The pan's: place both at the same spot |
| foil over the window (Foil_Roll) | `Growing/SM_FoilRoll` | Box of kitchen foil, 31 cm long, with a sheet pulled out | 31.0 × 10.9 × 5.2 | Center of the base |
| foil over the window (Window_Foil) | `Environment/Studio/SM_WindowFoil` | Foil taped over the window, 126 x 126 cm, badly creased | 127.8 × 2.2 × 127.8 | Bottom middle of the window's opening, level with the wall inside the room |
| gifts (Room.Gift) | `Environment/Gifts/SM_Gift_BusPhoto` | Lenny's photo of eleven people and a bus, 18 x 13 cm in a frame on its stand | 20.0 × 7.9 × 14.7 | Center of the base |
| gifts (Room.Gift) | `Environment/Gifts/SM_Gift_Clock` | Tobes's clock, 11 x 6 x 9 cm. It has the right time. That's all anybody knows about it | 11.0 × 6.0 × 9.4 | Center of the base |
| gifts (Room.Gift) | `Environment/Gifts/SM_Gift_Drawing` | The ghost drawing from Mom's box, 28 x 22 cm, held up by two strips of tape | 30.1 × 0.1 × 23.1 | Center of the back, against the wall |
| gifts (Room.Gift) | `Environment/Gifts/SM_Gift_Folder` | Nadia's folder, 30 x 23 cm, with a tab for 4B. There's nothing in it | 30.0 × 24.5 × 0.7 | Center of the base, lying face up |
| gifts (Room.Gift) | `Environment/Gifts/SM_Gift_NameTag` | Name tag, 9 x 6 cm, with a pin on its back | 9.0 × 6.0 × 0.4 | Center of the base, lying face up |
| gifts (Room.Gift) | `Environment/Gifts/SM_Gift_Tin` | Doreen's old mail tin, 19 x 13 x 8 cm. The lid is separate | 19.0 × 13.0 × 6.2 | Center of the base |
| gifts (Room.Gift) | `Environment/Gifts/SM_Gift_Tin_Lid` | The tin's lid | 19.5 × 13.5 × 3.0 | The tin's: place both at the same spot, then lift it |
| gifts (Room.Gift) | `Environment/Gifts/SM_Gift_TomatoPlant` | Tomato plant in a clay pot, 38 cm tall, with three tomatoes | 20.5 × 18.4 × 38.0 | Center of the base |
| gifts (Room.Gift) | `Environment/Gifts/SM_Gift_VendingLabel` | Label B4 off the old vending machine, 6 x 3 cm, in its plastic strip | 6.4 × 0.3 × 3.2 | Center of the back, against the wall |
| gifts (Room.Gift) | `Environment/Gifts/SM_Gift_Wrench` | Lenny's half-inch wrench, 17 cm, worn smooth | 17.4 × 3.0 × 0.9 | Middle of its length, on its side |
| Kai's breakfast tacos | `Characters/Visitors/SM_BreakfastTacos` | Two tacos in foil, 15 cm long | 15.4 × 12.0 × 4.0 | Center of the base |
| Lenny's bad night | `Characters/Visitors/SM_Visitor_Lenny_Slippers` | Lenny's body, the same, but he came out in his slippers. Played straight, never for a laugh. The head goes at X 0, Y 6, Z 148, the right hand is at X -1, Y 33, Z 111 and the left at X 24, Y 10, Z 76 | 56.1 × 52.7 × 153.1 | Between the feet, on the floor |
| posters (#28) | `Environment/Studio/SM_Poster` | Poster, 50 x 70 cm, taped at the corners, one of them peeling. One mesh for all four pictures | 51.4 × 5.0 × 71.4 | Center of the back, against the wall |
| repairs (Parts_Box, #196) | `Growing/SM_PartsBox` | Shallow box of odds and ends, 30 x 20 cm: a motor, knobs, screws and a coil of wire | 30.0 × 20.0 × 7.0 | Center of the base |
| repairs (Parts_Box, #196) | `Growing/SM_Screwdriver` | Screwdriver, 21 cm, lying down | 21.1 × 2.8 × 2.4 | Middle of its handle |
| repairs (SparePart, #196) | `Growing/SM_SparePart` | One useful piece: a small motor on its plate, 7 cm | 7.0 × 4.8 × 3.9 | Center of the base |
| somewhere to sit (#260) | `Environment/Studio/SM_Chair` | Kitchen chair, 41 x 44 x 86 cm. The seat is 45 cm up | 41.0 × 44.0 × 86.2 | Center of the base |
| sticky notes (#285) | `Environment/Papers/SM_StickyNote` | Sticky note, 7.6 cm, its bottom edge curling up | 7.6 × 1.3 × 7.4 | Middle of its top edge, against the wall |
| string lights (#28) | `Environment/Studio/SM_StringLights` | String of ten small lights, 2 m long | 200.1 × 1.6 × 11.6 | Its left end, against the wall |
| the fridge (#168) | `Environment/Studio/SM_Fridge` | Fridge without its doors, 60 x 65 x 170 cm with them. It takes the place of the Fridge cube | 60.0 × 60.0 × 170.0 | Center of the base. The doors hang at the front, 27.5 cm in front of it |
| the fridge (#168) | `Environment/Studio/SM_Fridge_Door` | The fridge's big door, 112 cm tall, with two shelves inside. It sits 7 cm up | 59.6 × 18.4 × 112.0 | Bottom of its hinge edge. It swings when you turn it around Z |
| the fridge (#168) | `Environment/Studio/SM_Fridge_FreezerDoor` | The freezer's door, 50 cm tall. It sits 120 cm up | 59.6 × 9.4 × 50.0 | Bottom of its hinge edge. It swings when you turn it around Z |
| the fuse box (#298) | `Environment/Studio/SM_FuseBox` | Fuse box, 28 x 38 x 9 cm, open, with six breakers in two rows | 28.0 × 9.0 × 38.0 | Center of the back, against the wall |
| the fuse box (#298) | `Environment/Studio/SM_FuseBox_Door` | The fuse box's door | 28.0 × 1.2 × 38.0 | Bottom of its hinge edge: 14 cm to the left of the box's pivot, 9 in front and 19 down |
| the fuse box (#298) | `Environment/Studio/SM_FuseBox_Switch` | One breaker's switch. Up is on: turn it 50 degrees around X to trip it | 1.4 × 2.1 × 1.6 | Its hinge, 6.6 cm in front of the box's pivot |
| the homemade fan box (Exhaust_FanBox) | `Growing/SM_FanBox` | Homemade fan box, 36 cm: a taped carton with a fan in its back and a slot for a pad in its front | 36.8 × 29.9 × 36.1 | Center of the base |
| the homemade fan box (Exhaust_FanBox) | `Growing/SM_FanBox_Blades` | The fan box's blades | 17.8 × 3.1 × 18.8 | Middle of the hub: 14.4 cm behind the box's pivot and 18 up. Spin it around that axis |
| the homemade fan box (FilterPad) | `Growing/SM_FilterPad` | One carbon pad, 32 x 30 x 2 cm. In the fan box it goes 12 cm in front of the pivot and 3 up | 32.0 × 2.2 × 30.0 | Middle of its bottom edge |
| the homemade fan box (FilterPads_3) | `Growing/SM_FilterPads_Pack` | Pack of three pads, 33 x 31 x 7 cm, in plastic | 33.5 × 31.5 × 7.2 | Center of the base, lying flat |
| the hot plate (HotPlate, #168) | `Environment/Studio/SM_HotPlate` | Hot plate with one burner, 32 x 28 x 8 cm. THE HOT PLATE IS FINE. Pans sit 8.4 cm up | 32.0 × 28.0 × 8.4 | Center of the base |
| the hot plate (HotPlate, #168) | `Environment/Studio/SM_HotPlate_Knob` | The hot plate's knob | 4.0 × 1.7 × 4.0 | Middle of its back, 14 cm in front of the hot plate's pivot and 4 up |
| the mirror, for changing your look (#282) | `Environment/Studio/SM_Mirror` | Mirror, 45 x 65 cm, with a crack across one corner | 45.0 × 2.0 × 65.0 | Center of the back, against the wall |
| the radio (#170) | `Environment/Studio/SM_Radio` | Radio, 22 x 8 x 15 cm, with a handle and an antenna | 24.6 × 8.1 × 34.0 | Center of the base |
| the radio (#170) | `Environment/Studio/SM_Radio_Knob` | The radio's knob. It has two, for the station and the volume | 2.8 × 1.2 × 2.8 | Middle of its back. On the radio they go 3.6 cm in front, 4 or 8.5 along X and 4.5 up |
| the window at night (#257) | `Environment/Studio/SM_Blinds` | Blinds, 118 cm wide, hanging down 116 cm, slats half open | 118.0 × 5.0 × 115.6 | Top middle of the window's opening, level with the wall inside the room |
| the window at night (#257) | `Environment/Studio/SM_Blinds_Raised` | The same blinds pulled up | 118.0 × 5.0 × 72.2 | Top middle of the window's opening, level with the wall inside the room |
| when the power is out (#298, #281) | `Environment/Studio/SM_Candle` | Candle on a saucer, 11 cm tall. The flame goes 10.6 cm up | 11.2 × 11.2 × 10.6 | Center of the base |
| when the power is out (#298, #281) | `Environment/Studio/SM_CandleFlame` | A flame, 3 cm tall. Scale Z a little up and down to make it flicker | 1.0 × 1.0 × 3.0 | Its bottom |
| when the power is out (#298, #281) | `Environment/Studio/SM_Lighter` | Lighter, 8 cm tall | 2.4 × 1.3 × 7.8 | Center of the base |

<!-- made by the script: end -->
