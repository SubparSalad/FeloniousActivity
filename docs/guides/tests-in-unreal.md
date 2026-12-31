# Tests inside Unreal

A test is a small program that checks one thing in your game and says pass or fail. Unreal can run them for you with one click or one command. This page says what's worth testing that way, how to run the tests that are already written, what to do when one goes red, and how to build one yourself.

> **Switched on and passing since 30 December 2026.** `bash Tools/test-unreal.sh` ran all 21 of them on the developer's PC. Two parts of this page were still written ahead and nobody has tried them: running the tests with clicks, and building your own.

**Once it's set up, this is all you need day to day:**

```fish
bash Tools/test-unreal.sh
```

## Who tests what

| What | Checks | How you run it | How long |
| --- | --- | --- | --- |
| **The simulation's tests** | The rules: how the plant grows, what a customer pays, what the save file holds. No Unreal needed | `bash Tools/test-sim.sh` | A minute or two |
| **Tests inside Unreal** (this page) | The joints between those rules and Unreal: the components, the imported tables, your Blueprints' settings and wires, a save that is written and loaded | `bash Tools/test-unreal.sh`, or **Tools → Test Automation** | A few minutes, mostly Unreal starting up |
| **You, playing** | Whether it feels good, looks right and makes sense. Two players side by side | [Testing your work](testing-your-work.md) | As long as it takes |

If a rule is wrong, the first kind should catch it. So the tests here don't check the rules again. They answer another question: *the rule is right, but did it reach the game?*

## The tests that are ready

They live in `Plugins/FeloniousSim/Source/FeloniousSimTests/`, and Claude keeps them up to date. You don't need to read them.

