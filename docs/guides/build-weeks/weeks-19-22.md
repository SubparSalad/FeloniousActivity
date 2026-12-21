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

1. In `WBP_Phone`, show **Rent Reminder** and **Bill Paid** as texts from Mr. Pruitt, using the line picker with **Speaker** `Pruitt`, the event's **Line**, and **Channel** `Text`. `{Rent}` fills in the amount.
2. At the top of the phone, show **Days Until Rent** from the Economy View: *Rent in 3 days*. On the day itself it's 0: *Rent due tonight*.
3. The phone wiggles for these texts too.

### Part 2: The eviction screen

1. Ask Claude:

   > Build week 19 of docs/guides/build-weeks. When the economy sends Evicted, every player should see WBP_Evicted and stop being able to act, and the server should stop the clock. The screen has a Start Over button that, on the host, starts a fresh run: for now, reload the level; from week 20 also delete the save first. Tell me what to lay out.

2. **Lay out `WBP_Evicted`:** a full-screen dark panel, the `EvictedPlain` line in big type (*EVICTED. Rent was due and the jar came up short…*), the day it happened, and the **Start Over** button. It's a plain end screen on purpose; the full ending comes in version 6.

### Part 3: Test both ways

1. **Paying:** play with seed 1 and the 2-minute day, sell normally, and watch day 6's reminder and day 7's rent come out of the jar. In the plugin's seed 1 test, the jar ends day 7 at $206 after the $160.
2. **Short:** play again. On day 7, before midnight, press a server-side test key that calls Economy's **Debug Set Cash** with `0` (as in [week 18](weeks-14-18.md#week-18-the-cash-jar), in the server window). When day 7 ends: the eviction screen, in both windows. Press **Start Over**.
3. **From data:** change `FixedAmountUSD` for `Rent` in `Data/Economy/DT_Bills.csv` to 100, check, reimport `DT_Bills`. The reminder and the rent now say $100. Put it back to 160.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| No reminder on day 6 | It comes in the morning, at wake-up. Did you skip past it with `fa.SkipHours`? The event still fires, so check the phone's message list rather than waiting for a wiggle |
| Rent never comes out | Rent is taken when day 7 *ends*, at midnight. Play past it |
| The eviction screen shows for the host only | The screen must come from the **Evicted** event, which reaches every PC. Tell Claude |
| After eviction, things still happen | The run is over in the economy, but the clock or the plant may still tick. Claude's change stops the clock: check it did |

**Done when:**

- [ ] On day 7 the rent comes out of the jar, and the phone reminded you the day before
- [ ] With too little cash, a plain eviction screen ends the run, in both windows
- [ ] The amount comes from `DT_Bills`: changing it there changes the game, with no code

**Commits:** `feature: rent comes out of the jar every week`, `feature: a plain eviction screen when the jar is short`.

---

## Weeks 20 and 21: End the day: summary, sleep and save

*Ideas #230 and #265, and #95: saves must never break.*

**Goal:** lie on the mattress to end the day. A summary shows money in and out, bags sold, product left and days to rent. The game saves, and the next morning starts. Saves record changes as they happen. This feature gets two weeks because a save must never break.

**Before you start:** week 19 is merged. Branch `mcp/sleep-and-save`.

### How the save works

[Saving.md](../../../Plugins/FeloniousSim/Saving.md) explains it in plain words. The short version: every part of the game writes its own section as it changes (the pot every in-game hour, the jar on every sale) into a journal, so a crash loses seconds. Sleeping tidies everything into one file. A save that can't be read is never overwritten. And tuning numbers are never saved: they come from the data tables, so a balance change reaches old saves.

The pot and the tray can already save themselves. The clock, the economy, the product's name, the bags and the starter kit's seeds and baggies can't yet: their sections are reserved in `SaveSections.h`, waiting for this week.

### Part 1: Ask Claude for the rest of the save

1. Paste:

   > Build weeks 20 and 21 of docs/guides/build-weeks. Following Plugins/FeloniousSim/Saving.md and its rules, add save sections for the clock (2), the product name and the sealed bags with their true weights and report cards (20), the seed packet and the baggie pack (21), and the economy through GetModel and RestoreModel (30 to 32), each with its read and write functions, version, tests in Tests/SaveTests.cpp, and a new fixture folder for anything that changes. A sale must save cash in and bag out as one action. Then build sleeping: using BP_Mattress ends the day: the server runs the clock to midnight so the economy's day ends, every player sees WBP_DaySummary, and on Continue the clock runs to wake-up, Save Now is called, and the morning starts. Explain what's left for me.

