# The debug room

The one-room demo, `L_Studio`, is also the **debug room**. There is no separate debug map. While the game plays, you can type **console commands** that jump to a situation or show what's inside: grow the plant, add money, skip hours.

**This has not been tried in Unreal yet.** The code is written, but nobody has typed these commands in a running game. If one does something else than this page says, [tell Claude](testing-your-work.md#reporting-a-problem).

## How to use it

1. Open a terminal in the repository folder and type `bash Tools/open-editor.sh`, then press Enter. Wait for the editor to finish loading.
2. In the **Content Drawer** (Ctrl+Space), open **Content → FeloniousActivity → Maps** and double-click **L_Studio**.
3. Click the green **▶ Play** button in the toolbar.
4. Click once inside the game picture.
5. Press the **`** key, the one under Esc, left of 1. It also types `~`. A small console box opens at the bottom of the screen.
6. Type a command, such as `fa.Look`.
7. Press **Enter**. The answer shows on screen for a few seconds, in blue-green text, and also in the **Output Log** (**Window → Output Log**).
8. The console closes by itself after Enter. To close it without running anything, press **`** until it's gone (the first press may make it bigger).
9. To stop playing, press **Shift+F1** to free the mouse, then click the red **■ Stop** button.

**Want a fresh run?** While saving is off, press **Stop** and then **▶ Play** again. Everything starts over.

## The commands

| Command | What it does | Example |
| --- | --- | --- |
| `fa.Look` | Shows the plant, how high its lamp hangs, the buds, the money, the orders, who is at the door and in the hallway, the phone's texts, what is on the scale, every sealed bag with what it truly weighs, since which day you've been up and who is asleep, whether the game is saving, and the settings of this PC | `fa.Look` |
| `fa.Settings` | Lists every setting with its value. With a name and a value, changes one, as the settings screen would. `ForgetHints` brings back the hints that "First time only" has hidden | `fa.Settings`, `fa.Settings TextSize 160` |
| `fa.Sounds` | Lists the background sounds that play now, the last sounds you heard and the file each came from, and anything that is silent and why. `fa.Sounds Snip` plays one row of `DT_HandSounds` where you stand | `fa.Sounds` |
| `fa.SkipHours` | Moves the game on by in-game hours, 1 to 336 (two weeks) | `fa.SkipHours 8` |
| `fa.Clock` | Says what time it is. With an hour, and minutes if you like, waits until then. `stop` holds time still and `go` lets it run | `fa.Clock 20 0`, or `fa.Clock stop` |
| `fa.Grow` | Grows the plant to ripe, watered and fed, without moving the day | `fa.Grow` |
| `fa.Flower` | Grows the plant until the hour it starts flowering, watered and fed, without moving the day | `fa.Flower` |
| `fa.Nights` | Shows a flowering plant's night trouble. With a number, breaks that many nights first, 1 to 30 | `fa.Nights 3` |
| `fa.RoomLight` | Lets the room's light reach the plant for the in-game hour that is passing, as a look into the closet does. Only plants on a rules row like `GrowersCut` notice, and it says so if yours doesn't | `fa.RoomLight` |
| `fa.PickFlowers` | Picks the male flowers off a plant that grew them after broken nights | `fa.PickFlowers` |
| `fa.Plant` | Sets the plant's stress, then health, each 0 to 1 | `fa.Plant 0.8 0.5` |
| `fa.Cash` | Sets the money in the jar, in dollars | `fa.Cash 300` |
| `fa.NextOrder` | Skips ahead until there is an order, up to 14 days. If one is already open, says which | `fa.NextOrder` |
| `fa.NextVisitor` | Says yes to every order and skips ahead until somebody is at the door, up to 14 days. If somebody already is, says who. With a name, takes only that customer's orders | `fa.NextVisitor`, `fa.NextVisitor Kai` |
| `fa.Voice` | Plays a line's recorded voice. Alone, says how many recordings this computer has. The recordings are not in the repository: they go under `LocalAudio/Voice/` in the project folder, one folder per speaker. A scene row whose name doesn't start with its speaker needs the speaker too | `fa.Voice Dusty_BudGood_01`, or `fa.Voice Tut_MoveIn_01 Plumber` |
| `fa.DeleteSave` | Deletes the save, as starting a new run does. Press **Stop** and **▶ Play** afterwards: what was already playing can't save any more | `fa.DeleteSave` |

## Good to know

- **The plant commands need the plant component on `BP_Plant`.** The money and order commands need the economy on the game state, which arrives in [build week 14](build-weeks/weeks-14-18.md). Until then they say nothing is there.
- **`fa.Grow` does not move the day.** Use `fa.SkipHours` when you want time to pass.
- **Broken nights need a plant that flowers by light.** Version one's Northern Lights Auto is an autoflower, so `fa.Nights` only says the rule doesn't apply. To try them: press **Stop**, open `BP_Plant`, click **Plant Growth** in the Components panel, and in the Details panel set **Strain** to `QuietNeighbor` and **Rules** to `Standard`. Click **Compile**, then **Save**, then **▶ Play**. Type `fa.Flower`, then `fa.Nights 3`: the answer says `Male flowers, open in 24 in-game hours unless picked off.` Now either type `fa.PickFlowers`, or type `fa.SkipHours 24` and then `fa.Look`, which says `male flowers open`. Set the two rows back when you're done. With **Rules** on `GrowersCut` and **Strain** on `RentParty` you get the demo's own numbers: after `fa.Nights 1`, `fa.Look` says there's new leaf among the buds, and `fa.Nights 1` again brings the male flowers and slows the buds until a whole night has passed. [What the rule is](../proposals/broken-nights.md).
- **With two players,** type commands in the server's window. A client is refused.
- **Testers can't use these.** They get Shipping builds, which leave all of this out.
- **A session where you used them is not a playtest.** For a [playtest](../playtest/README.md), press Stop, start fresh and don't type any.

## For later systems

For whoever writes C++. Include `Debug/DebugRoom.h` and wrap the code in `#if FA_WITH_DEBUG_ROOM`.

- **A new command** is one line: `static FeloniousDebug::FCommand GMyCommand(TEXT("fa.Thing"), TEXT("What it does."), &DoThing);`
- **`AddReadout`** adds your system's lines to `fa.Look`.
- **`SetTimeSkipper`** is for the game's clock (`Day/GameClockComponent.h`), which sets it, so `fa.SkipHours`, `fa.NextOrder` and `fa.NextVisitor` move the clock.
- **The day's lines are written already.** `DaySim::LookLines` in `Day/DayModel.h` gives the hour, when the player passes out, the phone, and the plant line a summary would say right now. Add it as a readout when the room keeps the day's notes (build weeks 14 and 20).
- **So are the phone's.** `PhoneSim::LookLines` in `Phone/PhoneLog.h` gives each thread with its newest text and how many are unread, and every order's card with how it ended. Add it with the phone (build week 14).
- **The rule:** everything new must be reachable and inspectable in `L_Studio`, not a separate test scene.
