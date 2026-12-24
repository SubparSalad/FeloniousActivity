# Build weeks 19 to 22: rent, the end of the day, saving and sounds

**By the end of week 22** the week has a shape: rent comes out of the jar every seventh day, and a short jar ends the run. You end each day on the mattress, see what the day earned, and wake to a game that has saved itself, crash-proof. And every action you do with your hands makes a sound. With that, version one has everything it needs for the tuning week and the fun check.

These steps were written ahead, without an editor to test them in. See [the note on the index page](README.md).

[← Weeks 14 to 18](weeks-14-18.md) · [Build weeks](README.md) · [Weeks 23 to 26 →](weeks-23-26.md)

---

## Week 19: Weekly rent

*Idea #275.*

**Goal:** rent is due every 7 in-game days. The phone reminds you the day before, and it's paid from the jar. With too little cash, a plain eviction screen ends the run. The amount comes from a data table.

**Before you start:** weeks 14 to 18 are merged. Branch `mcp/weekly-rent`.

### How rent works

The Economy component already does it, from the `Rent` row of `DT_Bills`: $160, due at the end of day 7 and every 7 days after. On the morning of day 6 it sends a **Rent Reminder** event (line `RentReminder`, from the landlord, Mr. Pruitt). When day 7 ends it takes the rent from the jar (**Bill Paid**, line `RentTaken`), or, if the jar is short, sends **Bill Missed** and then **Evicted** (line `EvictedPlain`). Version one evicts on the spot: `EvictionDaysLate` is 0 in `DT_GameRules`. After that, the run is over and no more events come.

### Part 1: The reminder and the rent on the phone

1. Ask Claude to write **Rent Reminder** and **Bill Paid** into the phone log from week 14, as texts from Mr. Pruitt with the event's **Line** (`RentReminder`, `RentTaken`) and **Channel** `Text`. Like every entry they keep the row name and the raw rent and day, and each PC fills in `{Rent}` and `{RentDay}`. They show in their own thread, under the contact name from `DT_Characters` (MGMT).
2. Check `WBP_PhoneThread` shows MGMT's texts like anyone else's. Mr. Pruitt writes in capitals, so for his bubbles set the text's **Transform Policy** to **To Upper**: otherwise the filled-in day says "Sunday" in the middle of the shouting. The phone wiggles for these texts too.
3. There's no rent countdown on the phone or the screen: the room is the interface. The welcome note says the rent and the day, and from week 20 the day's summary shows the days left.

### Part 2: The eviction screen

1. Ask Claude:

   > Build week 19 of docs/guides/build-weeks, following docs/ui/README.md screen 12. When the economy sends Evicted, or a player's view says Evicted (a reload, or a player who wasn't listening), every player should see WBP_EndCard showing the rows of an ending one after another, starting with Narrator_EvictedPlain_01, and stop being able to act, and the server should stop the clock. Start over and Quit to title ask the server, which starts a fresh run: for now, reload the level with a server travel, which takes a second player along (a plain level load is a hard reset that drops them), and quit to the desktop until the title screen exists; from week 20 both also delete the save first. Make the widget's parts work and leave the layout to me.

