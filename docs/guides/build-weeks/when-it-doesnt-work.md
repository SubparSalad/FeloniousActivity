# When it doesn't work

The checks that fix most problems in the [build weeks](README.md), by where the problem shows up. Each week has its own **If it doesn't work** table for that week's parts; this page is for the problems that turn up in any week.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md). When you find a fix that isn't here, ask Claude to add it in the same pull request.

[← Build weeks](README.md)

## First, three questions

Most problems get much smaller once you can answer these:

1. **Which window?** Does it go wrong in the server window, the client window, or both? Something that works for the server but not the client is almost always a networking mistake (see [two players](#two-players)).
2. **What does the Output Log say?** **Window → Output Log**, then search for `Error`, `Warning`, `Accessed None`, `owning`, `Save:` or `GameEvent`. Red text in the top left of the game window is the plugin saying what it couldn't load.
3. **What changed since it last worked?** In VS Code's **Source Control** panel, or `git status` and `git diff` in a terminal. If you can't find it, close Unreal and type `git stash -u`: it puts your changes aside, new files included, so you can check the last commit still works. `git stash pop` brings them back. More ways back are in [Undoing mistakes](../saving-your-work.md#undoing-mistakes).

## The build and the plugin

Building for the first time, or the build stops with words you don't know? [Your first build](../first-build.md) goes step by step.

| You see | Try |
| --- | --- |
| *The following modules are missing or built with a different engine version* | Click **Yes** to rebuild. If that fails, close the editor and ask Claude to run `bash Tools/build-editor.sh` and read the errors |
| The build stops with red `error:` lines | Claude reads the build output and fixes it. Paste nothing. If it's stuck after three tries, ask it to explain the error in plain words before trying again |
| A C++ change doesn't show up | Was the editor closed while it built? Live Coding isn't used on Linux: close the editor, `bash Tools/build-editor.sh`, reopen ([Unreal on Linux](../unreal-on-linux.md#compiling-c)) |
| A new C++ file isn't found | After adding or removing C++ files, `bash Tools/generate-project-files.sh`, then build |
| *Cannot open include file* or a missing header | File names and `#include` paths must match case exactly on Linux. Tell Claude the exact line |
| A Blueprint shows a node with *ERROR* or a missing pin | The C++ it calls changed name. Right-click the node → **Refresh Node**. If it's still broken, tell Claude which function and Blueprint |
| Felonious Sim isn't in **Edit → Plugins** | The `.uproject` change didn't save, or the plugin isn't at `Plugins/FeloniousSim`. Ask Claude to check both |
| `bash Tools/test-sim.sh` fails | That's the simulation's own tests, without Unreal. Don't change a test to make it pass: tell Claude which test failed and what you changed |
| `bash Tools/test-unreal.sh` fails, or a test is red in **Test Automation** | Read the sentence under it: it often says what to click. [When a test is red](../tests-in-unreal.md#when-a-test-is-red) has the rest |

## Data tables

| You see | Try |
| --- | --- |
| The row type isn't in the import dropdown | The plugin isn't on or isn't built, or the struct for that table hasn't been written yet. Close the editor and ask Claude to build |
| A list of problems after **Apply** about a column the row type doesn't have | Only a warning: the table still imports. Tell Claude the column's name so the struct gets it |
| A column is *missing* | A real problem: check you picked the right CSV and the right row type |
| Numbers look wrong in the game | Run `python3 Tools/check-data.py`. It names the cell of every mistake in a CSV and what to put instead ([how to read it](../changing-numbers.md#4-if-it-finds-a-mistake)). Fix the CSV in `Data/`, never the table in Unreal, then right-click the table → **Reimport** |
| A change to the CSV does nothing | It wasn't reimported, or the component points at another row (`VersionOne` or `FullDemo`). Open the table in Unreal and check the number |
| `python3 Tools/story.py check` fails | A story line is missing a field or uses a tag that doesn't exist. It names the line, row and column. After fixing, `python3 Tools/story.py build`, then reimport `DT_Barks` |
| Red text: a table or row couldn't be found | A component's table or row is empty in its Details. The text names the component |

## Two players

The [multiplayer plan's list of beginner mistakes](../../multiplayer.md#beginner-mistakes-in-unreal-replication-and-how-to-avoid-them) has every common one, with what it looks like on screen. The five that catch everyone first:

| You see | Try |
| --- | --- |
| It works in the server window only | Tick **Replicates** in the Blueprint's **Class Defaults**. A variable the other window must see needs **Replicated** or **RepNotify** |
| The client's request does nothing, and the log says *No owning connection* | The request was sent through something the client doesn't own (the door, the game state). Requests go through the player's own ability, as week 2 sets up |
| Something changes on the client's screen, then snaps back | It was changed on the client. Change replicated things only on the server: after **Switch Has Authority → Authority**, or in **On Used** |
| The client's pot or jar is empty when it shouldn't be | It waited for a change notice that never came. Draw once from **Get Look** or **Get View** at Begin Play, then listen for changes |
| The host sees the client's screen, or a widget shows twice | A widget was made on the server. Make widgets only after **Is Local Controller** |

Two more checks: **Get Player Controller** with index 0 in gameplay code is always the host on the server (use the player who asked: the ability's owner, or **User** in **On Used**), and random numbers rolled on a player's PC differ from the server's (roll only on the server).

## Blueprints

| You see | Try |
| --- | --- |
| *Accessed None trying to read…* in the log | A variable that should hold an actor is empty. The message names the Blueprint and node. Check it's set in the level's Details, or set before it's used |
| An event never runs | Put a **Print String** at its start. If nothing prints, it isn't bound, the actor isn't in the level, or it only runs on the server and you're looking at the client |
| **Cast Failed** every time | The thing isn't the kind you're casting to. Print its name (**Get Display Name**) to see what it really is |
| It worked, then stopped after a rename | Unreal left redirectors. Right-click the folder → **Fix Up Redirectors**, then compile the Blueprints that used it |
| You can't tell what a Blueprint is doing | Click a node, press **F9** for a breakpoint, and play. The game stops there and you can hover over pins to read their values. **F9** again removes it |
| You're not sure the thing belongs in a Blueprint at all | [Blueprint or C++?](../blueprint-or-cpp.md) |
| A Blueprint won't compile | Click the error at the bottom of the Blueprint editor: it jumps to the node. Most are an unconnected pin or a variable of the wrong type |

## Screens and keys

| You see | Try |
| --- | --- |
| Esc stops Play instead of reaching the game | Do week 3's part 7: **Editor Preferences → General → Keyboard Shortcuts → Play World (PIE/SIE) → Stop**, set to Shift+Escape |
| The mouse is stuck, or stuck free, after a screen closes | Every screen that calls **Set Input Mode Game and UI** and shows the cursor must undo both when it closes. **Shift+F1** frees the mouse meanwhile |
| A gamepad or the keyboard can't reach a screen's buttons | The screen didn't give focus when it opened. **Set Keyboard Focus** on the first button |
| A number on a screen lags behind or is wrong | Screens redraw from **On View Changed** and the view, never from an event's moment. If the server's number differs, the server's is right |
| A screen slows the game down | A UMG property binding (the **Bind** dropdown) runs every frame. Set the text from an event instead. [How to find it](../when-the-game-is-slow.md#the-screens) |
| Keys do the wrong thing at the scale | The station swaps `IMC_Room` for `IMC_Station`. If walking still works there, the swap didn't happen. Week 7's test keys 1, 2 and 3 must be gone |
| Text is too small on a smaller screen | Body text 24 or bigger, captions 28 or bigger, designed at 1920 × 1080 ([screen design](../../ui/README.md#how-to-build-ui-in-this-project)) |

## The clock and time

| You see | Try |
| --- | --- |
| Time doesn't move | The clock runs on the server. Check the **Game Clock** component on `BP_GameState`, its **Game Rules** row, and that the game mode uses `BP_GameState` |
| The plant or the economy skipped an hour after a sleep | The clock rings every skipped hour in order. If something missed one, it isn't bound to **On Hour Passed** on the server. Tell Claude which |
| Testing takes too long | Set `RealMinutesPerGameDay` to 2 in `Data/Core/DT_GameRules.csv`, check, reimport. Or `fa.SkipHours 8` in the console. Put the CSV back to 15 before committing |
| The client's clock is a second behind | Normal. More than that with Network Emulation off: tell Claude |

## People who walk (from week 31)

| You see | Try |
| --- | --- |
| Somebody stands still and never starts | Press **P** in the editor. No green floor where they stand, or where they're going, means the **Nav Mesh Bounds Volume** doesn't reach, or something's in the way |
| The floor's green and they still don't move | Is there an AI Controller? In the character's **Class Defaults**, **Auto Possess AI** is **Placed in World or Spawned**. Then check the StateTree is set on the controller |
| An arrow points at a box and they go back to the start instead | The box's **Enter Condition** said no, and a plain arrow doesn't look further. Use **Next Selectable State**, with the other boxes underneath in the order you want them tried |
| They walk about and nobody can see them | A box hid them and the next one didn't show them again. Every box that walks needs the task that shows them |
| They're stuck in one state | Play, then open the StateTree and its debugger (**Window → Debugger**): it shows the state they're in and which arrows it tried |
| They start the same thing over and over | Two arrows lead back to each other. One needs to wait, or needs a condition |
| A send of an event does nothing | The tag in the arrow and the tag that was sent aren't the same one, letter for letter. Pick both from the list |
| They walk on the client's screen but jump about | The client is moving them too. Only the server has an AI Controller, and their movement replicates by itself |
| They get stuck on the stairs or in a doorway | The nav mesh is too coarse for it, or a prop narrows it. Week 40 has the settings, and moving the prop is the better fix |

## The street, copies and the jail (from week 39)

| You see | Try |
| --- | --- |
| A door in a copied hallway works for the host only | Things with rules don't belong in a Level Instance. Take it out, and place it in `L_Studio` itself |
| You changed the hallway and only one copy changed | You broke the copy apart, or edited the actors on top of it. Right-click the instance → **Level → Edit**, change it there, then click **Save** in the **Details** panel |
| Lights vanished from a building's front | It's a Packed Level Actor: it keeps plain models only. Put lights and signs next to it |
| What you placed is in the wrong level | In **Window → Levels**, the blue name is where new things go. Right-click the right one → **Make Current**, then cut and paste them over |
| The game got slow outside | `stat unit` first. Then lights without a **Max Draw Distance**, then shadows. [When the game is slow](../when-the-game-is-slow.md) |

## Heat, the case and what comes after (from week 27)

| You see | Try |
| --- | --- |
| Nothing ever raises heat | The preset. A run keeps the rules it began with: **New run** after you change it |
| Something raises it that shouldn't | The server's `WBP_DebugSim` lists every mark with its row. The row's name tells you which prop sent it |
| Heat is high and there's no case | The case looks once an hour, and only at the kinds in `DT_CaseFeeds`. `fa.Case` prints what it has |
| No warrant, or a warrant out of nowhere | `fa.Case` prints the last ruling and its reason. Read that before you change a number |
| A scene doesn't start | The event, the `OnlyIf`, or `bOnce`. `fa.Scene` with its name plays it without any of them. If that works, it's the event |
| A client can read something about the case | A bug to fix today. Only the server knows heat and strength. Tell Claude which screen showed it |

## The save

| You see | Try |
| --- | --- |
| Everything starts fresh after Stop and Play | **Save And Load** isn't ticked on the component, or the save couldn't be read. Search the Output Log for `Save:` |
| A red message that the save can't be read | The safety rule working: the save is never overwritten. Don't delete it. Tell Claude the message and keep the files, so the bug can be found |
| You want a fresh start | Close the editor and delete `Saved/SaveGames/Felonious` in the repository ([Saving.md](../../../Plugins/FeloniousSim/Saving.md#the-files)) |
| Two players: the save goes back in time | A client's copy touched the save. Only the server opens, writes or deletes it, and the plugin refuses anything else, so tell Claude: a prop or a screen may be going around it |
| An old fixture test fails | Fixture files are never edited. A save change needs a new version and a new fixture. Tell Claude |

## The editor on Linux

| You see | Try |
| --- | --- |
| Mouse clicks do nothing, or menus open in the wrong place | Start the editor with `bash Tools/open-editor.sh` or the app launcher, which use X11 mode |
| Black or flickering viewport after a system update | Roll back to the snapshot you took before updating, then ask Claude which package changed. Take a snapshot (Snapper or Timeshift) before every driver or system update |
| The room is flat and dark | SM6 is off ([Unreal on Linux](../unreal-on-linux.md#lighting-needs-sm6)) |
| The editor crashed | Ask Claude: *"The editor crashed. Read the newest files in Saved/Logs and Saved/Crashes and tell me why."* |

More in [Unreal on Linux](../unreal-on-linux.md#when-things-go-wrong).

## Asking Claude

When you're stuck, tell Claude, in this order:

1. The week and part: *"Build week 15, part 3, step 4."*
2. What you did, in the order you did it.
3. What you expected, and what you saw instead, in which window.
4. The exact lines from the Output Log, copied, not described. A screenshot of a Blueprint helps.

Never paste passwords, keys or payment details, even in a log. More in [Working with Claude](../working-with-claude.md#reporting-a-problem).
