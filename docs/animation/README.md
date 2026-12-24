# Movement and animation

Everything that has to move in version one of the [one-room demo](../demo/one-room-demo.md), the build week that needs it, whether it has to be there, and how you get it for free.

**Status:** 27 motions are made and waiting in `SourceArt/`, timed to the sounds they go with. Nobody has tried them in Unreal yet. The steps below were written ahead of the editor, like the [build weeks](../guides/build-weeks/README.md).

- [The short version](#the-short-version)
- [Every motion version one needs](#every-motion-version-one-needs)
- [Put a motion on a door, step by step](#put-a-motion-on-a-door-step-by-step)
- [The other motions](#the-other-motions)
- [Four rules](#four-rules)
- [Free animation, and what its license allows](#free-animation-and-what-its-license-allows)
- [Tools, and whether they run on CachyOS](#tools-and-whether-they-run-on-cachyos)
- [After version one](#after-version-one)
- [Change a motion, or make a new one](#change-a-motion-or-make-a-new-one)

## The short version

- **Version one needs no character animation at all.** There are [no hands on screen until version 5](../demo/one-room-demo.md#later-versions), so "your hands" are the thing you're holding: the can tips, the scissors shut, the bag moves to the gap. A customer is a gray capsule with a box for a head, seen through a gap of 9.6 cm.
- **So every motion is one number changing over time.** A door's angle, a can's tilt, a head's turn. That is a small file of keyframes, and Claude makes it from code. You drag it into Unreal and pick it in a [Timeline](../guides/unreal-words.md).
- **It costs $0, and there's nothing to download.** No bought packs, no accounts and no AI generator.
- **The simple version always works first.** Each week's own steps already say how to make a thing move with a plain Timeline. Finish the week that way, tick its **Done when**, then swap the motion in. It takes a few minutes each.

![A graph of each of the 27 motions, with an orange line on every moment that has to land on its sound](motions.svg)

## Every motion version one needs

**Must** means a player would miss something without it. That includes players who can't hear: the phone's rattle and the knock on the door have to be seen too. **Nice** means the game works without it, and it feels better with it.

**1 is** says how far the thing goes when the motion's value is 1. Type that number into the Blueprint. If a movement looks too big or too small, change that number and leave the file alone.

### Doors (week 2)

| What moves | Need | Motion | 1 is | If you're short of time |
| --- | --- | --- | --- | --- |
| The front door opens and its chain stops it | Must | `Curve_FrontDoor_ToChain` | 8.4 degrees | Week 2's plain 0.4 second swing |
| The chain follows the door | Must | The door's own angle, times 4.7 | | None. It's one extra node, and without it the door opens past a chain that doesn't move |
| The front door shuts | Must | `Curve_FrontDoor_Shut` | Shut | Week 2's plain swing |
| The closet door opens and shuts | Must | `Curve_ClosetDoor_Swing` | Where it's going | Week 2's plain swing |
| The closet creaks wider by itself ([a nudge](../demo/first-ten-minutes.md#nudges-for-a-player-who-stalls)) | Must | `Curve_ClosetDoor_Creak` | 3 degrees more, about 5 cm at the handle | A 0.5 second Timeline from 0 to 1 |

### Picking up, planting and watering (weeks 3 to 8)

| What moves | Week | Need | Motion | 1 is | If you're short of time |
| --- | --- | --- | --- | --- | --- |
| Anything you pick up travels to your hand, and from it to where you put it down | 3 | Nice | `Curve_Item_ToHand` | In your hand | It jumps there, as it does now |
| The clock's hands and the sun | 4 | Must | None. The game clock turns them, as week 4 says | | |
| The soil bag tips over the pot | 5 and 6 | Nice | `Curve_SoilBag_Pour` | 60 degrees of tip | Swap the empty pot for the full one and play the sound |
| The pot fills | 5 and 6 | Must | None. Swap the pot's mesh 0.9 seconds into the pour | | |
| The seed is pressed in and patted over | 5 and 6 | Nice | `Curve_Seed_Pat` | 3 cm down | The sound on its own |
| The sprout cracks up through the soil | 5 and 6 | Nice | `Curve_Sprout_PushUp` | The size the plant says it is | It appears, with the sound |
| The plant grows | 5 and 6 | Must | None. Its height comes from the plant's numbers | | |
| The soil bag slumps (a nudge) | 5 and 6 | Must | `Curve_SoilBag_Slump` | 6 degrees of lean | A 0.2 second Timeline from 0 to 1 |
| The seed packet rattles along the shelf (a nudge) | 5 and 6 | Must | `Curve_SeedPacket_Rattle` | 10 degrees of turn and 2 cm of slide | The same |
| The plant droops when it's unhappy | 7 | Must | None. `Droop` in the leaf's material, as week 7 says | | |
| The can tips to pour, and back | 8 | Must | `Curve_WateringCan_Tilt` | 45 degrees of tip | A 0.2 second Timeline, played forward and then in reverse |
| The water runs, and the puddle spreads | 8 | Must | None. Scale `SM_WaterStream` on Z and `SM_Puddle` on X and Y | | |
| A drop falls from the can's spout (a nudge) | 8 | Must | `Curve_Drip_Fall` | Where the drop lands | A 0.45 second Timeline from 0 to 1 |

### The lamp, trimming and weighing (weeks 9 to 12)

| What moves | Week | Need | Motion | 1 is | If you're short of time |
| --- | --- | --- | --- | --- | --- |
| The lamp moves a notch and bounces on its chain | 9 | Nice | `Curve_Lamp_Notch` | The new height | It jumps, as week 9 has it |
| The lamp swings to a stop, and its light with it | 9 | Nice | `Curve_Lamp_Sway` | 1.5 degrees | Leave it out |
| The scissors shut and spring open | 10 | Must | `Curve_Scissors_Snip` | Shut | Tip the whole pair of scissors 10 degrees and back |
| The pile of cut leaves grows | 10 | Must | None. Scale `SM_TrimPile` with the share you've trimmed | | |
| The view moves to the scale | 11 and 12 | Must | None. **Set View Target with Blend**, as week 11 says | | A cut, which is also what **Camera movement: Reduced** does |
| A bud drops onto the pan | 11 and 12 | Nice | `Curve_Bud_Drop` | On the pan | It appears there, with the tap |
| The scale's number hunts, then settles | 11 and 12 | Nice | `Curve_Scale_Settle` | The new reading | Show the new number at once |
| The bag fills and seals | 11 and 12 | Must | None. Swap `SM_Baggie_Empty` for `SM_Baggie_Filled` when F has been held long enough | | |

### The phone and the door (weeks 14 to 17)

| What moves | Week | Need | Motion | 1 is | If you're short of time |
| --- | --- | --- | --- | --- | --- |
| The phone rattles on the table, twice | 14 | Must | `Curve_Phone_Buzz` | 3 degrees of turn | Week 14's plain wiggle |
| The front door shakes when somebody knocks | 15 and 16 | Must | `Curve_FrontDoor_Knock_Lenny`, `Curve_FrontDoor_Knock_Kai`, `Curve_FrontDoor_Knock_Nadia` and `Curve_FrontDoor_Knock_Generic` | 0.8 degrees into the room | Week 15's three plain shakes. You lose telling people apart by eye |
| The customer walks in, and away | 15 and 16 | Must | None. **VInterp To Constant** between two spots at `WalkCmPerSec`, on the server | | |
| They bob as they walk | 15 and 16 | Nice | `Curve_Visitor_Step`, on a loop | 3 cm up | They slide. You mostly hear them |
| They look around while they wait | 15 and 16 | Nice | `Curve_Visitor_Idle`, on a loop | 12 degrees of head turn | They stand still |
| They say yes | 15 to 17 | Nice | `Curve_Visitor_Nod` | 14 degrees, chin down | The caption says it |
| They say no | 15 to 17 | Nice | `Curve_Visitor_HeadShake` | 20 degrees of head turn | The caption says it |
| Cash comes through the gap, and the bag goes back | 15 and 16 | Must | `Curve_HandOver_Reach` | At `Spot_Handover` | A 0.4 second Timeline, forward and then in reverse |

Leaning on the wall, sitting on the floor and checking a watch are [in the plan](../demo/people-at-the-door.md#version-two-when-its-worth-learning-statetree) for each regular, but the door is shut while they do it. Nobody sees them until the peephole arrives in version 2.

### Money, sleep and the rest (weeks 18 to 24)

Nothing new to make. The jar's `Fill` slides to its new height with **FInterp To**, a bill falling into it can borrow `Curve_Bud_Drop`, sleep is Unreal's own **Start Camera Fade**, and the light on the mattress is a light getting brighter. The numbers on the day's summary don't move in version one.

## Put a motion on a door, step by step

The front door from [week 2](../guides/build-weeks/weeks-01-04.md#week-2-the-studio-and-its-closet) is the best one to learn on, because its Timeline is already there. Do this after week 2 works. Commit first, so you can always go back.

### 1. Bring the motions in

1. Open the **Content Drawer** (Ctrl+Space) and go to `Content/FeloniousActivity/Environment/Studio`. Click **Dock in Layout** at its top right, so it stays open when you click on another window.
2. In your file manager, open the project's folder, then `SourceArt/Environment/Studio`.
3. Drag `Curve_FrontDoor_ToChain.csv` into that folder in Unreal. If nothing happens, click **Import** at the top of the Content Browser and pick the file there.
4. A small window asks what the file is. Next to **Import As**, choose **Float Curve**. Then click **Apply**.
   - It starts on **DataTable**, which is the usual choice for the project's other CSV files. That's the wrong one here.
5. Do the same with `Curve_FrontDoor_Shut.csv` and `Curve_ClosetDoor_Swing.csv`.
6. Double-click `Curve_FrontDoor_ToChain`. A graph opens. It should have the same shape as in [the picture](motions.svg): up to 1, a dip, a smaller dip, and flat. If it's empty or a straight line, see [when it doesn't work](#when-it-doesnt-work).
7. **File → Save All**.

### 2. Give them to the door's Timeline

1. Open `BP_FrontDoor` and double-click the Timeline in `UpdateSwing`. It opens in its own tab.
2. In the Timeline's toolbar, click the button that adds a track (**+ Track**), and choose the **float** one. Type its name, `ToChain`, and press Enter.
3. The new track has an **External Curve** box beside its name. Click it and pick `Curve_FrontDoor_ToChain` from the list. The line in the track takes the curve's shape.
4. The same twice more: a float track `Shut` with `Curve_FrontDoor_Shut`, and a float track `Swing` with `Curve_ClosetDoor_Swing`.
5. Set **Length** to `1.5`. Leave **AutoPlay**, **Loop** and **Replicated** off.
6. Leave week 2's old track where it is for now. Go back to the Event Graph. The Timeline has three new numbers coming out of it: `ToChain`, `Shut` and `Swing`.

### 3. Pick the right one

The closet's door is a child of this Blueprint without a chain, so the door picks its motion the way it picks its angle.

1. Add a **Select Float**. **A** is `ToChain`, **B** is `Shut` and **Pick A** is **bOpen**.
2. Add a second **Select Float**. **A** is the first one's answer, **B** is `Swing` and **Pick A** is **bChained**.
3. Plug the second one's answer into **Alpha** on the **Lerp** you already have. That takes the place of the wire from week 2's old track. Nothing else about the swing changes.
4. Double-click the Timeline again, right-click the old track's name and delete it. Nothing uses it now.
5. **The chain.** After the **Set Relative Rotation** on `Door`, add another one for `Chain`. Its **Make Rotator** gets **Z (Yaw)** = 180 − 4.7 × the angle the **Lerp** just gave you. The chain now turns with the door. Its last link sinks into the door's edge when it's open, which is fine for a gray box.
6. Compile and save.

**What you should see:** press E at the front door. It jerks open, stops dead at the chain, bounces back twice and rests, and the chain turns with it. E again and it's pushed shut. The closet door swings slower, and gives a small bump at the end.

**If the closet feels slow** once you've opened it a hundred times, find the Timeline under **Components** in **My Blueprint**, drag it into the graph, and call **Set Play Rate** with `1.5` before you play it. Keep the slow one for the first time.

**Done when:**

- [ ] Both doors move and stop as described, and neither goes through its frame
- [ ] Pressing E in the middle of a swing turns the door around from where it is, without a jump
- [ ] **Two players:** both windows see the same swing, whichever window pressed E

**Commit:** `feature: the doors have weight, and the front door bounces on its chain`

### When it doesn't work

| You see | Try |
| --- | --- |
| The import window asks for a row type | **Import As** is still on **DataTable**. Choose **Float Curve** |
| The track has no **External Curve** box, or the curve isn't in its list | There's a second way. Click the curve once in the Content Browser, so it's highlighted. Then, in the Timeline's toolbar, use the button or menu line that adds the *selected* curve as a track. It's grey unless a curve is highlighted. Rename the track it makes |
| The curve is one point, or a flat line | Delete the asset and import it again. Open the CSV in VS Code: the first line should be `0,0`, with no words above it |
| The door stops short of where it should | The Timeline's **Length** is shorter than the motion. Use the length in [the picture](motions.svg) or longer |
| The very last bit is missing | In the Timeline's toolbar, tick the box that uses the last keyframe |
| The chain turns the wrong way | Use 180 + 4.7 × the angle. Tell Claude, so this page can be fixed |

## The other motions

They're all made the same way: import the CSV as a **Float Curve**, add it to a Timeline as an external curve, set the **Length**, and multiply what comes out by the **1 is** number. What changes is how you play it. If you ask Claude to build one of these, name this page and the motion.

**One that goes both ways** (the can, picking up, reaching through the gap). When it starts, use the Timeline's **Play** pin. When it stops, use **Reverse**. It turns around from wherever it is, so letting go early looks right. One trap: a Timeline's **Finished** pin fires at *both* ends, so also when a **Reverse** gets back to the start. The [hand-over](#the-hand-over) shows what to do about it.

- **The can:** ask Claude for a RepNotify Boolean `bPouring` on the can, which the server turns on and off. Its OnRep plays or reverses the Timeline on every PC. The [water looks](../level/room-effects.md#water-stream-drip-and-puddle) need to know the same thing, so use this one flag for both. On **Update**, set the can mesh's relative rotation with **Y (Pitch)** = −45 × the value. Show the water when the value passes 0.8, so it doesn't run from a can that's upright. The water has to fall straight down while the can tips, so end with a **Set World Rotation** of 0, 0, 0 on `SM_WaterStream`. Tipped over, the spout hangs 7 cm *below* the can's base. So measure the water's length from the tipped spout, and hold the can's base at least 30 cm above the floor the pot stands on, or the spout ends up in the soil.
- **Pick up:** remember where the item was, then **Lerp (Vector)** from there to `HoldPoint` with the value as **Alpha**.
- **Put down:** first replace the place you remembered with the spot the item is going to, then **Reverse**. Without that, a can you put on the closet floor flies back to the table you took it from.

**One that comes back by itself** (the phone, a knock, a snip, a nod). Use **Play from Start**. It ends at 0, so there's nothing to put back.

- **The phone:** set the mesh's **Z (Yaw)** to 3 × the value.
- **The soil bag over the pot:** the bag lies flat and 68 cm long on Y, so tip it with **X (Roll)** = 60 × the value. The end the green arrow points at goes down, so hold that end over the pot.
- **The seed:** move it down, with its relative **Z** = −3 × the value.
- **The knock:** give one Timeline four tracks, one for each knock, and set its **Length** to `1.2`. On **Update**, a **Switch on Name** on the knock's name picks which track shakes the door. The name is in the `Knock` column of `DT_HallPeople`. Set the door's **Z (Yaw)** to 0.8 × the value. The knock and the swing both turn the door, so keep them apart:
  - **Shake the door only when `bOpen` is false.** The shake starts from *shut*, so a door resting on its chain would slam. When it's open, play the sound and leave the door alone.
  - Before the shake, call **Stop** on the swing's Timeline and set `Chain`'s **Z (Yaw)** to 180. The swing keeps setting the door for its whole 1.5 seconds, though the door is shut after 0.4.
  - At the top of `UpdateSwing`, call **Stop** on the knock's Timeline.
- **The scissors:** import `SM_TrimScissors_Half_A` and `SM_TrimScissors_Half_B` from `SourceArt/Growing/`, and use both in `BP_TrimScissors` instead of the one-piece model. Put them in the same place. Half A's **Z (Yaw)** is −14 × (1 − the value), and half B's is 14 × (1 − the value).

**A nudge that stays moved** (the soil bag, the seed packet, the closet). Use **Play from Start**. It ends at 1 and stays there. Each one plays at most once a day, so set all three back while the screen is black for sleep. The bag leans with **X (Roll)** = 6 × the value. The packet turns with **Z (Yaw)** = 10 × the value and slides 2 cm × the value along the shelf. The closet's `Door` creaks from where it rests: **Z (Yaw)** = `AjarAngle` − 3 × the value, so from -70 to -73, and only while `bOpen` is false. Without `AjarAngle` it would jump to shut first.

**One that goes and stays** (the sprout, the lamp, a bud, the scale's number). Use **Play from Start**. It ends at 1, which is where the thing belongs now.

- **The lamp:** in `OnRep_Notch`, work out the new chain length as week 9 does, then call a custom event with the Timeline. The old length is where the chain is *now*: its relative scale Z × 100. That way two quick notches don't make it jump. On **Update**, **Lerp** from the old length to the new one, and set the chain's scale and the lamp's Z from that.
  - **The first time, don't glide.** `OnRep_Notch` also runs when the game starts, after a load and when a friend joins, and the lamp would drop from the ceiling. Add a Boolean `bPlaced`, off, not replicated. While it's off, set the chain and the lamp straight to their place and play nothing. Turn it on from **Event BeginPlay**, on every PC, after a **Delay** of 2 seconds, and not inside `OnRep_Notch`: a guest's PC runs that function once by hand at Begin Play (week 9), before the host's notch has arrived, and if that first run switched `bPlaced` on, the real notch would glide in a moment later.
  - **The swing:** a second Timeline sets `Hook`'s **X (Roll)** to 1.5 × `Curve_Lamp_Sway`. The light is attached to the lamp, so its pool swings too. A light that moves redraws its shadows, for 5.4 seconds here. If the game slows down while it swings, leave the swing out.
- **A bud on the scale:** the buds on the pan are drawn all at once, so drop one spare `SM_Bud` from 8 cm above the pan, and hide it when the Timeline finishes.
- **The scale's number:** **Lerp** from the old reading to the new one with `Curve_Scale_Settle`, and round it to one decimal place.
- **The drop from the can:** a **Sphere** scaled to 0.02, shown while it falls.

**One that loops** (the step, the waiting look). Tick **Loop** in the Timeline.

- **The step:** call **Set Play Rate** with `WalkCmPerSec` ÷ 140, so Lenny's steps are slower than Kai's. Move the body's mesh up by 3 × the value, not the whole visitor, because the server is moving that.
- **The head:** heights here are from the floor up. Shorten the body to about 145 cm, so the head sits on top of it and not inside it. Make a **Scene** component called `Neck` 150 cm up and put the head's box on it, 13 cm higher. Its **Z (Yaw)** is 12 × the idle value + 20 × the head shake. Its **Y (Pitch)** is −14 × the nod.

**Where is `BP_Visitor`'s zero?** The hand's 98 cm and the neck's 150 cm are measured from the floor. If Claude built the visitor as a plain **Actor** with its root at the feet, type them as they are. If it's a **Character**, its root is the middle of the capsule, usually 88 cm up: take 88 off both, which makes them 10 and 62. The body's 145 cm is a length, so it stays. Ask Claude which it is.

### The hand-over

On **Sale Completed**, on every PC:

1. Give `BP_Visitor` a cube called `Hand`, scaled to 0.1, 0.08, 0.03, at relative location 24, −13, 98 (98 from the floor, see above). Put `SM_Cash_Fold` on top of it. Hide both.
2. Show them, and **Play** the reach. On **Update**, **Lerp (Vector)** from where the hand started to `Spot_Handover`, and **Set World Location** on `Hand`.
3. Drag a wire from the Timeline's **Direction** pin and pick the **Switch** it offers. Plug **Finished** into that Switch.
4. **Forward** (the hand has arrived): hide the cash and show an `SM_Baggie_Filled` in its place. Send the cash to the seller's hand with `Curve_Item_ToHand`. Then **Delay** 0.2, then **Reverse**.
5. **Backward** (the hand is home again): hide the hand and the bag, and nothing else. Without the Switch, step 4 would run again here, and the hand would go in and out forever.

### When to start each sound

In week 22, start each sound together with its motion, except for these:

| Motion | Start its sound |
| --- | --- |
| `Curve_SoilBag_Slump` | 0.11 seconds in |
| `Curve_Seed_Pat` | 0.1 seconds in |
| `Curve_WateringCan_Tilt` | 0.16 seconds in, when the water starts |
| `Curve_Drip_Fall` | 0.44 seconds in, when the drop lands |
| `Curve_Bud_Drop` | 0.13 seconds in, when the bud lands |
| `Curve_HandOver_Reach` | 0.3 seconds in |

The drop falls 99 cm because the can starts at the table's end with its spout past the edge. If the can is standing on the floor, the drop has 24 cm to go: play it at rate `2`.

## Four rules

1. **Movement is only a look.** The server changes the fact (`bOpen`, `Notch`), and each PC plays the motion for itself. So leave a Timeline's **Replicated** box off, and never let the game read a number from something that's still moving.
   - **The lamp is the one to watch.** It tells the plant how high it hangs the moment the notch changes, and a lamp that glides is still at its old height then. Week 9 works the height out from the chain's new length for that reason. Don't read it from the lamp.
2. **An OnRep function can't hold a Timeline.** Have it call a custom event, and put the Timeline there, as week 2 does with `UpdateSwing`.
3. **Your own actions don't wait for the server.** The [multiplayer plan](../multiplayer.md#how-players-ask-abilities) lets your PC play the pour or the snip at once, and cut it short if the server says no.
4. **None of these move the camera.** That keeps them out of the [Camera movement](../demo/settings-and-accessibility.md) setting, and nobody gets motion sick from a door.

## Free animation, and what its license allows

Version one uses none of these. This is here so that nobody has to work it out again later. Terms were checked on 22 December 2026. Check again before using one, because they change.

The project's own rule comes first: assets are generated or made from code. Everything below was made by somebody else, so using any of it is the director's choice, not a small one.

| Source | Cost | In a game you sell? | In this public repository? |
| --- | --- | --- | --- |
| **Made from code** (this page) | Free | Yes | Yes |
| [Quaternius Universal Animation Library](https://quaternius.itch.io/universal-animation-library) | The Standard version is free, with 45 animations. The bigger ones cost $9.99 and $14.99 | Yes, public domain (CC0) | Yes |
| [Mixamo](https://helpx.adobe.com/au/creative-cloud/faq/mixamo-faq.html) | Free with an Adobe account | Yes, royalty free | **No.** [The raw files can't be passed on](https://community.adobe.com/questions-696/mixamo-faq-licensing-royalties-ownership-eula-and-tos-589400) |
| [Game Animation Sample](https://www.unrealengine.com/blog/game-animation-sample) and other Epic content | Free, more than 500 animations | Yes, in Unreal games | **No.** [Epic's content license](https://www.unrealengine.com/eula/content) only lets the source files go to your "employees, affiliates, and contractors". Read it again before a volunteer gets them |

Two pages would not open when this was checked: the sample's own page on Fab, and the engine's full license. Read both before using Epic's animations.

"No" in the last column doesn't rule a source out. It means the repository has to go private first, which is already the rule for [any bought or downloaded pack](../guides/naming-and-folders.md).

## Tools, and whether they run on CachyOS

| Tool | Runs on CachyOS? | Cost | Use it for |
| --- | --- | --- | --- |
| Unreal's Timeline and curve editor | Yes, they're part of the editor | Free | Everything in version one |
| `Tools/make-motions.py` | Yes, with the Python that's already there | Free | Making and changing the motions |
| Blender | Yes. [It's in the normal package list](https://archlinux.org/packages/extra/x86_64/blender/): `sudo pacman -S blender`. Version 5.3.1 in December 2026 | Free | Later, if you want to pose a character by hand. Not needed now |
| Cascadeur | **No.** [Its Linux version is for Ubuntu, and Arch isn't supported](https://cascadeur.com/plans). The free plan also can't export to Unreal or be used for a game you sell | Free plan | Skip it |
| MetaHuman's motion capture from a video | **No.** [The markerless plugin is Windows only](https://dev.epicgames.com/documentation/metahuman/metahuman-hardware-requirements-in-unreal-engine) | Free | Later, on the Windows drive, if it's wanted |

## After version one

| Version | What it adds | How it would be made |
| --- | --- | --- |
| 2 | The peephole, so people need [their gestures](../demo/people-at-the-door.md#version-two-when-its-worth-learning-statetree): a watch, a lean, a sniff | More motions from the same script, still on gray boxes |
| 5 | [Your hands on screen](../demo/one-room-demo.md#later-versions) for every action | Real arms with bones, so this is the first true character animation |
| 5 and 6 | Better models for the people at the door | A walking body, from one of the sources above or generated |

**One choice for you, and not yet.** Version 5's hands can use Epic's free first-person arms and animations, or generated ones. The [Generated art and sound plan](https://claude.ai/artifact/1BUEazXGHSdCpEDwD9VEwt) recommends Epic's and leaves it open. Nothing in version one depends on it.

## Change a motion, or make a new one

Ask Claude in plain words, such as *"the lamp swings too long"* or *"the snip should be quicker"*. Claude changes the recipe in `Tools/make-motions.py` and runs:

```
python Tools/make-motions.py
```

That writes the files, the picture on this page and the rows in the asset log. In Unreal, right-click the curve → **Reimport**, and every Timeline that uses it changes with it. The knocks take their timing from the sound script, so a regular's knock always looks the way it sounds. Tests check that every file matches the script, that no door goes through its frame, and that each regular's knock lands on time.

**What the tests can't tell** is whether it feels right in your hands. That's yours to judge.

## Sources

Checked on 22 December 2026.

- [Data-driven gameplay elements](https://dev.epicgames.com/documentation/unreal-engine/data-driven-gameplay-elements-in-unreal-engine): what a CSV can be imported as.
- [Editing Timelines](https://dev.epicgames.com/documentation/unreal-engine/editing-timelines-in-unreal-engine): the Timeline's buttons, external curves, and the last keyframe.
- [Finished fires at both ends](https://uhiyama-lab.com/en/notes/ue/timeline-node-interpolation/), and the Direction pin that tells them apart: a tutorial, not Epic's.
- [A heading line breaks an imported curve](https://forums.unrealengine.com/t/imported-csv-for-float-curve-has-wrong-2nd-value/413398), and [using an imported curve in a Timeline](https://forums.unrealengine.com/t/adding-keys-to-timeline-in-blueprint/2425462): both from Unreal's forum.
