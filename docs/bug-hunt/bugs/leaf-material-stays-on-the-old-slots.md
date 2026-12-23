Build week 7 said that swapping the plant's model puts its own materials back. It doesn't: the materials set
on the old model stay, slot for slot, so the leaf material could land on the wrong part of the next model.
The guide now clears them after every swap. Nobody has tried the new steps in the editor yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: guides
Link: https://github.com/SubparSalad/FeloniousActivity/pull/254
Commit: c75530d7dbac
Title: The guide expected a new plant model to reset its own materials
Page: guides-and-art

## What was broken

```diff
@@ weeks-05-09.md @@
- 3. Both ways: **Set Material by Name** … because swapping the model puts its own material back.
```

The build weeks are click-by-click steps for making the game in Unreal. A material is what gives a surface its look, and a slot is one paintable part of a model, such as the leaves or the stem. This step assumed that a new model arrives with its own materials on. It doesn't. What you set on a slot stays on that slot number when the model changes, and on the next model that number can be a different part of the plant.

## What fixed it

```diff
@@ weeks-05-09.md @@
+ 1. **Clear the old materials first.** …
+ … From **Loop Body**, add **Set Material** on `PlantMesh`. … leave **Material** empty.
+ 2. **Skip a dead plant.** …
+ 5. Both ways: **Set Material by Name** … because step 1 takes it off each time.
```

A new first step goes through every slot and empties it, so each model shows its own materials again. A **For Each Loop** does the same thing once for every item in a list. After that the leaf material is put on again, finding its slot by name. A dead plant has no leaf slot, so the second step leaves it out, which avoids red error messages.