2. **Lay out `WBP_EndCard`** from the [screen design's picture](../../ui/README.md#12-the-plain-eviction-screen), [piece by piece](../demo-screens/evicted.md): black, the line in big type (*EVICTED. Rent was due and the jar came up short…*), and **Start over** and **Quit to title**. It's a plain end screen on purpose; version 6's full eviction card and version 2's caught card reuse the same widget with more rows.

### Part 3: Test both ways

1. **Paying:** play with seed 1 and the 2-minute day, sell normally, and watch day 6's reminder and day 7's rent come out of the jar. In the plugin's seed 1 test, the jar ends day 7 at $206 after the $160.
2. **Short:** play again. On day 7, before midnight, press a server-side test key that calls Economy's **Debug Set Cash** with `0` (as in [week 18](weeks-14-18.md#week-18-the-cash-jar), in the server window). When day 7 ends: the eviction screen, in both windows. Press **Start over**.
3. **From data:** change `FixedAmountUSD` for `Rent` in `Data/Economy/DT_Bills.csv` to 100, check, reimport `DT_Bills`. The reminder and the rent now say $100. Put it back to 160.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| No reminder on day 6 | It comes in the morning, at wake-up. Did you skip past it with `fa.SkipHours`? The event still fires, so check the phone's message list rather than waiting for a wiggle |
| Rent never comes out | Rent is taken when day 7 *ends*, at midnight. Play past it |
| The eviction screen shows for the host only | Each player's own PC must open it, from the **Evicted** event or the view's **Evicted**. Tell Claude |
| After eviction, things still happen | The run is over in the economy, but the clock or the plant may still tick. Claude's change stops the clock: check it did |

**Done when:**

- [ ] On day 7 the rent comes out of the jar, and the phone reminded you the day before
- [ ] With too little cash, a plain eviction screen ends the run, in both windows
- [ ] The amount comes from `DT_Bills`: changing it there changes the game, with no code

**Commits:** `feature: rent comes out of the jar every week`, `feature: a plain eviction screen when the jar is short`, `feature: the landlord texts about the rent`.

---

## Weeks 20 and 21: End the day: summary, sleep and save

*Ideas #230 and #265, and #95: saves must never break.*

**Goal:** lie on the mattress to end the day. A summary shows money in and out, bags sold, product left and days to rent. The game saves, and the next morning starts. Saves record changes as they happen. This feature gets two weeks because a save must never break.

**Before you start:** week 19 is merged. Branch `mcp/sleep-and-save`.

### How the save works

[Saving.md](../../../Plugins/FeloniousSim/Saving.md) explains it in plain words. The short version: every part of the game writes its own section as it changes (the pot every in-game hour, the jar on every sale) into a journal, so a crash loses seconds. Sleeping tidies everything into one file. A save that can't be read is never overwritten. And tuning numbers are never saved: they come from the data tables, so a balance change reaches old saves.

The pot, the tray and the economy can already save themselves: each component has a **Save And Load** tick box. The clock, the product's name, the bags, the scale and the starter kit's seeds and baggies have their save sections written and tested, and this week connects them to the real props. Since [week 14](weeks-14-18.md#part-3-ask-claude-for-the-phones-plumbing) the phone's texts are saved with the economy. The soil in the pot still needs a section of its own. The lamp needs none: its height is saved with the pot, and since [week 9](weeks-05-09.md#part-2-build-bp_growlamp) the lamp asks the pot for it when the game starts.

### Part 1: Ask Claude for the rest of the save

1. Paste:

   > Build weeks 20 and 21 of docs/guides/build-weeks. Follow Plugins/FeloniousSim/Saving.md and its rules. Connect the save sections that are already written to the real game: the clock (2), the product's name (20), the seed packet and the baggie pack (21), the sealed bags with their true weights and report cards (22), the scale (23), and the day's notes with the phone's light (3, written whenever DaySim changes them; a save without it gets SaveSim::DayWhenMissing, and after loading, SaveSim::DayFitsClock checks the saved day against the clock). Then add a new section for whether the pot has soil (bHasSoil on BP_Plant), with its read and write functions, version, tests, and a new fixture folder. A sale must save cash in and bag out as one action. Then build sleeping as docs/multiplayer.md and docs/ui/README.md screen 8 describe it: holding E on BP_Mattress lies down; the night passes only when every player is lying down, and the screen says how many are; the server runs every skipped hour in order through midnight to wake-up, so the economy's day ends; the save is written; the host wakes at the Host start, facing the closet; and every player sees WBP_DaySummary, filled once from the view's Last Day when that shows the day that just ended (not at the Day Ended event, which a guest's PC gets before that view), with the two narrator lines the server picked (the money line, and the plant line from the pot's state at bedtime, in the orders screen 8 gives), and Saved shown once the save is written and Wake up waiting until then (a guest's PC can't see the host's save, so the server tells every player with a replicated flag). If the night can't be saved, the save's problem row shows there in red and Wake up works anyway. Anyone still up at 2 a.m. falls asleep where they stand, and the night runs the same way: read that hour from PassOutHour in the preset's row of DT_GameRules, where it already is. The rules for the night and the two lines are in the plugin's Day/DayModel.h, which the browser prototype calls too: PassesOut, NextMorning and SleepUntil for the night, TakePlantLine at bedtime and MoneyLine in the morning, and NextDay for the new day's notes. Its top comment gives the order. Also the title screen from screen 9 (L_Title and WBP_TitleMenu, with Continue only when a save exists, read without loading the run) and the settings save from docs/demo/settings-and-accessibility.md (SG_Settings in the slot Settings, kept apart from the run's save: a Map called Values from a setting's row name to its value as text, a Map called HintsSeen that counts first-use hints, and a Get Setting function on the game instance that falls back to DefaultValue in Data/UI/DT_Settings.csv). Make the widgets' parts work and leave their layout to me. Explain what's left for me.

2. Expect this to take most of the first week. Read Claude's plan carefully: ask what happens if the power goes out during a sale, and during a night's sleep. Both answers should be "nothing is lost or doubled".

### Part 2: Turn on saving for the pot, the tray and the money

These steps are from [Saving.md](../../../Plugins/FeloniousSim/Saving.md#switch-it-on-in-unreal-build-week-20).

1. Open `BP_Plant`, select **Plant Growth**, and under **Plant → Save** tick **Save And Load**. Leave **Save Id** empty for the one pot. (If you ever have two pots, each needs its own Save Id.)
2. Open `BP_TrimTray`, select **Product Batch**, tick **Save And Load**, and set **Rules Table** to `DT_PlantRules`.
3. Open `BP_GameState`, select **Economy**, and under **Economy → Save** tick **Save And Load**. The jar, the orders, the rent and the phone's texts are always saved together.
4. **Check that your test level still doesn't save.** The pot in `L_Test_Pot`, from [weeks 5 and 6](../tests-in-unreal.md#part-5-build-one-yourself), now has the box ticked too, and the game is meant to ignore it there. Do this now, while there's no run to lose: open **Window → Output Log**, right-click in it and choose **Clear Log**. Open `L_Test_Pot`, press **Play**, count to five, and stop. Type `Save:` in the log's search box. Nothing should be listed. If something is, don't press Play in that level again, and tell Claude what it says.

### Part 3: The mattress and the summary

1. Make `BP_Mattress` in `Environment/Studio`: the mattress gray box from [session 13](../first-month/week-3.md#session-13-door-window-closet-and-furniture) as its mesh, and **BPI_Usable**. Claude's code does the sleeping; your **Get Use Prompt** returns **Action** `HoldInteract`, so the HUD shows a ring that fills while E is held. Its **Verb** comes from **Screen Text**: the row `Verb_Sleep` (*Sleep*) from 10 p.m. (`NightStartHour` in `DT_GameRules`) until you wake (`WakeUpHour`), and `Verb_SleepEarly` (*Sleep until morning*) the rest of the day. The hour is the Game Clock's **Get Hour Of Day**, which every PC can read, and both hours come from the `DT_GameRules` row, never typed into the Blueprint. So at 1 a.m. it still says `Sleep`. The two words teach that sleeping skips a quiet afternoon. Replace the plain mattress box in `L_Studio` with it.
2. **Lay out `WBP_DaySummary`** from the [screen design's picture](../../ui/README.md#8-end-of-the-day), [piece by piece](../demo-screens/end-of-the-day.md), with the numbers in two cards. From the Economy View's **Last Day**: the day number, **Money In USD**, **Money Out USD** (rent counts as money out), **Bags Sold**, **Grams Sold**, **Orders Texted**, **Customers Lost** and **Cash At End USD**. From Claude's additions: the product left (bags on the table and grams on the tray). From the view: **Rent USD** and **Days Until Rent**, as seven dots for the week. At the top, two Narrator lines that fit the day, from the line picker (**Speaker** `Narrator`, **Channel** `Summary`). Claude's code picks the situations on the server; you lay out two text blocks and hide the second when it's empty. The **money line** is the first that fits, in this order:

   | Order | The day | Situation |
   | --- | --- | --- |
   | 1 | Rent is due tomorrow, and the jar holds less than that | `Summary_RentTomorrow` |
   | | Rent is due tomorrow, and the jar holds enough | `Summary_RentTomorrowCovered` |
   | 2 | Rent was paid tonight | `Summary_RentPaid` |
   | 3 | A light bag was sold | `Summary_Shorted` |
   | 4 | No bags sold | `Summary_NoSales` |
   | 5 | Bags sold, but a customer was lost too | `Summary_MixedDay` |
   | 6 | Otherwise | `Summary_GoodDay` |
   | | On day 1, in place of 4 to 6 | `Summary_FirstDay` |

   The **plant line** only shows when something is wrong with the plant or it's ready, and names one thing, the most urgent:

   | Order | The plant at bedtime | Situation |
   | --- | --- | --- |
   | 1 | It died | `Summary_PlantDied` |
   | 2 | There isn't one | `Summary_NothingPlanted` |
   | 3 | It's ripe | `Summary_PlantReady` |
   | | It's past its best | `Summary_PlantPastBest` |
   | 4 | Its leaf tips burned today | `Summary_Burned` |
   | 5 | Its roots were soaked this morning, it was watered again today, and the pot and roots are still soaked | `Summary_Soggy` |
   | 6 | Its pot is drier than the comfort band | `Summary_Thirsty` |
   | 7 | It's stretching for a lamp that's too far away | `Summary_Stretching` |

   The no-sales and first-day lines talk about a living plant, so they stay off when the plant line is 1 or 2. If nobody went to bed, `Summary_PassedOut` shows first, above both. When a plant line shows, Claude's code also writes it in the [session log](../../playtest/session-log.md#who-writes-which-line), so a playtest's report can tell who looked at the plant without being told.

   At the bottom, **Saved** (shown once the save is written, or a red line that says why it couldn't be), **Wake up** (Enter or Space) and **Save and quit**. Fill it once, when it opens, and never update it while it's up.

3. **Lay out `WBP_TitleMenu`** in `L_Title` from [screen 9](../../ui/README.md#9-title-screen), [piece by piece](../demo-screens/title.md): Continue (only with a save, with its day and cash), New run (which asks first when there's a save, also one the game can't open, with the safe answer focused), Settings and Quit. Settings stays hidden until week 23. Point the eviction screen's **Quit to title** at it.
   - **A line for save trouble.** `SaveTrouble` is already a piece of [the title screen](../demo-screens/title.md) and of [the pause menu](../demo-screens/pause.md). Ask Claude to fill both when the menu opens: the Save Game Subsystem's **Get Problem Row** gives the name of a row such as `Save_Damaged`, and **Screen Text** gives its words. They show only when there is a problem, and go away by themselves once saving works again. On the pause menu, `SavedLine` hides while `SaveTrouble` shows. Without it a player never sees that their save is in trouble, because the red text you see in the editor most likely isn't drawn in a build for players.
   - **The pause menu.** Open `WBP_PauseMenu`. Click `SavedLine` and set **Visibility** to **Visible**. Click `QuitToTitle` and change its **Label** to `Quit to title`.
4. **The first-time hints.** Do [part 2 of the small words](../../ui/screen-text.md#part-2-hints-and-item-lines-weeks-20-and-21): a second line on the prompt until you've used a key once, and a caption the first time you pick something up. Its part 3, a line while the studio loads, is optional.
5. Version one's summary shows money, product and the plant line only. Heat and close calls join it in demo version 2.

### Part 4: Test the save

From [Saving.md's test steps](../../../Plugins/FeloniousSim/Saving.md#test-it-in-the-editor), extended to everything version one has. Use the 2-minute day.

1. **Start fresh:** with the editor closed, delete the folder `Saved/SaveGames/Felonious` in the repository. Open the editor and Play: the pot is empty, the jar has $60, it's 7 a.m. on day 1.
2. **Play a day:** plant, water, name a harvest if you have one, sell a bag. Raise the lamp three notches. Before you sleep, write down: the day, the time, the plant's stage and height, the lamp's height (press `~` and type `fa.Look`), the jar's cash, the tray's weight, each bag's true weight (all from the sim readout, in the server window), and the product's name.
3. **Sleep:** hold E on the mattress. The screen fades, the summary shows the day, and **Saved** appears before **Wake up** works. Press **Wake up**: it's 7 a.m. the next day. The Output Log shows the save being written. On a day you let the pot dry out, the second line is the thirsty one; on a day the plant is fine, there's no second line.
   Then stay up past 2 a.m. on another day: you fall asleep on the floor, and the summary says so first.
4. **Quit and come back:** press **Stop**, then **Play**. Everything you wrote down should be exactly as you left it, a night's growth later, and the lamp should hang where you raised it to, not back at 80 cm. The Output Log shows `Save: loaded`.
5. **Quit without sleeping:** play an hour, Stop, Play. Everything up to about the last in-game hour is still there.
6. **The crash test:** while playing, in another terminal, `pkill -9 UnrealEditor`. Open the editor again and Play: at most the last in-game hour is lost, and the jar and the bags agree (no sale is half there).
7. **After eviction:** get evicted (week 19), press **Start over**: the save is deleted and a fresh run starts with $60. The title screen then has no Continue.
8. **Two players:** only the server writes the save. Player 1 lies down: the night doesn't pass, and the screen says *1 of 2 asleep*. Player 2 lies down too: it does, and both see the same summary. Stop, Play again with two players: both windows show the restored game. Press **Start over** in the client window after an eviction: the host's save is the one deleted, once.
9. **Save and quit**, then start from `L_Title`: **Continue** shows the right day and loads it.
10. **When saving goes wrong.** Both tests lock a file or a folder, and the last command of each unlocks it again. Type them in a terminal, in the project's folder.
    - **A night that can't be saved:** while playing, type `chmod a-w Saved/SaveGames/Felonious`, then sleep. Where *Saved* belongs, a red line says the game can't save, and **Wake up** still works. Type `chmod u+w Saved/SaveGames/Felonious` and sleep again: *Saved* is back.
    - **A save that can't be opened:** press **Stop**. Type `chmod a-r Saved/SaveGames/Felonious/Run.fasave`, open `L_Title` and press **Play**. There's no Continue, and a red line says another program is using the save. Press **New run**: it asks first, and says any saved run will be deleted. Choose **Keep my run**, press **Stop**, type `chmod u+r Saved/SaveGames/Felonious/Run.fasave` and press **Play**: Continue is back.
11. **Close the editor fully, reopen, and repeat step 4.** This is the real test: a fresh start of the whole editor, not just of Play.
12. In a terminal, `bash Tools/test-sim.sh`: every save test passes, including the old fixture files, which must never be edited.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Everything starts fresh after Stop and Play | **Save And Load** isn't ticked, or the save couldn't be read. Look in the Output Log for `Save:` lines, and at the top left for a red message |
| A red message that the save can't be read, and it isn't overwritten | That's the safety rule working. Don't delete it: tell Claude the message and keep the files, so the bug can be found |
| The plant comes back but the jar doesn't | That section isn't saved yet, or isn't read at start. Tell Claude which part didn't come back |
| The lamp isn't where you left it after Stop and Play | **80 cm:** something in `BP_GrowLamp` sets the notch by itself on BeginPlay. Go through [week 9, Part 2, step 6](weeks-05-09.md#part-2-build-bp_growlamp) again: the only number that goes into **Set Notch** there comes from **Get Lamp Start Notch**. **90 cm:** `BP_Plant` still has its own **Set Lamp** from week 5. Delete it (step 8 there). **A little lower or higher each time:** the height sent to **Set Lamp** isn't the notch's own height (step 4 there). And check that **Save And Load** is ticked on the pot (Part 2, step 1) |
| The summary shows yesterday's numbers | **Last Day** is filled when the economy's day ends at midnight. The sleep must run the clock past midnight before showing the summary |
| Two players: the client restores but the host doesn't | Only the server reads the save. Tell Claude which window was wrong |
| Two players: the host's save goes back in time after the client's window closes | Something wrote the save from the client's copy of the game. The plugin refuses that, so tell Claude: a prop or a screen may be going around it |
| The night passes with only one player lying down | The sleep must wait for every player. Tell Claude |

**Done when:**

- [ ] After a day, a sleep and a quit, a fresh start of the editor shows the plant, lamp, jar, product, name and day exactly as you left them
- [ ] The summary shows money in and out, bags sold, product left and days to rent, its money line fits the day, a dry plant gets the thirsty line, and **Saved** shows before **Wake up** works
- [ ] When the night can't be saved, a red line says so and **Wake up** still works, and **New run** never deletes a save without asking
- [ ] With two players, the night passes only when both lie down, and both see the same summary
- [ ] Staying up past 2 a.m. ends the day with the passed-out line
- [ ] After **Save and quit** and a restart, **Continue** on the title screen brings back the same day
- [ ] A hard crash loses at most the last in-game hour, and never doubles cash or product
- [ ] Every save test in `bash Tools/test-sim.sh` passes
- [ ] (From week 13) The product's name survives the restart

**Commits:** `feature: save the clock, the money, the bags and the name as they change`, `feature: sleep on the mattress to end the day`, `feature: an end-of-day summary`, `feature: a title screen with Continue`, plus Claude's save tests as `tools:` commits.

---

## Week 22: Satisfying sounds

*Idea #277.*

**Goal:** placeholder sounds for the phone buzz, pouring, snipping, the scale, the bag seal, the knock and counting cash. Played with the sound off, the loop should feel flatter than with it on. At the end of the week, the room also nudges a new player who gets stuck.

**Before you start:** weeks 20 and 21 are merged. Branch `mcp/sounds`.

### Part 1: Bring in the sounds

The 49 placeholder sounds were made by `Tools/make-placeholder-sounds.py` and are listed in [SourceArt/README.md](../../../SourceArt/README.md#version-ones-asset-list): 30 for the main actions, each with the feature it's for, and 19 for [the first ten minutes](../../../SourceArt/README.md#sounds-for-the-first-ten-minutes).

1. Drag each WAV from `SourceArt/` into the matching Content folder: `UI/` for the phone, `Growing/` for the pot, the lamp's chain and snipping, `Products/` for the scale and bags, `Environment/Studio/` for the knocks and the doors, `Economy/` for cash, and `Characters/Player/` for the yawns.
2. Click each one's play button in the Content Drawer. Each should start and end cleanly, and all should be about equally loud.
3. Open `SW_PourWater_Loop` and tick **Looping**.
4. **MetaSounds for sounds with takes,** so repeats don't grate (from [SourceArt/README.md](../../../SourceArt/README.md#importing-into-unreal)): right-click → **Audio → MetaSound Source**. Inside, add a **Random Get (WaveAsset:Array)** node holding the takes, feed it into a **Wave Player (Mono)**, and connect that to the output. Make one each:

   | MetaSound | Takes |
   | --- | --- |
   | `MS_PhoneBuzz` | `SW_PhoneBuzz_01` to `_03` |
   | `MS_Snip` | `SW_Snip_01` to `_04` |
   | `MS_ScaleTap` | `SW_Scale_Tap_01` to `_03` |
   | `MS_BagSeal` | `SW_BagSeal_01` to `_03` |
   | `MS_Knock_Lenny`, `MS_Knock_Kai`, `MS_Knock_Nadia`, `MS_Knock_Generic` | each one's `_01` and `_02` |
   | `MS_CashTake` | `SW_CashTake_01`, `_02` |
   | `MS_CashCount` | `SW_CashCount_01` to `_03` |
   | `MS_SeedPat` | `SW_SeedPat_01`, `_02` |
   | `MS_LampChain` | `SW_LampChain_Notch_01`, `_02` |
   | `MS_DoorRattle` | `SW_FrontDoor_Rattle_01`, `_02` |
   | `MS_Yawn` | `SW_Yawn_01`, `_02` |

5. **Sound from where it happens:** right-click → **Audio → Sound Attenuation**, `ATT_Room`, with a falloff of about 800 cm, so a knock sounds like it's at the door. Set it on each MetaSound.
6. **Give each sound a group,** so the volume sliders in week 23 have something to turn. Right-click → **Audio → Classes → Sound Class**, and make `SC_Master`, then `SC_Music`, `SC_Background`, `SC_Effects`, `SC_Cues` and `SC_Voices`. Open `SC_Master` and add the other five as its **Child Classes**. Then set **Sound Class** on every MetaSound and sound wave:

   | Sound Class | What goes in it |
   | --- | --- |
   | `SC_Cues` | Only the sounds that want an answer: `MS_PhoneBuzz` and the four `MS_Knock_…` |
   | `SC_Effects` | Everything you do with your hands: soil, seeds, pouring, the lamp's chain, snipping, the scale, sealing, cash, doors. The sprout and the nudges too |
   | `SC_Background`, `SC_Music` | The lamp's hum, the building, the street and 4C's record, when you do Part 6 |
   | `SC_Voices` | Empty until version 3 |

   Keep `SC_Cues` that short. A player may turn everything else down and leave only it on.

### Part 2: Ask Claude for the hooks you can't reach

1. Paste:

   > Build week 22 of docs/guides/build-weeks. I'm adding sounds in Blueprints. Give every PC an event when a player starts and stops pouring, each trim cut, each grab on the scale and when the reading settles, each bag sealed, and each notch BP_GrowLamp moves. BP_Plant also needs one each time a pour runs past full, soil goes in, a seed is planted and a plant sprouts; if the water looks from docs/level/room-effects.md already gave it the first of those, use that one. All of these fire as it happens, and never when a save loads or a friend joins. Pick each regular's knock sound from the Knock column of DT_HallPeople, with Generic for anyone without their own, and play it for every knock, the second and third ones too. Play the cash-count sound with the jar's counting caption from week 18. Add sound captions from Data/UI/DT_SoundCaptions.csv, with its row struct from Data/row-structs.md: a Show Sound Caption node that takes a row name, looks up the words and shows them through WBP_Captions, off by default behind the SoundCaptions row of DT_Settings, which the settings screen shows in week 23. Tell me where each event is.

### Part 3: Wire the sounds

Every sound plays on every PC, from an event every PC gets. No Switch Has Authority: a sound is only a look.

| Sound | Where | When |
| --- | --- | --- |
| `MS_PhoneBuzz` | `BP_Phone` | Wherever week 14's wiggle starts, so no buzz is silent: Order Texted, Rent Reminder and Bill Paid from **On Economy Event**, and Claude's repeat buzzes and the text after a missed knock. **Play Sound at Location** at the phone |
| `SW_PourWater_Start`, `_Loop`, `_Stop` | The watering can | On pour start: play Start, and **Spawn Sound Attached** the Loop, keeping it in a variable. On pour stop: **Fade Out** the loop over 0.3 s and play Stop |
| `MS_Snip` | The trim | Each cut |
| `MS_ScaleTap`, `SW_Scale_Beep` | `BP_Scale` | A tap for each grab; the beep when the reading settles |
| `MS_BagSeal` | `BP_Baggie` or `BP_Scale` | Each seal |
| `MS_Knock_…` | `BP_FrontDoor` | Each knock from `BP_Visitor`, the second and third ones too. `Knock` in `DT_HallPeople` picks the sound |
| `MS_CashTake` | `BP_FrontDoor` | Sale Completed |
| `MS_CashCount` | Claude's code, from Part 2 | With the counting caption, for the player who counts. Nothing to wire: the jar's **On Used** runs on the server only, so a sound played there would reach the host alone |
| `MS_CashCount` | `BP_CashJar` | Also when the jar fills after a sale, as [the first ten minutes](../../demo/first-ten-minutes.md) has it: in the jar's Event Graph, bind the game state's Economy **On Economy Event** on BeginPlay (every PC, no Switch) and, when **Type** is **Sale Completed**, **Play Sound at Location** at the jar. `MS_CashTake` is the hand at the door, and this is the money landing |
| `SW_FrontDoor_Open`, `SW_DoorChain_Clank`, `SW_FrontDoor_Close` | `BP_FrontDoor` | In `UpdateSwing`, where **bChained** is true: when it starts to open, when the chain stops it, and when it shuts |
| `SW_ClosetCreak_Long` | `BP_FrontDoor` too | In `UpdateSwing`, where **bChained** is false: when it starts to open |
| `MS_DoorRattle` | `BP_FrontDoor` | With the last, hardest hit of a knock |
| `SW_SoilPour` | `BP_Plant` | Claude's event: soil goes into the pot |
| `MS_SeedPat` | `BP_Plant` | Claude's event: a seed is planted |
| `SW_OverflowDrip` | `BP_Plant` | Claude's event: a pour runs past full, and the extra drips out |
| `SW_SproutCrack` | `BP_Plant` | Claude's event: the plant sprouts. Not **On Stage Changed**, which only the server gets |
| `MS_LampChain` | `BP_GrowLamp` | Claude's event: the lamp moves a notch. Not `OnRep_Notch`, which also runs when the game starts and when a friend joins |

The closet's door is a child of the front door, so both share one `UpdateSwing`, and there's nothing to wire in `BP_ClosetDoor`. Start with a **Branch** on **bChained**: **True** is the front door, **False** is the closet. The knock, the rattle and `MS_CashTake` belong to the front door alone, so they go after the **Branch** on **bChained** you put in front of the knock in weeks 15 and 16. Without it the closet's door plays them too.

Beside each **Play Sound**, call Claude's **Show Sound Caption** with the matching row of `DT_SoundCaptions` (import it first; its row type is `SoundCaptionRow`). The table's `SeenAs` column says what the room shows at the same moment. If a sound carries news and nothing in the room shows it, a deaf player misses it: fix that before moving on.

### Part 4: Nudges for a player who stalls

Version one has no tutorial. When a new player gets stuck, the room makes a small sound and a small movement at the thing that comes next: the closet door creaks, the soil bag slumps, the seed packet rattles. [The first ten minutes](../../demo/first-ten-minutes.md#nudges-for-a-player-who-stalls) has the whole list. The sounds and [the motions](../../animation/README.md) are ready; this part switches them on.

1. Ask Claude:

   > Build week 22, part 4: the nudges from docs/demo/first-ten-minutes.md, "Nudges for a player who stalls". They are in Data/Core/DT_Onboarding.csv, one row per step, with the row struct FOnboardingRow in the plugin's Core/OnboardingRow.h: take every time, target, sound and motion from the table, never from the code. The server times each step and sends one event to every PC when a nudge plays, with the step's name. Nudges play once a day and never after the step is done, so save which steps are done with the run, the way weeks 20 and 21 did it: a loaded run must not nudge again. Skip a nudge while the thing it would move is in somebody's hand. The quiet-stretch one follows that page's rules for when nothing is pending. Write Teach.Nudge.Played to the session log. Leave out the two the phone and the door already do by themselves (their rows have the Clock Phone and Door). Tell me when to import DT_Onboarding with the row type Onboarding Row, and which event to use in which Blueprint.

2. **Wire each one** in the Blueprint it happens at, from Claude's event:

   | Nudge | Where | Sound | Motion |
   | --- | --- | --- | --- |
   | The closet stays shut | `BP_ClosetDoor` | `SW_ClosetCreak_Short` | `Curve_ClosetDoor_Creak`: `Door`'s **Z (Yaw)** is `AjarAngle` − 3 × the value, so it ends at -73. Only while **bOpen** is false |
   | The pot stays empty | `BP_SoilBag` | `SW_SoilBagSlump` | `Curve_SoilBag_Slump` |
   | No seed yet | `BP_SeedPacket` | `SW_SeedPacketRattle` | `Curve_SeedPacket_Rattle` |
   | Never watered | The watering can | `SW_CanDrip` | `Curve_Drip_Fall` |
   | A quiet stretch, and bedtime | `BP_Mattress` | `MS_Yawn` | None. The light from step 3 |

   [A nudge that stays moved](../../animation/README.md#the-other-motions) says how to play the first three. Two sounds start a moment after their motion: the slump and the drip ([when to start each sound](../../animation/README.md#when-to-start-each-sound)).
3. **The light on the mattress.** Somebody who can't hear the yawn sees this instead. In `BP_Mattress`:
   1. Select `DefaultSceneRoot`, click **Add → Spot Light** and name it `NudgeLight`. Give it Location 0, 0, 200 and Rotation Y -90, so it points straight down.
   2. In its Details: tick **Use Temperature** and type `4500`, the color of the closet's lamp. Set **Intensity Units** to **Lumens** and **Intensity** to `0`. Untick **Cast Shadows**.
   3. Add a variable `NudgeLumens`, Float, default `40`.
   4. In the Event Graph, from Claude's event, add a **Timeline** 10 seconds long. Give it a float track with four keys: 0 at 0 seconds, 1 at 2, 1 at 8, and 0 at 10. On **Update**, **Set Intensity** on `NudgeLight` to the track × `NudgeLumens`.
   5. Play and wait for the yawn, or ask Claude for a console command that plays a nudge. You should see it from the table, by day and at night. If you don't, raise `NudgeLumens`. The 40 is a guess taken from the closet's lamp.
4. **Try it:** start a new run at normal speed and stand still. After a minute the closet creaks. Open it, and wait again: the soil bag slumps, and so on down the table. Then play the same steps quickly: nothing nudges you. Stop and continue that run from its save: still nothing.

### Part 5: The sound-off test

1. Play a full loop from planting to a sale with sound on.
2. Play the same loop with sound off: mute the editor in your desktop's volume mixer.
3. If any action feels the same with sound off, it's missing its sound or its sound is too quiet.
4. **Two players:** the client window hears the knock at the door and the server's pouring, from where they happen.
5. **Sound captions:** switch them on (Claude says how until the settings screen exists), mute your PC, and play a whole day. You should never miss a text, a knock or a pot that's full.

### Part 6, optional: the building around you

The lamp's hum, the neighbors through the walls, the street, and 4C's record every evening. The files and the table are ready, and it's about an evening's work: [build version one's part](../../audio/README.md#build-version-ones-part-in-unreal). 

**The lamp's hum is not optional.** [The first ten minutes](../../demo/first-ten-minutes.md) uses it to lead a new player to the closet. If you skip the rest of this part, do these five steps:

1. From your file manager, drag `SW_Amb_LampHum_Loop.wav` from `SourceArt/Audio/Ambience/` into `Content/FeloniousActivity/Audio`.
2. Double-click it in the Content Browser, tick **Looping** in its Details, set **Sound Class** to `SC_Background`, and press Ctrl+S.
3. Open `BP_GrowLamp`. Click **Add** → **Audio**, name it `Hum`, and set its **Sound** to `SW_Amb_LampHum_Loop`. Tick **Override Attenuation**, and set **Inner Radius** to 100 and **Falloff Distance** to 500, so it's quiet at the mattress and clear at the closet door.
4. Compile, save and press Play. With your eyes shut you should be able to walk to the closet by ear, and the Background slider in Settings should turn it down.
5. If you build the whole part later, delete `Hum` from `BP_GrowLamp` first: the soundscape player plays the same loop from its `LampHum` row, and two of them would be twice as loud.

You can hear a whole day of it now, without Unreal: `python3 Tools/preview-soundscape.py`.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| No sound at all | Check your PC's audio works outside Unreal, and that the editor isn't muted in the desktop's volume mixer. Click into the game window: a window without focus can play quieter. Play a sound from the Content Drawer to see whether the problem is the sound or the Blueprint |
| The pour loop keeps playing after you stop | The stop event must fade the same audio component you started. Check the variable is set |
| Sounds only in one window | The event must reach every PC. Tell Claude which event and which window |
| A click at the start or end of a sound | Tell Claude which file: the sound script can make it again |

**Done when:**

- [ ] Every core action makes its sound: the phone, pouring, snipping, the scale, sealing, the knock, taking cash and counting it
- [ ] Each regular knocks their own way
- [ ] A player who stands still gets nudged to the next step, and one who keeps going never does
- [ ] Played with sound off, the loop feels flatter than with it on
- [ ] Muted, with sound captions on, you can still play a whole day without missing anything
- [ ] Every sound belongs to one Sound Class

**Commits:** `art: import version one's placeholder sounds`, `art: MetaSounds so repeated sounds vary`, `feature: every core action makes a sound`, `feature: the room nudges a new player who gets stuck`. Then tick **Weeks 19 to 22** on the [roadmap](../../roadmap.md).

---

[← Weeks 14 to 18](weeks-14-18.md) · [Build weeks](README.md) · [Weeks 23 to 26: tuning and the fun check →](weeks-23-26.md)
