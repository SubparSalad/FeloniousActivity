The arrest story left some players out: somebody who never got to know their neighbor Doreen, or who waited out the week in jail, reached moments with nothing written for them, and a second arrest could replay parts of the first word for word. Those players now get scenes of their own. Arrests belong to a later version, which can't be played yet.

Found: 2026-12-22
Fixed: 2026-12-22
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/171
Commit: a18bbefcc296
Title: The arrest story had nothing to say to some players
Page: police

## What was broken

```diff
@@ DT_CaughtScenes.csv @@
- Doreen_Outside_01,…,Custody.Week.DoreenKnows,,…
- Doreen_NotesWarm_01,…,Custody.Week.DoreenKnows,Story.Doreen.Friendly,…
- Doreen_NotesCold_01,…,Custody.Week.DoreenKnows,Story.Doreen.Cold,…
- Home_File_01,…,Custody.Week.HomeAgain,,…
- Cell_Dawn_01,…,Custody.Scene.CellDawn,,…
```

Each row of this table is a line of the story, and the first line of a scene names the moment that starts it and then a condition. The first row quoted has no condition, so it played for everybody. The neighbor's visit after it had a version for a friend and one for when things had turned cold, and none for a neighbor you hadn't got to know. You heard somebody outside your door, and then nothing.

Coming home waited for `Custody.Week.HomeAgain`, an event set on the clock for 7 on the first morning of the week. A hearing can run later than that, and somebody waiting in jail wasn't going home that week at all. The cell breakfast had an empty condition (the two commas with nothing between them), so it played the same way at every arrest.

## What fixed it

```diff
@@ DT_CaughtScenes.csv @@
+ Doreen_NotesNew_01,…,Custody.Week.DoreenKnows,Doreen.Stranger,…
+ Home_File_01,…,Custody.Home.Arrived,,…
+ Home_Later_01,…,Custody.Home.Later,,…
+ Cell_Dawn_01,…,Custody.Scene.CellDawn,Arrest.First,…
+ Cell_DawnAgain_01,…,Custody.Scene.CellDawn,Arrest.Again,…
```

`Doreen.Stranger` is a third condition, for when the neighbor is neither a friend nor cold. Coming home now starts when you walk in through your own door, and `Custody.Home.Later` is for somebody who had no week out. `Arrest.First` and `Arrest.Again` give the breakfast one version each. The same change gives later check-ins a scene too, and a new test takes the stranger's visit away to make sure the story checker complains.
