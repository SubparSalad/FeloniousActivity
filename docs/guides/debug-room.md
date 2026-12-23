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
| `fa.Look` | Shows the plant, the buds, the money and the orders | `fa.Look` |
| `fa.SkipHours` | Moves the game on by in-game hours, 1 to 336 (two weeks) | `fa.SkipHours 8` |
| `fa.Grow` | Grows the plant to ripe, watered and fed, without moving the day | `fa.Grow` |
| `fa.Plant` | Sets the plant's stress, then health, each 0 to 1 | `fa.Plant 0.8 0.5` |
| `fa.Cash` | Sets the money in the jar, in dollars | `fa.Cash 300` |
| `fa.NextOrder` | Skips ahead until there is an order, up to 14 days. If one is already open, says which | `fa.NextOrder` |

## Good to know

- **The plant commands need the plant component on `BP_Plant`.** The money and order commands need the economy on the game state, which arrives in [build week 14](build-weeks/weeks-14-18.md). Until then they say nothing is there.
- **`fa.Grow` does not move the day.** Use `fa.SkipHours` when you want time to pass.
- **With two players,** type commands in the server's window. A client is refused.
- **Testers can't use these.** They get Shipping builds, which leave all of this out.
- **A session where you used them is not a playtest.** For a [playtest](../playtest/README.md), press Stop, start fresh and don't type any.

## For later systems

For whoever writes C++. Include `Debug/DebugRoom.h` and wrap the code in `#if FA_WITH_DEBUG_ROOM`.

- **A new command** is one line: `static FeloniousDebug::FCommand GMyCommand(TEXT("fa.Thing"), TEXT("What it does."), &DoThing);`
- **`AddReadout`** adds your system's lines to `fa.Look`.
- **`SetTimeSkipper`** is for the Game Clock, so `fa.SkipHours` and `fa.NextOrder` move the clock.
- **The day's lines are written already.** `DaySim::LookLines` in `Day/DayModel.h` gives the hour, when the player passes out, the phone, and the plant line a summary would say right now. Add it as a readout when the room keeps the day's notes (build weeks 14 and 20).
- **The rule:** everything new must be reachable and inspectable in `L_Studio`, not a separate test scene.