| Test | What it does | What it catches |
| --- | --- | --- |
| **Data: Imported tables match their CSV files** | Compares every table in `Content/FeloniousActivity` whose name starts with `DT_` with the CSV of the same name | You changed a number in the CSV and forgot to **Reimport**, or a table was imported under another name |
| **Pot: Grows for 100 in-game days** | Puts a pot of Northern Lights Auto in an empty test world and looks after it, hour by hour, for 100 days. (`Tools/test-sim.sh` does it for every strain) | The Plant Growth component losing hours, water or the lamp on the way to the rules |
| **Pot: Harvest fills the tray and empties the pot** | Cuts a ripe plant into a tray, then tries to cut a second one into the same tray | Product that disappears, is made twice, or is written over |
| **Door: Whoever is at the door when you quit stands there once when you play again** | Quits with a customer at the door, knocking, seeing it open or haggling, opens the game again (once with the hallway starting first, once with the money), and sells to them | A customer whose order is still open while nobody stands in the hallway, or who says hello twice |
| **Door: In weeks of quitting and playing again nobody at the door is missed or there twice** | Plays three weeks of customers in versions 1 and 3, quits every day or two with somebody at the door, and compares the hallway with the open orders after every step | A figure that is missing, there twice, or left behind after a sale, a goodbye or a night's sleep |
| **Phone: An order takes one answer and its card shows it** | Waits for three orders by text and answers them yes, no, and yes from outside the phone | A card that still shows its two buttons after the answer |
| **Phone: The texts are there as soon as the game is loaded** | Closes with an order nobody has answered, looks at the phone before a minute has passed, then does it again with a save from before the phone | An empty phone after loading, so the order can't be answered |
| **Phone: With nothing set by hand an order still arrives** | Puts the phone beside a money side that has no tables, as the game does, and waits for an order | A table the phone forgets to hand over, so no text ever comes |
| **Phone: A save from before the money carries on from its clock** | Loads a save that has a clock on day 20 and no money | Twenty days played at once, with every order missed |
| **Phone: A deleted run's texts stay out of the next run** | Deletes the save, lets the old level play on for two days, then starts the new run | Old texts on a new run's phone, or a **Continue** with no run behind it |
| **Phone: When the money can't be read the saved texts are left as they are** | Damages the cash in the save, then plays on over it | Texts lost because something else in the save was damaged |
| **Save: The lamp hangs where it was left** | Raises the lamp, closes, opens it again (once with the pot starting first, once with the lamp), and compares the plant with one whose lamp was raised once and then left alone | A lamp that drops back to its day-1 height on every load and burns a tall plant |
| **Save: The pot and the tray come back** | Grows half a plant, closes, opens it again (once with the lamp starting before the pot), ripens and harvests it, closes and opens once more | Anything that isn't saved, or comes back different |
| **Save: A renamed strain does not lose the plant** | Loads a save whose strain is missing from the table, then puts the name back | A save that gets overwritten because it couldn't be read |
| **Save: A game that was only opened and closed leaves nothing to continue** | Opens the save and closes it twice without starting a run | A **Continue** button with no run behind it |
| **Save: A run started since the game opened can be continued** | Starts a run in a game that had no save, asks whether there is a run to continue, and asks again after **Delete Save** | No **Continue** for the run you just played, so **New run** would delete it without asking |
| **Save: After a delete that could not finish the save still reads back what is saved next** | Blocks the save's fresh file while **Delete Save** runs, as a full disk would, then plays a new run and loads it again without closing | A new run that starts over on top of itself after a delete went wrong |
| **Save: A game that never closed comes back from its journal** | Grows a plant for 50 in-game hours, then opens a second game on the same save without closing the first, as after a crash | Changes that were never written to the journal, or can't be read back from it |
| **Save: A deleted save is not brought back by what plays on** | Deletes the save for a new run while the old pot is still growing in the open level, starts the new run's pot beside it, then closes and opens the game | A deleted run that comes back, or a new run that is written over, because something from the old run saved once more |
| **Save: A stand-in plant can't be harvested** | Renames a ripe plant's strain so the pot can't load it, grows the stand-in seed the pot shows instead, and tries to cut that | One plant giving two crops: the one in the save, and the stand-in's buds |
| **Save: A lamp number too big to save is refused** | Hands the pot a lamp in the trillions, then closes and opens the room | A pot that can never be loaded again after one bad lamp setting |
| **Save: A pot with a number too big to save keeps its last save** | Gives a ripe plant an hour of impossibly bright light, tries to harvest it, then closes and opens the room | A plant that is written down and can't be loaded again, buds cut from a plant the save still holds, or a prompt that isn't told and still offers the harvest |
| **Save: Buds with a number too big to save keep their last save** | Dries a harvest for an hour at an impossible speed, tries to take some, then closes and opens the room | Buds that are written down and can't be loaded again, or bagged while the save still holds them |
| **Save: A tray that couldn't load its buds says so** | Saves a harvest on the tray, renames the rules row so the tray can't load it, tries to hang another harvest there, then puts the name back | A tray that looks empty and takes a second harvest, which is lost when the first comes back |
| **Save: A pot and a tray that can't be read are left as they are** | Puts a plant and buds that no version can read in the save, plays on over them, then closes and opens the game | A new seed or an empty tray saved over something that could still be rescued |
| **Save: An order and its text are saved together** | Waits for the first customer to text, with a stand-in for the phone that saves the text when it hears of the order | A crash that keeps an order and loses its text |
| **Save: A harvest before the tray has started is refused** | Sends a harvest to a tray whose Begin Play hasn't run yet, with buds already saved in it | A harvest lost because the level was still starting: the new buds, or the ones saved in the tray |
| **Scale: An exact bag, a light one and a heavy one** | Weighs three bags by handfuls, pinches and crumbs, as a player would, and seals them | A scale that shows a light bag as light, buds that vanish between the pan and the bag, or a baggie used twice |
| **Scale: No bag without a baggie, and none of wet buds** | Tries to seal with the pan empty, with no baggies left and with buds that are still damp | A bag made from nothing |
| **Scale: Dust too light to weigh does not block the tray** | Tries to seal one crumb the scale can't show, then seals all but a trace of a small harvest | A tray that says it's full with nothing on it, so the next plant can't be cut |
| **Scale: Bags, baggies and the jar come back after a restart** | Seals bags from a jar, closes and opens the game, and weighs on | A restart that brings back sold buds, or loses a bag |

**They never touch the game you're playing.** While Unreal runs tests, the save goes to its own folder, `Saved/SaveGames/FeloniousTests`. Your run is in `Saved/SaveGames/Felonious`. The save tests check that first, and stop without writing anything if it isn't so.