2. Expect this to take most of the first week. Read Claude's plan carefully: ask what happens if the power goes out during a sale, and during a night's sleep. Both answers should be "nothing is lost or doubled".

### Part 2: Turn on saving for the pot and the tray

These steps are from [Saving.md](../../../Plugins/FeloniousSim/Saving.md#switch-it-on-in-unreal-build-week-20).

1. Open `BP_Plant`, select **Plant Growth**, and under **Plant → Save** tick **Save And Load**. Leave **Save Id** empty for the one pot. (If you ever have two pots, each needs its own Save Id.)
2. Open `BP_TrimTray`, select **Product Batch**, tick **Save And Load**, and set **Rules Table** to `DT_PlantRules`.

### Part 3: The mattress and the summary

1. Make `BP_Mattress` in `Environment/Studio`: the mattress gray box from [session 13](../first-month/week-3.md#session-13-door-window-closet-and-furniture) as its mesh, and **BPI_Usable**. Claude's code does the sleeping; your **Get Use Prompt** returns `E  Sleep`. Replace the plain mattress box in `L_Studio` with it.
2. **Lay out `WBP_DaySummary`.** From the Economy View's **Last Day**: the day number, **Money In USD**, **Money Out USD**, **Bags Sold**, and **Cash At End USD**. From Claude's additions: the product left (grams in the tray and in sealed bags). From the view: **Days Until Rent**. At the top, one Narrator line that fits the day, with the line picker (**Speaker** `Narrator`, **Channel** `Summary`):

   | The day | Situation |
   | --- | --- |
   | Day 1 | `Summary_FirstDay` |
   | No bags sold | `Summary_NoSales` |
   | A light bag was sold | `Summary_Shorted` |
   | Rent is due tomorrow | `Summary_RentTomorrow` |
   | Rent was paid tonight | `Summary_RentPaid` |
   | The plant died | `Summary_PlantDied` |
   | Otherwise | `Summary_GoodDay` |

   Which line wins when two fit is a design call; pick an order and tell Claude. A **Continue** button at the bottom.

3. Version one's summary shows money only. Heat and close calls join it in demo version 2.

### Part 4: Test the save

From [Saving.md's test steps](../../../Plugins/FeloniousSim/Saving.md#test-it-in-the-editor), extended to everything version one has. Use the 2-minute day.

1. **Start fresh:** with the editor closed, delete the folder `Saved/SaveGames/Felonious` in the repository. Open the editor and Play: the pot is empty, the jar has $60, it's 7 a.m. on day 1.
2. **Play a day:** plant, water, name a harvest if you have one, sell a bag. Before you sleep, write down: the day, the time, the plant's stage and height (from its readout), the jar's cash, the tray's weight, each bag's shown weight, and the product's name.
3. **Sleep:** use the mattress. The summary shows the day. Press **Continue**: it's 7 a.m. the next day. The Output Log shows the save being written.
4. **Quit and come back:** press **Stop**, then **Play**. Everything you wrote down should be exactly as you left it, a night's growth later. The Output Log shows `Save: loaded`.
5. **Quit without sleeping:** play an hour, Stop, Play. Everything up to about the last in-game hour is still there.
6. **The crash test:** while playing, in another terminal, `pkill -9 UnrealEditor`. Open the editor again and Play: at most the last in-game hour is lost, and the jar and the bags agree (no sale is half there).
7. **After eviction:** get evicted (week 19), press **Start Over**: the save is deleted and a fresh run starts.
8. **Two players:** only the server writes the save. Stop, Play again with two players: both windows show the restored game.
9. **Close the editor fully, reopen, and repeat step 4.** This is the real test: a fresh start of the whole editor, not just of Play.
10. In a terminal, `bash Tools/test-sim.sh`: every save test passes, including the old fixture files, which must never be edited.

**If it doesn't work:**

| You see | Try |
| --- | --- |
| Everything starts fresh after Stop and Play | **Save And Load** isn't ticked, or the save couldn't be read. Look in the Output Log for `Save:` lines, and at the top left for a red message |
| A red message that the save can't be read, and it isn't overwritten | That's the safety rule working. Don't delete it: tell Claude the message and keep the files, so the bug can be found |
| The plant comes back but the jar doesn't | That section isn't saved yet, or isn't read at start. Tell Claude which part didn't come back |
| The summary shows yesterday's numbers | **Last Day** is filled when the economy's day ends at midnight. The sleep must run the clock past midnight before showing the summary |
| Two players: the client restores but the host doesn't | Only the server reads the save. Tell Claude which window was wrong |

**Done when:**

- [ ] After a day, a sleep and a quit, a fresh start of the editor shows the plant, jar, product, name and day exactly as you left them
- [ ] The summary shows money in and out, bags sold, product left and days to rent
- [ ] A hard crash loses at most the last in-game hour, and never doubles cash or product
- [ ] Every save test in `bash Tools/test-sim.sh` passes
- [ ] (From week 13) The product's name survives the restart

**Commits:** `feature: save the clock, the money, the bags and the name as they change`, `feature: sleep on the mattress to end the day`, `feature: an end-of-day summary`, plus Claude's save tests as `tools:` commits.

---

## Week 22: Satisfying sounds

*Idea #277.*

**Goal:** placeholder sounds for the phone buzz, pouring, snipping, the scale, the bag seal, the knock and counting cash. Played with the sound off, the loop should feel flatter than with it on.

**Before you start:** weeks 20 and 21 are merged. Branch `mcp/sounds`.

### Part 1: Bring in the sounds

The 30 placeholder sounds were made by `Tools/make-placeholder-sounds.py` and are listed in [SourceArt/README.md](../../../SourceArt/README.md#version-ones-asset-list), each with the feature it's for.

1. Drag each WAV from `SourceArt/` into the matching Content folder: `UI/` for the phone, `Growing/` for pouring and snipping, `Products/` for the scale and bags, `Environment/Studio/` for the knocks, `Economy/` for cash.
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

5. **Sound from where it happens:** right-click → **Audio → Sound Attenuation**, `ATT_Room`, with a falloff of about 800 cm, so a knock sounds like it's at the door. Set it on each MetaSound.

### Part 2: Ask Claude for the hooks you can't reach

1. Paste:

   > Build week 22 of docs/guides/build-weeks. I'm adding sounds in Blueprints. Give every PC an event when a player starts and stops pouring, each trim cut, each grab on the scale and when the reading settles, and each bag sealed. Put each regular's knock sound in data next to their row rather than in a Blueprint, with Generic for anyone without one. Tell me where each event is.

### Part 3: Wire the sounds

Every sound plays on every PC, from an event every PC gets. No Switch Has Authority: a sound is only a look.

| Sound | Where | When |
| --- | --- | --- |
| `MS_PhoneBuzz` | `BP_Phone` | **On Economy Event**: Order Texted, Rent Reminder, Bill Paid. **Play Sound at Location** at the phone |
| `SW_PourWater_Start`, `_Loop`, `_Stop` | The watering can | On pour start: play Start, and **Spawn Sound Attached** the Loop, keeping it in a variable. On pour stop: **Fade Out** the loop over 0.3 s and play Stop |
| `MS_Snip` | The trim | Each cut |
| `MS_ScaleTap`, `SW_Scale_Beep` | `BP_Scale` | A tap for each grab; the beep when the reading settles |
| `MS_BagSeal` | `BP_Baggie` or `BP_Scale` | Each seal |
| `MS_Knock_…` | `BP_FrontDoor` | **On Economy Event**: Visitor Arrived, picking the regular's knock from data |
| `MS_CashTake` | `BP_FrontDoor` | Sale Completed |
| `MS_CashCount` | `BP_CashJar` | When the cash in the view goes up |

### Part 4: The sound-off test

1. Play a full loop from planting to a sale with sound on.
2. Play the same loop with sound off: mute the editor in your desktop's volume mixer.
3. If any action feels the same with sound off, it's missing its sound or its sound is too quiet.
4. **Two players:** the client window hears the knock at the door and the server's pouring, from where they happen.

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
- [ ] Played with sound off, the loop feels flatter than with it on

**Commits:** `art: import version one's placeholder sounds`, `art: MetaSounds so repeated sounds vary`, `feature: every core action makes a sound`. Then tick **Weeks 19 to 22** on the [roadmap](../../roadmap.md).

---

[← Weeks 14 to 18](weeks-14-18.md) · [Build weeks](README.md) · [Weeks 23 to 26: tuning and the fun check →](weeks-23-26.md)
