# Source art

The raw files that get imported into Unreal: sounds, models, and later textures. Unreal never reads this folder; you import from it into `Content/FeloniousActivity/`, and each subfolder here matches the Content folder it goes to. Sounds, models, pictures and fonts are tracked by Git LFS, while text files such as the motions' CSVs are plain Git. Each asset has a row in [`asset-log.csv`](asset-log.csv), except the icons' vector originals, the fonts' licenses and letter list, the cast's tables and lineup, and the link preview's background.

How assets get made is in the [Generated art and sound plan](https://claude.ai/artifact/1BUEazXGHSdCpEDwD9VEwt). This folder holds **version one** of the [one-room demo](../docs/demo/one-room-demo.md): what the 17 features need to reach the fun check, plus music and background sound for all six versions and [placeholder sounds](#sounds-for-demo-versions-two-to-five) and [models](later-models.md) for versions two to five.

## What's here, and what it cost

Almost everything here was made by scripts in `Tools/`, with no paid service and no AI generator: **$0**. The exceptions are the [fonts](#fonts) and the banner's hand, the free recordings in `Audio/Recorded/` that the browser game's sounds are cut from, and the [cast pictures](Characters/Cast/README.md), made in Blender with MakeHuman. The scripts build each sound from small physical models (a motor rattling a phone on a table, water bubbles, metal and wood that ring when struck, paper that snaps) and each model from simple shapes at its real size. Run a script again and you get the same files.

| Script | Makes | Run it with |
| --- | --- | --- |
| `Tools/make-placeholder-sounds.py` | 49 sounds: 48 kHz, 16-bit mono WAV, all levelled to the same loudness | `python Tools/make-placeholder-sounds.py` |
| `Tools/make-later-sounds.py` | 145 sounds for demo versions two to five, made the same way | `python Tools/make-later-sounds.py` |
| `Tools/make-ambience.py` | 38 background sounds: 16 loops (the room, the building, the street, weather) and 22 one-shots (pipes, footsteps upstairs, a passing patrol car) | `python Tools/make-ambience.py` |
| `Tools/make-music.py` | 16 pieces of music: 4C's record through the wall, the radio, the score and the endings | `python Tools/make-music.py` |
| `Tools/make-graybox-meshes.py` | 37 gray-box models as binary glTF (`.glb`), real size, pivots placed for the game | `python Tools/make-graybox-meshes.py` |
| `Tools/make-street-kit.py` | The gray boxes for [the first street](../docs/world/README.md#the-first-street): 39 kit pieces, their layout table and pictures of it | `python3 Tools/make-street-kit.py`, after `git lfs pull` |
| `Tools/make-demo-plant.py` | 19 [demo models](#demo-models): the plant at each stage, its "something is wrong" looks and the trimmed bud | `python Tools/make-demo-plant.py` |
| `Tools/make-demo-gear.py` | 5 [demo models](#demo-models): the grow lamp, the pocket scale and three zip bags | `python Tools/make-demo-gear.py` |
| `Tools/budkit.py` | The bud shapes the two demo scripts share. It makes no files | You don't run it |
| `Tools/make-later-models.py` | 163 gray-box props for [demo versions two to five](later-models.md), made the same way | `python Tools/make-later-models.py` |
| `Tools/make-visitor-models.py` | 32 gray-box models of [the people at your door](later-models.md#the-people-at-the-door), Doreen's cat and Mr. Pruitt's dog | `python Tools/make-visitor-models.py` |
| `Tools/make-motions.py` | 27 motions as keyframes in CSV files: doors, the phone, the can, the scissors, knocks and visitors, timed to the sounds | `python Tools/make-motions.py` |
| `Tools/make-icons.py` | 20 interface icons: white PNGs to import, their vector originals and a contact sheet | `python Tools/make-icons.py` |

All but the motions need numpy once: `sudo pacman -S python-numpy`. The commands work in fish. The later-sounds, ambience, music, later-models, visitor and demo-gear scripts take part of a name to make only those files, such as `python Tools/make-music.py CalmDay`.

These are **placeholders and gray boxes**, the stand-ins the scope guard asks for until the fun check. The [demo models](#demo-models) are the exception: they have more detail than a gray box, but they aren't final art. Better sounds can come from ElevenLabs with the prompts in [`prompts/version-one-sounds.md`](prompts/version-one-sounds.md), and final models come in versions 5 and 6. The people's have [character sheets and prompts](prompts/characters.md) already, written by `python3 Tools/cast_sheets.py build`. No picture has been made from them.

## Version one's asset list

### Sounds (feature 17, idea #277)

| Feature | Files | Notes |
| --- | --- | --- |
| 11. The phone buzzes | `UI/SW_PhoneBuzz_01` to `_03` | Two buzzes on a wooden table. Three takes that differ only slightly, like a real phone |
| 6. Watering by hand | `Growing/SW_PourWater_Start`, `_Loop`, `_Stop` | Hold to pour: the loop plays while the button is held (seamless, 4 s), the start splash plays on top as it fades in, the drips play as it fades out |
| 8. Harvest and trim | `Growing/SW_Snip_01` to `_04` | Blade slide, stem crunch, metal click |
| 9. The scale | `Products/SW_Scale_Tap_01` to `_03`, `Products/SW_Scale_Beep` | Buds set on the platform; the beep is for tare or a settled reading |
| 9. The bags | `Products/SW_BagSeal_01` to `_03` | Fingers running along a zip seal |
| 12. Regulars at the door | `Environment/Studio/SW_Knock_Lenny_01`, `_02` | "Knock knock. Knock." Lenny's signature knock from the demo script |
| | `Environment/Studio/SW_Knock_Kai_01`, `_02` | Three quick knocks, "like a normal person" |
| | `Environment/Studio/SW_Knock_Nadia_01`, `_02` | Three crisp, evenly spaced knocks: she's exactly on time |
| | `Environment/Studio/SW_Knock_Generic_01`, `_02` | Anyone without a knock of their own |
| 12. Regulars at the door | `Economy/SW_CashTake_01`, `_02` | Taking folded cash through the chain gap |
| 14. The cash jar | `Economy/SW_CashCount_01` to `_03` | Counting 7 to 10 bills, then squaring the stack |

The knocks are one table in the sound script (`KNOCKS`), so a new visitor's knock is one line.

### Sounds for the first ten minutes

[How version one teaches itself](../docs/demo/first-ten-minutes.md) asks for a sound on every first-time action and on every nudge for a player who stalls (its feature 17 row). These are those sounds. The lamp's hum is a loop, so it's with the background sounds below: `Audio/Ambience/SW_Amb_LampHum_Loop`.

| When it plays | Files | Notes |
| --- | --- | --- |
| Beat 3: open the closet | `Environment/Studio/SW_ClosetCreak_Long` | A dry hinge through a full swing, then the door bumping its stop |
| Nudge: the closet stays shut | `Environment/Studio/SW_ClosetCreak_Short` | The door creaking a few centimetres wider on its own |
| Beat 4: fill the pot | `Growing/SW_SoilPour` | Potting mix sliding out of the bag: a rush, clumps landing, the last trickle |
| Nudge: the pot stays empty | `Growing/SW_SoilBagSlump` | The bag sagging on the shelf with a soft thump |
| Beat 5: plant a seed | `Growing/SW_SeedPat_01`, `_02` | A fingertip pressing in the seed, then a lighter second pat |
| Nudge: no seed yet | `Growing/SW_SeedPacketRattle` | The packet sliding on the shelf, the seeds inside shaking |
| Beat 6: water until it drips | `Growing/SW_OverflowDrip` | Water running out of the pot's base, then drops into the puddle, slowing |
| Nudge: never watered | `Growing/SW_CanDrip` | One drop off the can's spout: plink |
| Beat 7: the lamp's height | `Growing/SW_LampChain_Notch_01`, `_02` | Links sliding over the hook and one click per notch. Play one each time the wheel moves the lamp a notch |
| Beat 8: the sprout | `Growing/SW_SproutCrack` | A few tiny cracks and a crumble as two leaves push up |
| S5: the knock | `Environment/Studio/SW_FrontDoor_Rattle_01`, `_02` | The latch chattering in its frame. Play it with the last, hardest hit of a knock |
| S6: the door to the chain | `Environment/Studio/SW_FrontDoor_Open`, `Environment/Studio/SW_DoorChain_Clank` | Open plays on the handle; the clank plays when the chain stops the door |
| Closing the door | `Environment/Studio/SW_FrontDoor_Close` | The slab meeting the frame and the latch catching |
| Nudges: bedtime and quiet stretches | `Characters/Player/SW_Yawn_01`, `_02` | Ash breathing in, then a sigh that falls from "aah" to "mm". The pitch sits in the middle of adult voices, since Ash has no set gender. This is the roughest placeholder here: a voice is the hardest thing to fake from code |

They are levelled like the rest. The quiet, sharp ones (drips, cracks, clicks) are held under the peak ceiling, so they come out a few LUFS softer, which suits them.

### Sounds for demo versions two to five

Version one doesn't use any of these, so don't import them yet. When you build a later version, import its table. They come from `Tools/make-later-sounds.py`: 145 files, and the sounds you'll hear most often have two to four takes, `_01` and up. Takes go together in one MetaSound (`MS_`), as in [Importing into Unreal](#importing-into-unreal). A name ending in `_Loop` repeats without a seam, so tick **Looping** on it.

**Version two: someone is watching**

| When it plays | Files | Notes |
| --- | --- | --- |
| Thirty seconds to hide (#273) | `Environment/Studio/SW_Knock_Police_01`, `_02`, `SW_Knock_PoliceLouder_01`, `_02`, `SW_Knock_PoliceLast_Loop` | Three hard knocks, then five harder ones, then pounding for the last ten seconds. Every file here is equally loud, so turn them up in the game: 1, 1.4 and 1.8 on **Volume Multiplier** is a good start |
| Doreen and Mr. Pruitt knock (#165, #271) | `Environment/Studio/SW_Knock_Doreen_01`, `_02`, `SW_Knock_Pruitt_01`, `_02` | Three polite ones, and two flat ones |
| Doreen has had enough of your fan (#165) | `Environment/Studio/SW_Knock_Wall_01`, `_02` | Through the wall from 4A. Play it at the wall, not the door |
| Somebody comes up (#272) | `Environment/Hallway/SW_StairDoor`, `SW_Hall_Step_01` to `_04` | One file is one footstep: play one each time a foot lands. Version one's hallway can use these too |
| The inspection comes closer (#300) | `Environment/Hallway/SW_Knock_DownHall_01`, `_02`, `Environment/Studio/SW_Pen_Write_01`, `_02` | Another door on your floor, then the inspector's pen |
| Mr. Pruitt's dog (#231, #271) | `Environment/Hallway/SW_Dog_Sniff_01`, `_02`, `SW_Dog_Sneeze` | At the bottom of your door |
| Notes, cards and flyers (#203, #302) | `Environment/Studio/SW_PaperUnderDoor_01`, `_02` | |
| The door (#154, #272) | `Environment/Studio/SW_Peephole_Cover`, `SW_Deadbolt_Lock`, `SW_Deadbolt_Unlock`, `SW_FrontDoor_Forced` | The last one is a break-in |
| Building the floorboard stash (#116) | `Environment/Studio/SW_Floorboard_Pry_01`, `_02`, `SW_Floorboard_Crack`, `SW_Floorboard_Flush` | The crack is for levering too hard, the one Doreen hears |
| Using the stash | `Environment/Studio/SW_Floorboard_Open`, `SW_Stash_PutIn_01`, `_02`, `SW_Floorboard_Close` | |
| Hiding things and the bin (#273, #287) | `Environment/Studio/SW_Mattress_Shift`, `SW_Trash_Drop_01`, `_02` | |
| The window (#257) | `Environment/Studio/SW_Curtain_Close`, `SW_Curtain_Open` | Blackout curtains on a rail |
| A broken pipe (#299) | `Environment/Studio/SW_Pipe_Burst`, `SW_Pipe_Leak_Loop`, `Environment/Hallway/SW_Hall_Whistling`, `SW_Hall_ToolboxDown` | The leak runs until Sal has been. The whistling is Sal on the stairs |
| Fans (#14, #231) | `Growing/SW_Fan_SwitchOn`, `SW_Fan_SwitchOff`, `SW_FilterFan_Loop` | The clip fan's own hum is with the background sounds: `Audio/Ambience/SW_Amb_FanHum_Loop` |

**Version three: people**

| When it plays | Files | Notes |
| --- | --- | --- |
| Counting note by note (#69) | `Economy/SW_CashNote_01` to `_04` | One file is one note |
| Banding a brick (#69) | `Economy/SW_CashBrick_Square`, `SW_CashBrick_Band_01`, `_02`, `SW_CashBrick_Set_01`, `_02`, `SW_CashBrick_Open` | Tap the stack square, snap the band on, put it down. Open is for spending one |
| A fake bill (#179) | `Economy/SW_CashNote_ToTheLight` | |
| Voicemails (#297) | `UI/SW_Voicemail_Beep` | Just before the message |
| The notebook and the calendar (#228, #303) | `Environment/Studio/SW_Notebook_Page_01`, `_02`, `SW_Calendar_CrossOff` | Writing in the notebook uses the pen from version two |
| A customer in trouble (#204) | `Environment/Studio/SW_Glass_SetDown` | A glass of water |

**Version four: more to make**

| When it plays | Files | Notes |
| --- | --- | --- |
| Cleaning the scissors | `Growing/SW_Scissors_Wipe_01` to `_03`, `SW_Scissors_Clean` | The two snips at the end say they're clean |
| Calibrating the scale | `Products/SW_Scale_WeightDown`, `SW_Scale_Calibrated` | The weight on the pan, then two rising beeps |
| Smell-proof bags (#266) | `Products/SW_Mylar_Open`, `SW_Mylar_Seal_01`, `_02` | |
| Drying and curing (#17) | `Growing/SW_Branch_Hang`, `SW_DryingClip_01`, `_02`, `SW_Stem_Snap_01`, `_02`, `Products/SW_CureJar_Open`, `SW_CureJar_Close` | A stem that snaps is dry |
| The grow tent (#276) | `Growing/SW_Tent_ZipOpen`, `SW_Tent_ZipClose` | |
| The outlet timer (#259) | `Growing/SW_Timer_Set`, `SW_Timer_Click`, `SW_Timer_Run_Loop` | The click is the lamp switching by itself. Keep the ticking quiet: it's for standing next to |
| The pH kit (#290) | `Growing/SW_PhKit_Drops`, `SW_PhKit_Shake` | |
| Pests and mold (#15) | `Growing/SW_Gnats_Loop`, `SW_LeafSpray_01` to `_03`, `SW_LeafWipe_01`, `_02`, `SW_StickyTrap_Peel`, `SW_Closet_Scrub` | |
| The Plumber collects (#266) | `Environment/Studio/SW_Knock_Plumber_01`, `_02` | One knock |
| A delivery (#294) | `Environment/Studio/SW_Box_Down`, `SW_Box_Open` | |

**Version five: the room comes alive**

| When it plays | Files | Notes |
| --- | --- | --- |
| Repairs at the table | `Growing/SW_Repair_Rummage`, `SW_Repair_PryOpen`, `SW_Repair_Screw_01` to `_03`, `SW_Repair_SnapShut` | |
| Gear wearing out | `Growing/SW_Fan_Rattle_Loop`, `SW_Fan_Dead`, `SW_FilterFan_Straining_Loop`, `SW_Timer_Catch` | The signs before each one quits. Play the loops instead of the healthy ones |
| Foil on the window | `Growing/SW_Foil_Unroll`, `SW_Foil_Press_01`, `_02` | |
| The fan box | `Growing/SW_FanBox_Push`, `SW_FanBox_Bang`, `SW_FanBox_Tape`, `SW_FanBox_NewPad`, `SW_FanBox_Loop` | The bang is for pushing too hard, the one the whole floor hears |
| Switches, blinds and drawers (#262, #279) | `Environment/Studio/SW_LightSwitch_On`, `_Off`, `SW_Blinds_Open`, `_Close`, `SW_Fridge_Open`, `_Close`, `SW_Drawer_Open`, `_Close` | |
| The hot plate (#168) | `Environment/Studio/SW_HotPlate_Knob`, `SW_Noodles_Loop`, `SW_Noodles_Burn`, `SW_SmokeAlarm_Loop` | |
| A power outage (#281, #284, #298) | `Environment/Studio/SW_Power_Out`, `SW_Power_Back`, `SW_Flashlight_On`, `_Off`, `SW_Lighter_01` to `_03`, `SW_Candle_Out` | |
| Footsteps by floor (#283) | `Environment/Hallway/SW_Steps_StairsBelow`, `SW_Steps_StairsLeaving` | |
| Mom calls (#164) | `UI/SW_PhoneRing`, `SW_PhoneHangUp` | One file is one ring: play it up to six times |
| The radio, posters and sticky notes (#28, #170, #285) | `Environment/Studio/SW_Radio_Dial`, `SW_Poster_Up`, `SW_StickyNote_Peel` | |

The sounds that tell the player something, such as the knocks, the paper and the smoke alarm, have their words in [`DT_SoundCaptions`](../Data/UI/DT_SoundCaptions.csv) already. The data check makes sure each one's file is here.

**Still to make:** pre-rolls (a paper pulled from the pack, rolling one, one coming apart) and sample packs (filling one, handing it over). Both are in the simulation, switched off until their demo versions, but have no sounds yet. Dulling a new stash until it looks old. A knock for Emmett the delivery driver, who uses `MS_Knock_Generic` until then. Voices wait for real voices: Mom, voicemails, the radio host and Doreen's cat.

### Music and background sound

In `Audio/Ambience/`, `Audio/Spots/` and `Audio/Music/`. All of them import into `Content/FeloniousActivity/Audio/`. What plays when, how to hear a whole day of it without Unreal, and how to build version one's part are in [the audio direction](../docs/audio/README.md). Better takes can come later from the [music and ambience prompts](prompts/music-and-ambience.md).

### Demo models

Version one's plant, trimmed bud, grow lamp, pocket scale and zip bags. They have more detail than the gray boxes they replaced. `Tools/make-demo-plant.py` and `Tools/make-demo-gear.py` make them from code, with no AI service and no downloads. The ones that replaced a gray box keep its file name and pivot, so they go in the same places.

**They aren't in Unreal yet, and you have nothing to do now.** Import each one when you build the feature that uses it. If you imported an older version of one, right-click it in the Content Drawer at that point and choose **Reimport**.

| Feature | Model | Size (cm) | Pivot | Slots that matter |
| --- | --- | --- | --- | --- |
| 4. One plant | `Growing/SM_Plant_Seedling`, `_Vegetative`, `_Flowering`, `_Ripe` | 7, 33, 51 and 60 tall | Base of the stem | `Graybox_Leaf`, for leaf color (feature 5). The names match the plant simulation's stages |
| 5. Plant health | 12 look files: each name above with `_Thirsty`, `_Hungry` or `_Burnt` added, such as `Growing/SM_Plant_Vegetative_Thirsty` | As the healthy ones, but thirsty ones are lower: about 6, 30, 47 and 54 | Base of the stem | `Graybox_Leaf`. Hungry ones also have `Graybox_Leaf_Yellow` and `_Pale`. Burnt ones have `_Yellow` and `_Burnt` |
| 4. One plant | `Growing/SM_Plant_Overripe`, `Growing/SM_Plant_Dead` | 60 and about 39 tall | Base of the stem | Overripe: `Graybox_Leaf`, `_Yellow`, `_Pale` and `_Burnt`. Dead has no `Graybox_Leaf`, only `Graybox_Leaf_Dead` |
| 8. Harvest and trim | `Growing/SM_Bud` | 4.5 long, 2.4 wide | Bottom of the bud | |
| 7. The lamp | `Growing/SM_GrowLamp_GC75` | 32 × 22 × 6.55 | Top center, where it hangs: the eye in the middle of its top | `Graybox_Emitter`, the whole lit face, for a glowing material |
| 9. The scale | `Products/SM_Scale_Pocket` | 12.5 × 7 × 2.3 | Center of the base | `Graybox_Screen`, the display, with 0 to 1 UVs. Set buds on the platform at **2.3 cm** up |
| 9. The bags | `Products/SM_Baggie_Empty`, `_Part`, `_Filled` | 7.5 × 10, and 0.2, 1.3 and 1.6 thick | Center of the base | `Graybox_Label` on `_Part` and `_Filled`, for the product's name (feature 10): 5 × 3.2 cm, with 0 to 1 UVs. It lies on the film and follows its shape: about **0.1 cm** up on `_Part`, near the zip, and from **1.4 to 1.6 cm** up on `_Filled`. The clear film is `Demo_BagFilm` |

Every slot name the old gray boxes had is still there, even the ones that start with `Graybox_`, except one: the bags' clear film is now `Demo_BagFilm`, because it is clearer than the `Graybox_BagPlastic` of the box of bags. The other slots are extra colors, and you don't have to change them.

### Gray-box models

Version one's. The props for versions two to five and the people at the door have [their own page](later-models.md).

| Feature | Model | Size (cm) | Pivot | Slots that change in play |
| --- | --- | --- | --- | --- |
| 1. The studio | `Environment/Studio/SM_FrontDoor` | 100 × 5 × 215 | Bottom of the hinge edge: turn it around Z to swing it | |
| 1. The studio | `Environment/Studio/SM_DoorChain` | 20 long | The plate on the door frame | |
| 3. Time passes | `Environment/Studio/SM_WallClock` | 30 wide, 4 deep | Center of the back, against the wall | `Graybox_ClockFace` (0 to 1 UVs, for a face texture) |
| 3. Time passes | `…/SM_WallClock_HourHand`, `…/SM_WallClock_MinuteHand` | 8 and 12 long | The clock's center: place both at the clock's pivot, then turn them around the axis out of the face, 30° an hour and 6° a minute | |
| 4. One plant | `Growing/SM_Pot_Fabric11L` | 28 wide, 22 tall | Center of the base | `Graybox_Soil`, which can darken when watered (feature 6). The soil's top is **19 cm** up: attach the plant there |
| 6. Watering | `Growing/SM_WateringCan_4L` | 22 × 14 × 18 body, 47 long with the spout | Center of the base | Water leaves the spout 34 cm in front of the pivot and 24 cm up |
| 7. The lamp | `Growing/SM_LampHanger` | 100 long | The top: scale it on Z to set the lamp's height | |
| 8. Harvest and trim | `Growing/SM_TrimTray`, `Growing/SM_TrimScissors` | 40 × 30 × 3, 18 long | Center of the base; the scissors' screw | |
| 11. The phone | `UI/SM_Phone` | 7.2 × 15 × 0.8 | Center of the back | `Graybox_Screen` with 0 to 1 UVs, for the phone widget |
| 12 and 14. Cash | `Economy/SM_Cash_Bill`, `Economy/SM_Cash_Fold` | 15.6 × 6.6, 7.8 × 6.6 | Center of the base | |
| 14. The cash jar | `Economy/SM_CashJar`, `Economy/SM_CashJar_Fill` | 9.5 wide, 15.6 tall | Center of the base. Put the fill at the jar's pivot and scale it on Z from 0 (empty) to 1 (full) | `Graybox_Glass` |

And the small props [the first ten minutes](../docs/demo/first-ten-minutes.md) need. Every one has its row in the [studio layout](../docs/level/studio-layout.md#placement-table):

| Feature | Model | Size (cm) | Pivot | Slots that change in play |
| --- | --- | --- | --- | --- |
| 1. The studio | `Environment/Studio/SM_LightSwitch`, `Environment/Studio/SM_Outlet` | 7 × 11.5 | Center of the back, against the wall | |
| 3. Time passes | `Environment/Studio/SM_CeilingBulb` | 9 wide, 17 long | The top, against the ceiling | `Graybox_Emitter`, the bulb, for a glowing material |
| 4. One plant | `Growing/SM_Pot_Fabric11L_Empty` | 28 wide, 22 tall | Center of the base | The pot before the soil goes in. Swap it for `SM_Pot_Fabric11L` when it's filled |
| 4. One plant | `Growing/SM_SoilBag_50L`, `Growing/SM_SeedPacket`, `Growing/SM_StarterKitBox` | 46 × 68 × 22, 9 × 14, 40 × 30 × 30 | Center of the base | `Graybox_Label`, for the words on them |
| 6. Watering | `Environment/Studio/SM_Tap` | 41 tall | Center of the base | Water leaves the spout 20 cm in front of the pivot and 31 cm up. The can fits under it |
| 6. Watering | `Growing/SM_WaterStream`, `Growing/SM_Puddle` | 100 long, 40 across | The top of the stream; the middle of the puddle | Scale the stream on Z to reach what it lands on, and the puddle on X and Y as it spreads |
| 7. The lamp | `Environment/Studio/SM_LampPlug` | 29.5 from outlet to floor | The outlet's pivot: place both at the same spot | |
| 8. Harvest and trim | `Growing/SM_TrimPile` | 13 wide, 2.5 tall | Center of the base | Scale it up as you trim |
| 9. The scale and bags | `Products/SM_StashJar`, `Products/SM_StashJar_Fill` | 7 wide, 8.5 tall | Center of the base. The fill works like the cash jar's | `Graybox_Label`, the tape on the lid |
| 9. The scale and bags | `Products/SM_BaggieBox` | 12 × 9 × 5 | Center of the base | `Graybox_Label` |
| 15. Rent | `Environment/Studio/SM_Note_Welcome` | 15 × 20 | Center of the back, against the fridge | `Graybox_Paper` with 0 to 1 UVs, for Mr. Pruitt's words |

And [the hallway](../docs/level/studio-layout.md#the-hallway) outside the door, which you only ever see from inside. It's in its own folder, `Environment/Hallway/`, and imports into `Content/FeloniousActivity/Environment/Hallway`. The other doors out there are more copies of `SM_FrontDoor`:

| Feature | Model | Size (cm) | Pivot | Slots that change in play |
| --- | --- | --- | --- | --- |
| 12. Regulars at the door | `Environment/Hallway/SM_HallTube` | 124 × 14 × 4.8 | Top center, against the ceiling | `Graybox_Emitter`, the tube, for a glowing material |
| 12. Regulars at the door | `Environment/Hallway/SM_Doormat` | 80 × 55 × 1.4 | Center of the base | `Graybox_Fabric`, whose top has 0 to 1 UVs for a word on the mat |
| 12. Regulars at the door | `Environment/Hallway/SM_DoorCasing` | 116 × 223, 7 deep | The door's: place it at the same spot and turn as the door it frames | |
| Version 2: the peephole | `Environment/Hallway/SM_DoorNumber` | 14 × 9 plate over a peephole | The door's, as above | `Graybox_Label` for 4A or 4D, with 0 to 1 UVs. `Graybox_Emitter`, the peephole's glass, which goes dark when someone is looking |

Some models changed on 22 December 2026. If you imported one before that, right-click it in the Content Drawer and choose **Reimport**:

- `SM_FrontDoor`: the door chain's track moved to the room side.
- `SM_TrimPile` and `SM_StashJar_Fill`: their greens are darker, because the old ones [turned white under the grow lamp](../docs/look/visual-style.md#the-plant).

Gray-box surfaces have UVs in meters (screens and labels aside), so a grid texture shows true scale. Props that share a slot name share one material in Unreal, which is the "one master material" idea from the plan.

### Motions

A motion is a small table: a time, and how far along the move is at that moment. Unreal imports each one as a curve, and a Timeline plays it on a door, a phone or a visitor. All 27 are named `Curve_…` and sit in the same folders as the things they move. [Movement and animation](../docs/animation/README.md) lists them by build week, with what each one is for.

`Growing/SM_TrimScissors_Half_A` and `Growing/SM_TrimScissors_Half_B` are the trimming scissors in two pieces, so `Curve_Scissors_Snip` can open and shut them.

### Interface icons

Twenty icons for version one's screens, in `UI/Icons/`: the phone's two apps, arrows, marks, dots and rings, the scale's grab sizes and the mouse buttons. What each is for and how to import them is in [The icons](../docs/ui/icons.md). The originals in `UI/Icons/Vector/` stay out of Unreal.

### Fonts

In `UI/Fonts/`: Inter (interface), JetBrains Mono (the landlord and the scale) and Caveat Brush (Ash's handwriting). These three, the logo's four below and the hand in `Marketing/GitHub/hand.json` (MakeHuman's, free under CC0, for the banner on the GitHub page) were made by somebody else, as were the CC0 recordings in `Audio/Recorded/`. The fonts are all under the SIL Open Font License, which allows using them in a game that's sold, as long as the license goes along: `Tools/package-game.sh` puts these three `…-License.txt` files in every build. Which goes where, and where each came from, is in [the style guide](../docs/look/visual-style.md#fonts). How to import them is in [the shared pieces](../docs/guides/demo-screens/shared-pieces.md#optional-the-games-own-fonts).

`Marketing/Fonts/` holds Archivo, the font of [the logo](../docs/marketing/logo-and-capsules.md), the blinds. In `Marketing/Fonts/not-chosen/` are three more, one for each [logo idea that wasn't chosen](../docs/marketing/store-art/not-chosen/README.md), kept so those can be drawn again. All four have the same license, and they stay out of Unreal and out of the builds: the logo is a drawing.

### Built in Unreal instead

- **The room**: floor, walls, ceiling, closet, window opening, mattress, counter, fridge and table. Plain boxes are quick to place in Unreal and are the exercise in week 3 of the learning guide. The door model above fits that guide's 100 × 215 cm opening.
- **The plant's growth between stages**: the Blueprint swaps the stage model and scales it with the simulation's size.
- **Words**: the product name on the bag label, the phone's texts and the clock's numbers are typed in Unreal, never baked into a picture.

## Importing into Unreal

Do this when the feature that uses an asset is being built, not all at once.

**Sounds**

1. In the Content Drawer, open the matching folder, such as `Content/FeloniousActivity/Growing/`.
2. Drag the WAV files from your file manager into it. Each becomes a Sound Wave with the same name.
3. Open `SW_PourWater_Loop` and tick **Looping**.
4. For sounds with takes (`_01`, `_02`…), make a MetaSound so repeats don't grate: right-click → **Audio → MetaSound Source**, name it like `MS_Snip`, add a **Random Get (WaveAsset:Array)** node holding the takes, and feed it into a **Wave Player (Mono)** that goes to the output.

To check: click a sound's play button in the Content Drawer. Each one should be clean at the start and end with no click, and all of them about equally loud.

**Models**

1. Drag the `.glb` file into the matching Content folder and keep the import dialog's defaults. The materials come in with it.
2. Open the mesh. The viewport's **Approx Size** should match the size in the tables above. If it's 100 times too small or big, tell Claude.
3. For anything you pick up or bump into, add collision in the mesh editor: **Collision → Add Box Simplified Collision**.
4. A model's front should face Unreal's **+Y**, the green arrow. The [studio layout](../docs/level/studio-layout.md#placement-table)'s numbers already allow for that. Nobody has checked it in Unreal yet, so [check it with the first two models](../docs/level/studio-blockout.md#session-13-door-window-closet-and-furniture) before placing the rest. Outside that table, turn a model whichever way looks right: sizes and pivots are what matter.

To check: drag the model into `L_Studio` next to a placed **Player Start** and see that it sits on the floor (or hangs from its top, for the lamp and its cord) at a believable size.

**Motions**

1. Drag the `Curve_….csv` file into the matching Content folder.
2. Next to **Import As**, choose **Float Curve**, then **Apply**. The files have no heading line on purpose: Unreal would read it as a keyframe.

To check: double-click it. The graph should have the same shape as in [the picture](../docs/animation/motions.svg). What to do with it is in [Movement and animation](../docs/animation/README.md#put-a-motion-on-a-door-step-by-step).

**The plant's droop (for feature 5).** Every leaf slot on the plant stores a droop weight in its vertex color's alpha: 0 where a leaf meets the stem, rising toward the tip, and less on small leaves. In the plant's leaf material, multiply **Vertex Color**'s A pin by itself, multiply that by two Scalar Parameters, `Droop` and `MaxDroopCm` (15), and plug it into the Z of **World Position Offset** as a negative number. Then `Droop` from 0 to 1 takes the leaves from perky to wilted, and the simulation's stress can drive it. The weights are capped, so that a full droop never pushes a leaf into the soil or the pot's rim. If the leaves don't move, reimport the plant with **Vertex Color Import Option** set to **Replace**. The vertex color's red goes from 0 to 1 along every leaf, whatever its size, for burnt tips. These colors are stored as bytes, to keep the files small. [Week 7](../docs/guides/build-weeks/weeks-05-09.md#week-7-plant-health-you-can-see) puts both to use.

**Show a problem one way, not both,** or the effect doubles.

- **Turn knobs on a healthy file.** Week 7's `Droop`, `TipBurn` and `Yellowing` change its leaves while you play.
- **Or swap in a look file**, such as `SM_Plant_Vegetative_Thirsty`. Its droop, pale leaves or burnt tips are already built in, so leave those knobs at 0.

**Scale a look file by the same number as the healthy file of its stage,** not by its own height, or a drooping plant gets stretched back up. `SM_Plant_Dead` goes with Flowering and `SM_Plant_Overripe` with Ripe.

## Made, and waiting outside this repository

These were made with paid AI tools on 24 December 2026 for the PC game. They stay out of this public repository, in the project's private files. Nothing here has been tried in Unreal yet.

| What | How much | Where it goes |
| --- | --- | --- |
| Voice lines at the door | 178 WAVs: Lenny 35, Kai 36, Nadia 30, Dusty 67, Val 10 | `LocalAudio/Voice/<Speaker>/` in the project folder ([how they play](../docs/guides/debug-room.md)). 15 of Dusty's lines say a price, so they stay text |
| Room sounds | 128 WAVs, named like the files in `Audio/` | Over the placeholder of the same name |
| Music | 8 takes: 3 full songs and 5 loops | Not picked yet |
| Surfaces | 14 that tile, each with color, normal and roughness | One material each. **sRGB** off on the `_R` files, and `_N` set to Normalmap |
| Props | 7: fridge, hot plate, mattress, radio, soil bag, scissors, watering can | Over the gray box of the same name |
| Contact pictures | Lenny, Kai, Nadia, Val, Pruitt and Dusty | The phone |
| Reference stills | 8 of the room | Nowhere: they show [the target look](../docs/look/visual-style.md#target-look-for-the-pc-demo) |

When one goes into the game, it gets a row in the asset log below.

## The asset log and Steam

[`asset-log.csv`](asset-log.csv) has one row per file: what made it, the prompt or recipe, the date, the plan it was made on and an ID. The scripts keep their own rows up to date, and any file from ElevenLabs or Meshy gets a row by hand. It proves each generated file came from a paid month, and it's where the Steam content survey's AI disclosure gets written from at stage 4.

The files here were made for this project, or are fonts, recordings and a body model whose licenses let anybody share them, so committing them to a public repository gives away nothing that isn't already public. The plan's rule still stands for paid generators: **switch the repository to private before the first ElevenLabs or Meshy file is committed.**