**Levels made for tests never save at all.** In the editor, a level whose name starts with `L_Test_` starts fresh every time, even when you press Play in it yourself. So give every test level a name like that.

## Part 1: Switch the tests on

Nothing to do: this is done. The tests are in the project, and so is the **Functional Testing Editor** plugin, which adds the test window. If the editor was open while the change arrived, close it, run `bash Tools/build-editor.sh`, and open it again.

## Part 2: Run them with clicks

1. Click **Tools → Test Automation**. A window opens. If it has several tabs along the top, click **Automation**.
2. Wait until a list appears on the left. If it says it's looking for sessions, click the line with your PC's name.
3. Click the search box above the list and type `FeloniousActivity`. The list shrinks to our tests, under **FeloniousActivity**, with **Data**, **Door**, **Phone**, **Pot** and **Save** below it. Click the small arrows to open them.
4. Tick the box next to **FeloniousActivity**. That ticks everything below it.
5. Click **Start Tests** at the top.
6. Watch the bars beside the names fill in. **Green** is a pass. **Red** is a fail. **Yellow** or orange usually means it passed with a warning.
7. Click a test to read what it said, in the panel below the list.

Don't press Play or change the level while they run.

## Part 3: Run them with one command

This starts Unreal without a window, runs the tests, and says how they went. It's the one to use before you push.

1. Save everything in Unreal (**Ctrl+Shift+S**). The command reads files from the disk, so anything you haven't saved isn't tested. Closing the editor is best, because two copies of Unreal need a lot of memory.
2. If the C++ changed since the last build, close the editor and run `bash Tools/build-editor.sh`. If you forget, the next command stops and says so, because it would test the old code.
3. In a terminal in the project's folder, run:

   ```fish
   bash Tools/test-unreal.sh
   ```

4. Wait for the list. A good one looks like this:

   ```text
     ✓ FeloniousActivity.Data.Imported tables match their CSV files
     ✓ FeloniousActivity.Door.In weeks of quitting and playing again nobody at the door is missed or there twice
     ✓ FeloniousActivity.Door.Whoever is at the door when you quit stands there once when you play again
     ✓ FeloniousActivity.Phone.A save from before the money carries on from its clock
   ✓ FeloniousActivity.Phone.A deleted run's texts stay out of the next run
     ✓ FeloniousActivity.Phone.An order takes one answer and its card shows it
     ✓ FeloniousActivity.Phone.The texts are there as soon as the game is loaded
     ✓ FeloniousActivity.Phone.When the money can't be read the saved texts are left as they are
   ✓ FeloniousActivity.Phone.With nothing set by hand an order still arrives
     ✓ FeloniousActivity.Pot.Grows for 100 in-game days
     ✓ FeloniousActivity.Pot.Harvest fills the tray and empties the pot
     ✓ FeloniousActivity.Save.A deleted save is not brought back by what plays on
     ✓ FeloniousActivity.Save.A game that never closed comes back from its journal
     ✓ FeloniousActivity.Save.A game that was only opened and closed leaves nothing to continue
     ✓ FeloniousActivity.Save.A harvest before the tray has started is refused
     ✓ FeloniousActivity.Save.A lamp number too big to save is refused
     ✓ FeloniousActivity.Save.A pot and a tray that can't be read are left as they are
     ✓ FeloniousActivity.Save.A pot with a number too big to save keeps its last save
     ✓ FeloniousActivity.Save.A renamed strain does not lose the plant
     ✓ FeloniousActivity.Save.A run started since the game opened can be continued
     ✓ FeloniousActivity.Save.A stand-in plant can't be harvested
     ✓ FeloniousActivity.Save.A tray that couldn't load its buds says so
     ✓ FeloniousActivity.Save.After a delete that could not finish the save still reads back what is saved next
     ✓ FeloniousActivity.Save.An order and its text are saved together
     ✓ FeloniousActivity.Save.Buds with a number too big to save keep their last save
     ✓ FeloniousActivity.Save.The lamp hangs where it was left
     ✓ FeloniousActivity.Save.The pot and the tray come back

   All 25 tests passed.
   ```

It only says that when every test in the code really ran. A test that was skipped, didn't finish, or passed while something logged an error gets a ✗ too.

To run only some, give it the start of their names: `bash Tools/test-unreal.sh FeloniousActivity.Save`

