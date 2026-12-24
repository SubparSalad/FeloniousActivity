# Testing your work

You're the game's tester. Claude can build code and check that it compiles, but it can't feel whether picking up a can is satisfying, or notice that the doorway is too tight. This guide covers the ways to play your game in the editor, the keys and commands that help, and how to report a problem so it gets fixed quickly.

## Ways to play

The **▶ Play** button plays in the level viewport. The **⋮** menu next to it has the other options.

| Mode | Where | Use it for |
| --- | --- | --- |
| **Selected Viewport** | ▶ Play, or Alt+P | Quick checks while you're building |
| **New Editor Window** | ⋮ menu | The game in its own window, closer to what a player sees |
| **Standalone Game** | ⋮ menu | Closest to the real game without packaging. Slower to start |
| **Simulate** | ⋮ menu | The level runs without a player, and you can still select and inspect things |
| **Two players** | ⋮ menu → **Number of Players** 2, **Net Mode** → **Play As Listen Server** | Anything multiplayer, which in this game means nearly everything |
| **Play From Here** | Right-click in the viewport | Start right where you're looking, instead of at the Player Start |
| **A packaged build** | `bash Tools/package-game.sh`, step by step in [Making a build](making-a-build.md) | The real thing, outside the editor |

## Keys while playing

| Key | Does |
| --- | --- |
| **Esc** | Stop playing. From [build week 3](build-weeks/weeks-01-04.md#part-7-esc-and-a-pause-menu), **Shift+Esc**, because the game uses Esc itself |
| **Shift+F1** | Free the mouse, so you can click the editor while the game runs |
| **F8** | *Eject*: leave your character and fly around while the game keeps running. Select things to check their settings. Press F8 again to go back |
| **`** (left of 1) | Open the console for the commands below |

## Handy console commands

Type these into the console while playing, and press Enter.

| Command | Shows or does |
| --- | --- |
| `stat fps` | Frames per second. The roadmap's target for stage 3 is 60 on a mid-range PC |
| `stat unit` | Where each frame's time goes: **Game** (the game's logic), **Draw** and **GPU** (graphics). The biggest number is what's slowing things down |
| `show collision` | Draws collision shapes, including invisible walls. Type it again to turn it off |
| `slomo 0.25` | Slow motion, to watch something that happens too fast. `slomo 1` is normal speed |
| `t.MaxFPS 30` | Caps the frame rate, to feel the game on a slower PC. `t.MaxFPS 0` removes the cap |
| `fa.Look` | Shows what the plant, the buds, the money and the orders are doing |
| `fa.SkipHours 8` | Moves the game on by 8 in-game hours |
| `fa.Grow` | Grows the plant to ripe without moving the day |
| `fa.Plant 0.8 0.5` | Sets the plant's stress and health, 0 to 1 |
| `fa.Cash 300` | Puts $300 in the jar |
| `fa.NextOrder` | Skips ahead until a customer texts |
| `fa.NextVisitor` | Skips ahead until somebody is at the door |

The `fa.` commands are the project's own, and have not been tried in Unreal yet. [The debug room](debug-room.md) explains them.

Write down `stat fps` in the same spot of the studio now and then. A sudden drop after a change is a bug too. For numbers you can trust, use a packaged build: [Measuring speed](measuring-speed.md). To find what's behind a drop: [When the game is slow](when-the-game-is-slow.md).

## Testing with two players

The game is built so the server decides everything, even in solo play (see [CLAUDE.md](../../CLAUDE.md)). So test every feature with two players, not just the multiplayer ones.

- Two windows open. Their titles say which is the **server** (the host, who is also player 1) and which is the **client**. Put them side by side.
- **Do the action in one window and watch the other.** What the other player sees is the real test.
- Do it from **both** windows: once as the client, once as the server. Bugs often show up from only one side.
- Try the **same thing at the same moment** in both windows, such as both grabbing the can.
- **Slow the connection down.** Your two windows talk instantly; a friend over the internet won't. In **Edit → Editor Preferences → Level Editor → Play**, under **Multiplayer Options**, turn on **Network Emulation** and pick a bad profile. Turn it off when you're done.

Epic's [Play In Editor multiplayer options](https://dev.epicgames.com/documentation/en-us/unreal-engine/play-in-editor-multiplayer-options-in-unreal-engine) page covers the rest. The [multiplayer plan](../multiplayer.md#every-features-network-check) lists what to check for each feature, and the [mistakes that catch beginners](../multiplayer.md#beginner-mistakes-in-unreal-replication-and-how-to-avoid-them) with what each looks like on screen.

## A checklist for any feature

1. **The normal way.** Does it do what the spec says?
2. **The edges.** Too far away, right up close, through a wall, while walking, while jumping, looking straight up or down.
3. **Spam it.** Press the key ten times fast. Press two keys at once.
4. **Out of order.** Do the second step before the first, such as dropping before picking up.
5. **Two players.** From the client, from the server, and both at once.
6. **Again, from the start.** Stop and play again. Before calling it done, close the editor, reopen it and test once more.
7. **Speed.** Check `stat fps` before and after.

## Reporting a problem

**To Claude**, while you're working on it:

> **What I did:** step by step.
> **What I saw:** what actually happened.
> **What I expected:** what should have happened.
> **How often:** every time, or once in five tries.
> **Mode:** solo, or two players (and which window).

Add a screenshot path or ask Claude to read the log. See [Working with Claude](working-with-claude.md#reporting-a-problem).

**As a GitHub issue**, for a bug you'll fix later: open **Issues → New issue → Bug report** in the repository. The form asks for the same things. That way it isn't forgotten, and it doesn't interrupt the feature you're on.

**Where the evidence is:**

- **The log:** `Saved/Logs/FeloniousActivity.log` in the repository folder. Each time the editor starts, the previous log is kept with `backup` and the date in its name.
- **Crashes:** `Saved/Crashes/`.
- **In a packaged build,** both are somewhere else: [Making a build](making-a-build.md#part-3-see-where-it-saves).
- **Screenshots:** press **Print Screen** to open Spectacle on KDE.

## Watching somebody else play

You can't test whether the game is clear, because you know how it works. The [playtest kit](../playtest/README.md) covers that: what to try with somebody else each week, what to say, a sheet to write on, and how to turn what you saw into a change.

## Automatic tests

CLAUDE.md asks for the game's simulations (the plant, the economy, heat) to be testable without graphics, so an automatic test can run 100 in-game days in seconds. Claude writes these, and GitHub runs them after every merge into main, and on a pull request that changes the simulation, the data tables or their scripts. The simulations already have theirs, and they need no Unreal, so you can run them yourself in a terminal from the repository folder:

```fish
bash Tools/test-sim.sh
```

It takes a minute or two and ends by saying how many tests passed. If one fails, don't change the test: tell Claude which one, and what you changed. [The plugin's README](../../Plugins/FeloniousSim/README.md#run-the-tests-on-your-pc) says what it needs.

A second check plays the simulations at the size the game grows to, and says when a change made one much slower. `bash Tools/sim-speed.sh` runs it, and [The simulation's speed](simulation-speed.md) says how to read it.

Tests that need Unreal itself join them in [build week 1](build-weeks/weeks-01-04.md#part-5-the-first-automated-test-in-the-editor): your imported tables, the pot, and a save that is written and loaded. They run with one command too, and [Tests inside Unreal](tests-in-unreal.md) explains them:

```fish
bash Tools/test-unreal.sh
```
