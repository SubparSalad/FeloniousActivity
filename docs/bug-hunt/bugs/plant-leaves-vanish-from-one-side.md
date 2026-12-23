Build week 7 never said to tick Two Sided on the plant's leaf material. The leaves are flat sheets, so from
one side they would have been gone. The step is in the guide now, with a check from above and from below.

Found: 2026-12-23
Fixed: 2026-12-23
Where: guides
Link: https://github.com/SubparSalad/FeloniousActivity/pull/254
Commit: c75530d7dbac
Title: The guide's plant leaves would have vanished from one side
Page: guides-and-art

## What was broken

```diff
@@ weeks-05-09.md @@
! 1. In `Growing/`, right-click → **Material**, named `M_PlantLeaf`. Open it.
```

This step made the material, the look of the plant's leaves, and went straight on to their colors. Unreal draws only the front of a surface unless its material is marked **Two Sided**. A leaf here is one flat sheet with no back of its own, so anybody looking from the other side would have seen nothing there.

## What fixed it

```diff
@@ weeks-05-09.md @@
+ 1. In `Growing/`, … Open it. Then make it two-sided:
+ - Find the **Material** section in Details and tick the box next to **Two Sided**. …
+ The leaves are flat sheets with no thickness. …
+ … drag to see the leaves from above and from below: they should be there both ways. …
```

The step now says where the tick box is and why it matters. A check a few steps later has you turn the model and look at the leaves from both sides, and the table of problems got a row for leaves that vanish.