## Part 4: See one go red

Never trust a test you've only seen pass. Break something small on purpose, once, and watch it notice.

1. In VS Code, open `Data/Core/DT_GameRules.csv`.
2. Find the row that starts with `VersionOne`. Its `RealMinutesPerGameDay` is `15`. Change it to `16` and press **Ctrl+S**. Don't reimport anything in Unreal.
3. Run `bash Tools/test-unreal.sh FeloniousActivity.Data`
4. It should go red and say:

   ```text
     ✗ FeloniousActivity.Data.Imported tables match their CSV files: failed
         DT_GameRules, row VersionOne: RealMinutesPerGameDay isn't the same as in the CSV. Right-click the table and choose Reimport.
   ```

5. Press **Ctrl+Z** in VS Code until it says `15` again, press **Ctrl+S**, and run the same command. Green.

Do the same with every new test. When Claude writes one, ask: *"Break the thing it checks, show me the test fails, and put it back."*

## When a test is red

1. **Read the sentence under the ✗.** Our tests say what they expected in plain words, and often what to do.
2. **If it's about a table,** reimport it: in the Content Drawer (**Ctrl+Space**), open `FeloniousActivity/Data`, right-click the table, click **Reimport**, then **Ctrl+Shift+S**.
3. **Ask yourself what you changed** since the last green run. `git diff --stat` lists the files.
4. **Give it to Claude,** with the sentence and what you changed:

   > This test is red: (paste the lines). Since it was last green I changed (say what). Find out whether the game or the test is wrong before changing either, and tell me which.

**Don't let anyone make it green by changing the test,** Claude included, unless you decided that the game should now behave differently. A test that is changed to fit the bug is worse than no test, because it says all is well.

**A red line that isn't about your change.** Unreal fails a test when *anything* writes an error to the log while it runs, even something unrelated. The message says who complained. It's still worth fixing: an error in the log is rarely nothing.

## What to test, week by week

Ask for a test when a feature is finished and you've played it, in the same branch. One or two for each feature is plenty. Every prompt here ends the same way: *"Name it under FeloniousActivity, break the feature once to show me the test fails, and put it back."*

