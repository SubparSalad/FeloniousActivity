Somebody who built the motions by following the guide would have seen the end of the hand-over repeat forever, a knock slam a door that was open on its chain, and the lamp drop from the ceiling when the game started. The guide now prevents all three. They were caught before anything was built from it.

Found: 2026-12-22
Fixed: 2026-12-22
Where: guides
Link: https://github.com/SubparSalad/FeloniousActivity/pull/109
Commit: 6fc7817f59f1
Title: The motion guide's hand-over would have gone on forever
Page: guides-and-art

## What was broken

```diff
@@ animation/README.md @@
- 3. On **Finished**, hide the cash and show an `SM_Baggie_Filled` in its place.…
- 4. **Delay** 0.2, then **Reverse**. When it's back, hide the hand.
```

These are steps from the guide for adding motions in the editor. A Timeline is Unreal's tool for playing a motion over time, and its **Finished** pin, a socket you plug the next steps into, fires when it reaches the end. It also fires when the motion gets back to the start after playing backwards. So once step 4 brought the hand home, step 3 ran again, and so on forever.

```diff
@@ animation/README.md @@
- …Set the door's **Z (Yaw)** to 0.8 × the value.…
```

The knock shakes the door by turning it a little. `Z (Yaw)` is how far round the door is turned, and the shake was counted from shut. A door resting open on its chain would have been snapped closed.

```diff
@@ animation/README.md @@
- …in `OnRep_Notch`, keep the old chain length, work out the new one, and call a custom event with the Timeline.…
```

`OnRep_Notch` runs when the lamp's height setting arrives from the server, and these steps made it glide every time. It also runs when the game starts, after a load and when a friend joins. There is no real old height then, so the lamp would have come down from the ceiling.

## What fixed it

```diff
@@ animation/README.md @@
+ 3. Drag a wire from the Timeline's **Direction** pin and pick the **Switch** it offers.…
+ 4. **Forward** (the hand has arrived): hide the cash…Then **Delay** 0.2, then **Reverse**.
+ 5. **Backward** (the hand is home again): hide the hand and the bag, and nothing else.…
```

The **Direction** pin says which way the motion was going, and a **Switch** sends each answer down its own path. Arriving and getting home are now two different things, so the trip happens once.

```diff
@@ animation/README.md @@
+ …**Shake the door only when `bOpen` is false.**…When it's open, play the sound and leave the door alone.
```

`bOpen` is the door's own yes or no note of whether it is open. Only a shut door shakes now, while an open one only makes the sound.

```diff
@@ animation/README.md @@
+ …Add a Boolean `bPlaced`, off, not replicated. While it's off, set the chain and the lamp straight to their place, turn it on, and play nothing.
```

A Boolean is a yes or no note, and `bPlaced` starts at no. The first time, the lamp is put straight where it belongs, and only later changes glide. The same change also stopped an item you put down somewhere new from flying back to where you picked it up, and rewrote the steps for adding a motion to a Timeline.
