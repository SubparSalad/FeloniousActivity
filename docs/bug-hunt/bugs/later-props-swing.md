Somebody placing the props for later versions would have found the peephole and the lock staying behind as the front door opened, the patrol car parked where you could see it only from right up against the window, and steps with clicks left out. Those parts are now built into the door, props have better places, the steps are spelled out, and there is an ordinary car for the street.

Found: 2026-12-22
Fixed: 2026-12-22
Where: art and sound
Link: https://github.com/SubparSalad/FeloniousActivity/pull/160
Commit: 116b51619f05
Title: The peephole and lock would not have swung with the door
Page: guides-and-art

## What was broken

```diff
@@ later-props.md @@
- | `DoorViewer` | `SM_DoorViewer` | -200, -250, 160 | 0 |  | Attach it to FrontDoor so it swings along |
- | `Deadbolt` | `SM_Deadbolt` | -156.5, -250, 125 | 0 |  | Attach it to FrontDoor |
```

These rows place the peephole and the lock, and say to attach them to the front door. The front door is a Blueprint, a thing built from pieces, and only its piece called `Door` swings. Attaching in the level joins a part to the Blueprint as a whole, at a point that stays still. The peephole and the lock would have hung in the doorway while the door swung away.

```diff
@@ later-props.csv @@
- 2,PatrolCar,SM_PatrolCar,100,985,-1000,90,1,1,1,,A sample. It drives past on the near lane or parks across the road
```

This file holds where each prop goes. The three numbers after the model's name are its spot in centimeters, and the middle one gets bigger the farther out past the window a thing stands. The street lies ten meters below your room, so at 985 the patrol car was still so near the wall that it showed only if you stood right up against the window.

## What fixed it

```diff
@@ later-props.md @@
+ The peephole and the deadbolt have to swing with the front door, so they go inside its Blueprint, not in the level:
+ 2. Click **Add → Static Mesh**, name it `DoorViewer` and set its mesh to `SM_DoorViewer`. It should sit under `Door` in the list. …
```

The parts are now pieces of the door's Blueprint, placed under `Door`. A piece placed under another goes wherever that one goes, so they swing with it.

```diff
@@ later-props.csv @@
+ 2,PatrolCar,SM_PatrolCar,100,1595,-1000,-90,1,1,1,,"A sample, parked across the street where you can see it. Down by your own wall it is hidden under the window"
+ 2,Car_A,SM_Car,620,1595,-1000,-90,1,1,1,,"Ordinary parked cars, so a car on its own never means police. Give each its own color"
```

The patrol car moved across the street, where the window can see it, and ordinary cars joined it so that a parked car doesn't always mean police. The same change spelled out the clicks for importing and placing, and gave the sizes for the opening in the floor. It also moved the clip fan out of the soil bag, and the grow tent over so there is a full meter between it and the kitchen doors.
