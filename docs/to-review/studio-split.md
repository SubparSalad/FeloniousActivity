# To review: the room split into levels (30 December 2026)

Nothing to see in the game. Each pick is easy to change: move names between the files in `Tools/studio` and build both levels. Who changes what is in [How not to clash](../../CONTRIBUTING.md#the-3d-rooms-levels).

| Choice | Picked | Why | The other option |
| --- | --- | --- | --- |
| How many levels | Seven besides the room itself: grow corner, table, door, bed, clock, phone and things to carry | Each job near the top of the queue gets one, so two can run at once | Only the roadmap's four (grow, table, door, bed) |
| The hallway | In the door's level | It is only ever seen through the door | A level of its own now; the walk-out job can split it later |
| Ceiling light, walls, kitchen | Stay in `L_Studio` | No job in the queue changes them | A lights level |
| Building the room | The script has to be told which level, such as `grow` | Building everything by habit would save every level and bring the clashes back | No name means all |
| Two-player test | A script runs it with no windows: `bash Tools/two-player-test.sh` | Every job has to pass it, and by hand it needs two windows on your screen | Keep it by hand, with the editor's Play As Listen Server |
| Tests inside Unreal | Switched on, with the plugin that shows the test window, and the one table they insist on (`DT_GameRules`) imported | The queue's first job asks for it, and it saves you the clicks | Leave them off until you want them |
| The results of `test-unreal.sh` | Tests that need the game running are named and not counted | They can't run inside the editor, so counting them made every run fail | Have the script start the game for each, which takes several minutes more |
