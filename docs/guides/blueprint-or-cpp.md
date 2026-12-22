# Blueprint or C++?

Unreal has two ways to make something happen: **Blueprints**, where you join boxes with wires, and **C++**, which is typed code. This game uses both. This page says which one a new thing belongs in, so you never have to guess, and what our Blueprints have in common.

**The short answer:**

- **Rules go in C++.** What a plant does in an hour, what a customer pays, what the save holds, who is allowed to do what. Claude writes these.
- **What you see, hear and place goes in Blueprints.** The door swinging, the plant changing its model, a screen's layout, a sound. You make these.
- **Numbers go in neither.** Prices, times and sizes you might want to change live in the CSV tables in `Data/`.

> **Written ahead, not yet tried in Unreal.** The choices come from [CLAUDE.md](../../CLAUDE.md), the plugin's code and Epic's 5.9 pages ([sources](#where-this-comes-from)). The clicks haven't been tried in the editor. If you see something different, tell Claude, and fix this page together.

## Six questions, in this order

Stop at the first **yes**.

1. **Is it a number you might want to change after playing?** A price, a pour speed, the hour the sun sets. → A **data table**. Ask Claude which CSV it belongs in.
2. **Would it hurt if it were wrong, or if a player could change it?** Money, product, the plant's real state, evidence, the save, anything one PC tells another. → **C++**.
3. **Does it keep running for the whole game, or for many things at once?** Growth, the clock, customers deciding what to buy. → **C++**. It's faster, and a test can run 100 days of it in seconds.
4. **Do two different things need the same logic?** The pot, the scale and the door all have to check that you're close enough. → **C++**, once, as a node or a component that each of them uses.
5. **Is it how one thing looks, sounds, moves or is laid out?** → **Blueprint**.
6. **None of these?** → **Blueprint**. It's quicker to try, and moving it to C++ later is normal work, not a mistake.

Many features are both. Then the question isn't *which one* but *where to cut*: the C++ decides, and the Blueprint shows what was decided.

### Try them on these

Cover the right side and guess first.

| You want | Answer | Because |
| --- | --- | --- |
| The closet door to creak when it opens | Blueprint | Question 5: one thing, one sound |
| Rent to go up each week | C++ and a table | How much is a number (1). That it's taken from the jar is money (2) |
| The lamp to flicker when it's old | Both | *When* it's old is a rule. The flicker is a look |
| The phone's screen to use a bigger font | Blueprint | Layout (5) |
| Watering to stop when the can is empty | C++ | It changes the plant (2), and a cheat could pour forever |
| Dust that floats in the lamp's light | Neither | An effect, a third kind of asset ([Effects for the studio](../level/room-effects.md)) |
| Lenny to knock louder when he's impatient | Both | How impatient he is, is the hallway's rule. Which sound plays is yours |
| A cat that walks across the windowsill | Blueprint, later | A one-off event (6). It isn't in version one, so it goes on the roadmap first |

## Who makes what in version one

| Build week | You, in Blueprints | Claude, in C++ |
| --- | --- | --- |
| 1 | Importing the tables, checking `BP_GameMode` and `BP_GameState` | The game mode and game state behind those two, the shared event list, the tables' row structs |
| 2 and 3 | `BP_FrontDoor`, `BP_ClosetDoor`, the watering can | The Interact ability: is it close, can you see it, may you do that |
| 3 onward | Every `WBP_` screen: where things sit, how big, which color | The screens' parents: finding your pieces by name and filling them in |
| 4 | `BP_WallClock`, `BP_DayNight` | The Game Clock |
| 5 to 9 | `BP_Plant` (which model, what color, how droopy), `BP_GrowLamp` | Plant Growth. It's already written |
| 10 to 12 | `BP_TrimTray`, and how `BP_Scale` and `BP_Baggie` look | Cuts, grabs, what the scale reads, the bag's true weight |
| 14 to 19 | How the phone, the visitors and the cash jar look and move, and the phone's screens | Orders, haggling, cash and rent. The rules are already written |
| 20 and 21 | `BP_Mattress`, the fade to black, the day's summary screen | What is saved, and when |
| 22 | All the sounds, and how each nudge moves | When a nudge plays, and the captions for sounds |

## How the two meet

Your Blueprints and Claude's C++ touch in only five ways. Once you know them, you can read any Blueprint in the project.

| The meeting point | What it is | An example |
| --- | --- | --- |
| **A component** | A C++ part you add to your Blueprint, like a battery you clip in | **Plant Growth** on `BP_Plant` |
| **An event** | The C++ tells you something happened, and you decide what that looks like | **On Look Changed** |
| **A node** | You ask the C++ to do or tell something | **Add Water**, **Get Look** |
| **An interface** | A promise your Blueprint makes, so the C++ can use it without knowing what it is | `BPI_Usable`, on everything the E key works on |
| **A parent** | A C++ class your Blueprint is a kind of. It finds your pieces by their names | Every screen's parent, which looks for the [★ names](demo-screens/README.md) |

### See it in BP_Plant

Once you've done [build weeks 5 and 6](build-weeks/weeks-05-09.md#weeks-5-and-6-one-plant-that-changes-every-day), five minutes here make it clear.

1. In Unreal, press **Ctrl+Space** to open the Content Drawer. Open `FeloniousActivity`, then `Growing`, and double-click `BP_Plant`.
2. In the **Components** panel at the top left, click **Plant Growth**. That's Claude's part.
3. Look at **Details** on the right. **Strain** and **Rules** say which rows of the tables to use. There are no other numbers for the plant here, and that's on purpose.
4. Scroll down in Details to **Events**. These are the things Plant Growth can tell you.
5. In the **My Blueprint** panel at the bottom left, double-click **DrawPlant**. That's your part: it takes the plant's look and chooses a model and a size. It never decides how the plant is doing.
6. Hold the mouse over the **Add Water** node, or any other node of Plant Growth. The text that appears was written by Claude in the C++. If it's unclear, ask Claude to make it better.

**The line between them:** you could delete everything in `DrawPlant`, and the plant would still grow, ripen and be sold, invisibly. If deleting your Blueprint's drawing would change who gets paid, something is on the wrong side.

## The rules our Blueprints follow

Each one is there for a reason, and the first four cause most two-player bugs when they're forgotten.

1. **Change the game only on the server.** Anything that changes money, product or the plant comes after **Switch Has Authority → Authority**, or inside **On Used**, which only the server runs. Even in solo, your PC is the server.
2. **Tick Replicates** in **Class Defaults** on every prop that changes while playing. Without it, the other player never sees the change.
3. **Draw once, then listen.** On **Event BeginPlay**, draw the thing from **Get Look** (or **Get View**). Then draw it again each time **On Look Changed** fires. With only the second one, a player who joins sees nothing until something changes.
4. **No Event Tick.** It runs every frame, for every copy. For something that repeats, use **Set Timer by Event**. For something that moves, such as a door, use a **Timeline**.
5. **No numbers you'd tune.** An angle that fits a door to its frame is fine. A price or a speed isn't: it goes in `Data/`.
6. **No words a character says.** Those come from the story tables, so they can be translated. A short verb on a prompt, such as `Open`, is fine.
7. **Things you use have `BPI_Usable`.** Don't make the player's Blueprint **Cast To** each prop, or every new prop means changing the player.
8. **One function, one job,** named for what it does: `DrawPlant`, `UpdateHands`. If a graph no longer fits on your screen, select a part that belongs together, right-click it and choose **Collapse to Function**.
9. **A comment where it isn't obvious.** Select the nodes, press **C** and type why, not what.
10. **The eye icon only when copies differ.** Tick **Instance Editable** on a variable only if each placed copy needs its own value, such as which door has a chain.
11. **The name starts with `BP_`** (or `WBP_` for a screen), in the folder of its system. [Naming and folders](naming-and-folders.md) has the rest.

**One Blueprint, one branch.** Git can join two people's changes to a C++ file or a CSV. It can't do that with a Blueprint: you'd have to keep one version and lose the other. So don't change a Blueprint yourself while Claude is changing the same one through Unreal MCP, or on another branch. That's also a good reason to keep the rules in C++, where every change can be read and joined.

## When a Blueprint has outgrown itself

**It should move to C++ when:**

- you've pasted the same nodes into a third Blueprint;
- it adds up money, grams or time;
- it needs Event Tick, or a loop over many things;
- the two-player test shows different things in the two windows, and you've fixed it twice already;
- you want an [automatic test](tests-in-unreal.md) for it;
- you've stopped wanting to open it.

**It should move the other way when** you keep asking Claude to build again just to change a color, a sound or the timing of a fade. Ask for an event or a setting, and do that part yourself.

### How to move it

1. Make sure it works, and commit it. If it goes wrong, this is what you come back to.
2. Close the editor and ask Claude, with your Blueprint's name filled in:

   > `BP_Something` has a rule in it that belongs in C++ (docs/guides/blueprint-or-cpp.md). It decides (say what, in one sentence). Move only that into a C++ component I can add to the Blueprint, with an event for when it changes and a node to read it. Keep how it looks in my Blueprint. If a number is in there, put it in the right table. Write a test for the rule. Then tell me, click by click, which nodes to delete and what to connect instead.

3. Do the steps Claude gives you. Before you delete nodes, connect the new ones.
4. Test it as you did when it was new, with two players.
5. Commit it as one change: `tools: the … rule moves to C++`.

Don't move something just because C++ sounds more serious. A Blueprint that works, looks after one thing and never touches the rules is finished.

## Show Claude a Blueprint

Claude can read C++ and CSV files, but a Blueprint is a file only Unreal can open. There are three ways to show one.

**Copy the nodes as text.** The best way for "why doesn't this work?".

1. Open the Blueprint and click an empty spot in the graph.
2. Press **Ctrl+A** to select everything, or drag a box around the part you mean. Press **Ctrl+C**.
3. In Claude Code, type your question, then press **Ctrl+Shift+V**. It pastes as a long text that Claude can read. A very long one is easier as a file: open **Kate** (press **Meta**, type `Kate`, press **Enter**), press **Ctrl+V**, save it as `graph.txt` in your home folder, and tell Claude to read `~/graph.txt`.

**Take a picture.** Press **Print Screen**, choose the area, save it, and tell Claude where the file is. Zoom in until the pins' names can be read.

**Let Claude look for itself,** if you've set up [Unreal MCP](working-with-claude.md#claude-inside-the-editor). It's experimental, so ask it to *look and explain* before you ask it to change anything.

## If it doesn't work

| You see | Try |
| --- | --- |
| A component or node Claude made isn't in the search list | It isn't built yet. Close the editor, `bash Tools/build-editor.sh`, open it again. If the search box shows **Context Sensitive** ticked, untick it: the node may belong to something you haven't dragged from |
| Red nodes saying a function can't be found, after a build | Claude renamed something your Blueprint uses. Don't save. Close the editor and tell Claude: *"Keep the old name working, or give me the exact node to swap in."* |
| The same red nodes, but Claude says nothing was renamed | In the Blueprint's menu, click **File → Refresh All Nodes**, then **Compile** |
| A node has a small mark of a computer and a server, or says *Authority Only* | It only works on the server. Put it after **Switch Has Authority → Authority** |
| The node is there but does nothing | It's probably running on the client. Print something from the **Remote** pin of **Switch Has Authority** to see |
| *Accessed None* in the log | A variable that should hold something is empty. [More on this](build-weeks/when-it-doesnt-work.md#blueprints) |
| Git says **CONFLICT** for a `.uasset` | There are two versions of one Blueprint. [Choose which one to keep](saving-your-work.md#two-versions-of-the-same-unreal-file) |

## Check yourself

No editor needed. The answers are below.

1. You want the jar to look fuller as cash comes in. Where does each half go?
2. A friend says, "Just put the price in the Blueprint, it's quicker." What do you say?
3. The plant is right in your window and missing in the other. Which two of the rules do you check first?
4. You've pasted the same six nodes, which check that the player is close, into the sink, the pot and the scale. What now?

**Answers.** 1: How much cash there is, is C++. Which model or height shows it is your Blueprint. 2: It's a number you'll tune, so it goes in `Data/`, where a check catches mistakes and the browser prototype can try it too. 3: Rule 2 (**Replicates**), then rule 3 (draw once, then listen). 4: Ask Claude to put the check in C++ once. For the E key it already is: the Interact ability does it, so you may not need those nodes at all.

## What couldn't be confirmed

From memory or older pages, not from Epic's 5.9 pages: the **C** key for a comment, **Collapse to Function** in the right-click menu, **Context Sensitive** in the node search, the mark on server-only nodes, and that copied nodes paste as text (a [forum answer from 2015](https://forums.unrealengine.com/t/blueprints-text/49754), and it's how people share graphs online).

## Where this comes from

- This project's own rules: [CLAUDE.md](../../CLAUDE.md), the [multiplayer plan](../multiplayer.md) and the [build weeks](build-weeks/README.md#the-rules-every-week-follows).
- Epic, for 5.9, read in December 2026: [Blueprint or C++](https://dev.epicgames.com/documentation/unreal-engine/coding-in-unreal-engine-blueprint-vs-cplusplus?lang=en-US) (C++ makes the systems and Blueprints build on them; text is easier to compare and join; timers instead of Tick), [showing C++ to Blueprints](https://dev.epicgames.com/documentation/en-us/unreal-engine/exposing-cplusplus-to-blueprints-visual-scripting-in-unreal-engine) (changing a node without breaking the Blueprints that use it), [the Blueprint editor's menus](https://dev.epicgames.com/documentation/unreal-engine/menu-for-the-blueprints-visual-scripting-editor-in-unreal-engine), and [Unreal MCP](https://dev.epicgames.com/documentation/unreal-engine/unreal-mcp-in-unreal-editor).