| Build week | Ask Claude for a test that… |
| --- | --- |
| 1 | Nothing new. Switch on the ones above |
| 4: the clock | skips 8 hours and counts that **On Hour Passed** fired 8 times, in order. The week's own prompt already asks for it |
| 5 and 6: the plant | checks how your Blueprints are set up ([the prompt is below](#the-test-that-checks-your-blueprints)). Then build [your own test](#part-5-build-one-yourself), the pot that draws its plant |
| 9: the lamp | spawns `BP_Plant` and `BP_GrowLamp`, moves the lamp down its chain, and checks the pot is told the new height |
| 10: harvest | cuts a ripe `BP_Plant` with the real cutting code, and checks `BP_TrimTray` holds the buds and the pot is empty |
| 11 and 12: the bags | seals a bag the scale rounded, and checks the bag remembers its true weight and one baggie is gone |
| 14 to 18: selling | plays a week with the Economy component's own clock, and checks the cash at the end is the cash at the start, plus every sale, minus every bill |
| 19: rent | empties the jar before rent is due, and checks the run ends once and nothing sells after it |
| 20 and 21: saving | saves, closes and opens again, in a test room like the ready save tests use, and checks the clock, jar, bags and name are the same. Save tests are the ones worth the most: a lost evening is the bug players don't forgive |
| 27 to 29: heat | makes one sale and leaves the closet open for an hour, and checks the Heat component has a mark for each, and none on the `VersionOne` preset |
| 31 to 33: the hallway | runs Doreen's timetable for a day, and checks she's never in two places and always ends up at home |
| 36 and 37: hiding | puts a bag in every hiding spot and one on the table, and checks **What's In Sight** finds only the one on the table |
| 44: the case | gives one player ten smell complaints and checks there's no warrant, then three sales to an undercover buyer and checks there is one, and that a client can't read either |
| 46: the search | serves the same saved warrant twice, and checks both find the same things and that what's gone from the room is what the report says |
| 49 to 52: the arrest | arrests a player with nothing in the jar, plays the week on day work, and checks they have a room and no money appeared from nowhere |

**Test what must always be true, not today's numbers.** "The jar adds up" stays true forever. "Lenny pays $67" goes red the first time you tune a price in weeks 23 to 26, and a test that cries wolf gets ignored.

### The test that checks your Blueprints

A tick box that got unticked is the most common thing that breaks in a Blueprint, and nothing warns you. Ask for this one at the end of weeks 5 and 6, and let it grow as you add Blueprints:

> Write an automation test called `FeloniousActivity.Blueprints.Set up right` in the FeloniousSimTests module. It loads the Blueprints we have so far from Content/FeloniousActivity (skip the ones that don't exist yet: BP_Plant, BP_GrowLamp, BP_TrimTray, BP_GameState, BP_GameMode) and checks how they are set up, without opening a level. BP_Plant, BP_GrowLamp and BP_TrimTray have Replicates on. Plant Growth has a Strain row and a Rules row that exist in their tables. Run Own Clock is off on every component that has it. No two components that save have the same Save Id. BP_GameMode uses BP_GameState. For each problem, say the Blueprint, the setting and what to click to fix it. Then untick Replicates on a copy to show me the test fails, and delete the copy.

### What to leave to people

- **How it feels.** Whether pouring is satisfying, the room is cozy, the knock makes you jump.
- **How it looks,** past "is the right model showing".
- **Two players.** A script of its own does that: `bash Tools/two-player-test.sh` hosts the studio with no window, joins it with a second game and checks that the whole room came along. The second player also carries the watering can, and the script checks that both games agree who holds it and where it stands. Then they carry the stash jar to the table, weigh 3.5 g and seal it, and the test checks that their game never hears what the bag truly weighs. Last, they sell that bag to Kai through the front door. All the while the host has the pause menu open, which must not stop the room, and each player keeps their own settings. To see it with your own eyes, use [two windows side by side](testing-your-work.md#testing-with-two-players).
- **A real window.** The other tests leave the window alone. `bash Tools/window-test.sh` changes its size and mode, drags its edge and starts the game again, on a screen that doesn't exist, so nothing opens on yours. It needs KDE.
- **Anything you'll throw away next week.** Test it when it stays.

## Part 5: Build one yourself

This one is made with Blueprint nodes, and it checks something the ready tests can't: that **your** `DrawPlant` function really shows the right model. Do it at the end of build weeks 5 and 6. It takes about half an hour.

The idea: a small level with one pot in it. The test lets a day pass at once and looks at which model the pot shows. After 24 hours, Northern Lights Auto is past its seedling and hasn't started to flower, so it has to be `SM_Plant_Vegetative`.

### Make the level

1. Click **File → New Level**. Choose **Basic** and click **Create**.
2. Press **Ctrl+S**. In the window, open `Content/FeloniousActivity/Maps`, type the name `L_Test_Pot` and click **Save**. Type it exactly like that: the `L_Test_` at the start is what keeps this level away from your save.
3. Click **Window → World Settings**. A panel opens on the right. Under **Game Mode**, set **GameMode Override** to **GameModeBase**. That's Unreal's own plain game mode: no clock, no money and no save, so nothing but your test touches the pot.
4. Press **Ctrl+Space**, open `FeloniousActivity/Growing`, and drag `BP_Plant` into the level.
5. Click the pot. In **Details**, click its **Plant Growth** component. Tick **Start Planted**, so it doesn't wait for a seed packet. Check that **Run Own Clock** is **not** ticked. These changes are only for this one pot, not for `BP_Plant`.

   In week 20 you'll tick **Save And Load** on `BP_Plant` itself, and this pot will follow. That's fine: a level whose name starts with `L_Test_` never saves, so the pot still starts from a seed each time and your own run is safe.

### Add the test

1. Click **Window → Place Actors**. In its search box, type `Functional Test`. Drag **Functional Test** into the level, next to the pot.
2. Keep it selected. In **Details**, search `Time Limit` and set it to `30`. If something gets stuck, the test then fails after 30 seconds instead of waiting forever.
3. In the toolbar at the top, click the Blueprints button (its picture is a few joined boxes) and choose **Open Level Blueprint**. It opens in a new tab.
4. **The start.** Go back to the level's tab, click the Functional Test once so it's selected, and return to the Level Blueprint. Right-click an empty spot, type `On Test Start`, and pick **Add On Test Start** for your Functional Test. A red event node appears.
5. **The pot.** In the level's tab, click the pot. In the Level Blueprint, right-click an empty spot and pick **Create a Reference to BP_Plant**.
6. **A day passes.** Drag from the pot's blue pin, type `Plant Growth`, and pick **Get Plant Growth**. Drag from that, type `Advance Game Hours`, and pick it. Set **Hours** to `24`. Drag a white wire from **On Test Start** to it.
7. **What the pot shows.** Drag from the pot's blue pin again, type `Plant Mesh`, and pick **Get Plant Mesh**. Drag from that, type `Get Static Mesh`, and pick it.
8. **The check.** Go to the level's tab and click the Functional Test. In the Level Blueprint, right-click and pick **Create a Reference to Functional Test**. Drag from it, type `Assert Equal Object`, and pick **Assert Equal (Object)**. Then:
   - Connect the white pin from **Advance Game Hours**.
   - **Actual:** the wire from **Get Static Mesh**.
   - **Expected:** click the box and pick `SM_Plant_Vegetative`. If there's no box to click, press **Ctrl+Space**, drag `SM_Plant_Vegetative` into the graph, and connect that.
   - **What:** type `The model after a day`.
9. **The end.** Drag from the Functional Test reference, type `Finish Test`, and pick it. Set **Test Result** to **Succeeded**, and connect its white pin after the check. A test that never reaches **Finish Test** runs until its time limit and fails.
10. Click **Compile**, then press **Ctrl+S** in both tabs.

### Run it, then break it

1. Open **Tools → Test Automation**, click **Refresh Tests**, and search `L_Test_Pot`. It should be under **Project → Functional Tests**.
2. Tick it and click **Start Tests**. Unreal opens the level, plays it for a moment, and shows green.
3. **Now see it go red.** In the Level Blueprint, change **Hours** from `24` to `10`, compile, save, and run it again. After 10 hours it's still a seedling, so the check fails and says which model it found. If it passes anyway, the check isn't connected.
4. Put it back to `24`, compile, save, and run it once more. Green.

From now on, if someone changes `DrawPlant` and the plant stops changing its model, this test says so. Run it from the window: `Tools/test-unreal.sh` only runs tests whose names start with **FeloniousActivity**.

**Commit:** `tools: a test that the pot shows the right plant`

## If it doesn't work

| You see | Try |
| --- | --- |
| **Test Automation** isn't in the **Tools** menu | The **Functional Testing Editor** plugin isn't on, or the editor wasn't restarted ([Part 1](#part-1-switch-the-tests-on)) |
| The list is empty | Click **Refresh Tests** and wait a few seconds. If it lists sessions, click the one with your PC's name |
| No `FeloniousActivity` in the list, or *Unreal found no test whose name starts with…* | The test module isn't on or isn't built. Ask Claude: *"Is FeloniousSimTests in FeloniousSim.uplugin, and did the last build include it?"* |
| *Can't find Unreal Engine at…* | [Unreal isn't found](first-build.md#unreal-isnt-found-or-permission-denied) |
| *The C++ has changed since the last build*, or *The game hasn't been built with Tools/build-editor.sh yet* | Close the editor, run `bash Tools/build-editor.sh`, then the tests again. After you switch branches or pull, this is normal |
| *It's in the code, but Unreal didn't run it* | The test is new and its module isn't on or isn't built, or Unreal stopped halfway. Build and run again. If it stays, give Claude `Saved/TestResults/unreal.log` |
| *No CSV in Data/ has this name* | The table was imported under another name, or its CSV was renamed. Right-click the table → **Rename** to match the CSV |
| *Cannot find Property for column…*, or another message about a column | The CSV has a column the game's C++ doesn't know yet, so Unreal leaves it out. Tell Claude the column's name |
| *Unreal stopped before it finished the tests* | Read the lines under it. *Missing or built with a different version* means the C++ changed: run `bash Tools/build-editor.sh`. Anything else: give Claude `Saved/TestResults/unreal.log` |
| It has printed nothing for ten minutes | The first run can be slow while Unreal prepares its files. After ten minutes, press **Ctrl+C**, run the tests in the window instead, and tell Claude |
| The Data test says *DT_GameRules is imported* was expected | The tables aren't in `Content/FeloniousActivity/Data` yet, or have other names ([week 1, part 4](build-weeks/weeks-01-04.md#part-4-wire-in-the-data-tables)) |
| A Save test says *The save folder is the tests' own* was expected | Unreal didn't say it was testing, so the test stopped before writing anything. Your save is fine. Tell Claude: the check in `USaveGameSubsystem::GetSaveFolder` needs another way to know |
| Your own test: **Advance Game Hours** does nothing | Plant Growth's **Start Planted** isn't ticked on this pot, or its **Strain** and **Rules** are empty |
| Your own test: it fails after 30 seconds | A white wire is missing somewhere between **On Test Start** and **Finish Test** |
| Your own test: it isn't in the list | Save the level (**Ctrl+S**), then click **Refresh Tests** |

## Done when

- [ ] **Tools → Test Automation** shows the **FeloniousActivity** tests from the table above, all green
- [ ] `bash Tools/test-unreal.sh` ends with *All … tests passed*
- [ ] You've seen the Data test go red and green again
- [ ] After weeks 5 and 6: your own pot test passes, and went red with 10 hours

## What couldn't be confirmed

These come from older pages, forum answers or memory, because Epic's 5.9 pages don't say. Check them first if something doesn't match:

- the exact wording and place of buttons in the Test Automation window (**Refresh Tests**, the session list, the colors), and that a level's test sits under **Project → Functional Tests**;
- the names of the nodes in Part 5, and that a failed **Assert** still fails the test when **Finish Test** says **Succeeded**. Step 3 of *Run it, then break it* shows you;
- that `GIsAutomationTesting`, the switch the save uses to pick the tests' folder, still exists in 5.9. If it's gone, the plugin's first build stops at that name, and Claude finds what to do in [the stand-ins' list](../../Tools/unreal-stubs/README.md#what-it-cant-see). If it's there but never switches on, the save tests refuse to run;
- that a level's name still contains `L_Test_` while it plays. Unreal puts its own letters in front of it. If this is wrong, a test level saves like any other. [Week 20](build-weeks/weeks-19-22.md#part-2-turn-on-saving-for-the-pot-the-tray-and-the-money) has you look once, before there's a run worth losing;
- that `bElevateLogWarningsToErrors` is what makes a warning fail a test. The name comes from Epic's answer on the forum. Without it, the renamed-strain and stand-in plant tests may go red over a warning about the missing row, and the save tests over one about more than 20 separate saves in one frame (a whole test runs in one);
- that errors a test expects (the renamed strain) aren't listed as errors in the results file. If they are, that test shows a ✗ with *Unreal calls it a pass, but it logged an error*. Tell Claude;
- the flags `Tools/test-unreal.sh` uses to start Unreal without a window (`-unattended -nopause -nosplash -nullrhi -nosound -stdout`), and what running the tests that way costs in minutes on your PC.

## Where this comes from

Epic's pages for Unreal 5.9 unless it says otherwise, read in December 2026:

- [Run automation tests](https://dev.epicgames.com/documentation/unreal-engine/run-automation-tests-in-unreal-engine): the plugin, the window and the command line
- [Review test results](https://dev.epicgames.com/documentation/en-us/unreal-engine/review-test-results-in-unreal-engine): the results file that `Tools/test-unreal.sh` reads
- [Write C++ tests](https://dev.epicgames.com/documentation/unreal-engine/write-cplusplus-tests-in-unreal-engine) and [the automation test framework](https://dev.epicgames.com/documentation/unreal-engine/automation-test-framework-in-unreal-engine): where tests go, and leaving no files behind
- [CQTest](https://dev.epicgames.com/documentation/unreal-engine/cqtest-test-framework-for-unreal-engine): the small test world the pot and save tests use
- [Functional testing](https://dev.epicgames.com/documentation/unreal-engine/functional-testing-in-unreal-engine?lang=en-US): tests in a level, and [its list of checks](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/FunctionalTest) (5.8)
- [An error in the log fails the test](https://forums.unrealengine.com/t/blueprint-functional-tests-force-pass-fail-via-finish-test/2675311), an answer from Epic on the forum
