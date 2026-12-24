# Findings: from a note to a change

A finding is one thing that happened to a real person. This page covers how to write one down, what to call it, which to fix first, and how to get from "they were bored on day 3" to a number in a table.

## Names for testers and findings

**Testers** get a letter for the round and a number: `A1` for Checkpoint A, `B1` for Checkpoint B, `F1` to `F4` for the fun check, `G1` to `G3` for a second round, and so on through the alphabet. Your own logged weeks in tuning week are `D1`, `D2` and `D3`. The label goes on the sheet, the survey, the log and everything written afterwards. The only place it sits next to a real name is your list, which stays on your PC.

**Findings** get the tester's label and a number: `F2-03` is the third finding from tester `F2`. When a second tester does the same thing, don't write it again. Add their label to the first one.

**A folder for each round,** outside the repository, so nothing private can be committed by accident and Unreal can't tidy it away:

```fish
mkdir -p ~/Dev/Playtests/F-fun-check
```

It holds the logs (`F1.log`), photos of the sheets and surveys, the report, and `findings.md`. It isn't backed up by Git, so copy it somewhere safe of your own.

## Writing one down

**Say what happened, where and when. Leave out what it means and what to do about it.**

| Not this | This |
| --- | --- |
| The lamp is confusing | `F1-02` Lamp: didn't touch the chain until 21:40, on day 3. Said "oh, it moves!" |
| Make the scale easier | `F2-05` Scale: went over the target and took buds back 6 times on the second bag. Said "come on" twice. Sealed it 0.3 g heavy |
| Testers want a map | `F3-01` Phone: looked for a map for 40 seconds after Kai's text. Wanted to know "how far away he is" |
| Day 3 is boring | `F1-06` Day 3: stood by the window from 23:10 to 26:00, then asked "is anything going to happen?" |

One line each: **name, place, what they did, when, and their words if they said any.** Then three marks:

| Mark | Choices |
| --- | --- |
| **How bad** | **3** stopped them, or they gave up on it. **2** slowed them down or annoyed them. **1** they noticed and moved on. **+** they loved it: write these down too, or you'll fix them away |
| **How you know** | **did** (you or the log saw it), **said** (by themselves), **asked** (only when you asked). When these disagree, believe *did* first and *asked* last |
| **Who** | Every tester it happened to |

Copy this into the round's `findings.md`:

```
| Finding | Place | What happened | How bad | How you know | Who |
| --- | --- | --- | --- | --- | --- |
| F1-02 | Lamp | Didn't touch the chain until 21:40 (day 3). "Oh, it moves!" | 2 | did, said | F1, F3 |
```

Then ask Claude to do the sorting:

> Here are my notes, the surveys and the logs from the fun check, in ~/Dev/Playtests/F-fun-check. Read docs/playtest/findings.md. Turn the notes into findings in that format, run Tools/replay-session.sh on the logs and add anything it shows that I didn't write down. Merge the ones that are the same. Don't suggest fixes yet, and don't copy any of it into the repository.

## Which to fix first

1. **How bad × how many.** Anything marked 3 for two or more people comes first, then a 3 for one, then a 2 for two or more. A 1 for one person waits.
2. **The earliest one in the hour.** A problem in the first ten minutes changes everything after it. Fix it, and some of the later ones may go away by themselves.
3. **For the fun check, the check that missed.** If that was the selling, everything else waits.
4. **At most three changes before you test again.** With more you won't know which one helped.

## Is it a number?

Ask three questions before you open a table:

1. **Did they not know, or not like it?** Someone who never found the lamp chain doesn't need a different lamp number. They need to see the chain. *Not knowing* is fixed with a prompt, a sound, a light or a place in the room, and the page for that is [the first ten minutes](../demo/first-ten-minutes.md). *Not liking* is often a number.
2. **Did it work the way it was meant to?** If not, it's a bug: open a [bug report](../guides/testing-your-work.md#reporting-a-problem).
3. **Does it belong to a later version?** "I wanted a second plant" is version 4, and #276 already covers it. Add the finding to that idea and leave the number alone.

## From a finding to a number

The first column is what you saw. The second is the row of the [report](session-log.md#read-the-report) that proves it. The third is the number, with its name in the [balance dashboard](../balance/week-one.md) in brackets if it has one.

### The week

| You saw | Check this in the report | Then try |
| --- | --- | --- |
| Days drag. They're awake with nothing to do | *Nothing needed doing*, *Longest stretch of nothing*, *First sleep* | First: did they know they could sleep? If they did, a shorter day: `RealMinutesPerGameDay` in `DT_GameRules` (**DayLength**) |
| Too much at once. Knocks go unanswered, texts run out | *Lost*: the second number, no answer | A longer day (**DayLength**), or `DoorWaitMinutes` in `DT_GameRules` |
| Their own harvest comes too late | *First sale of their own harvest* | `BiologySpeed` in `DT_PlantRules` (**GrowSpeed**). A faster plant is also a smaller one, so watch *harvest*. Or **DayLength** |
| Rent never worried them | *Rent*: more left over than the rent itself | Rent up: `FixedAmountUSD` in `DT_Bills` (**Rent**). Or fewer orders: `OrdersPerWeek` in `DT_Customers` (**OrdersPerWeek**) |
| Evicted, though they played sensibly | *Rent*, *Sales*, *First harvest* | If the harvest was good and the sales were few: **OrdersPerWeek** or **BuyersPay**. If the harvest was small: read *The plant* below first. If it was close: `StartingCashUSD` in `DT_GameRules` (**StartingCash**) |
| Nothing to sell when people ask, or a pile nobody wants | *Sales*, and *unsold* in the dashboard | `MaxDryYieldGrams` in `DT_PlantStrains` (**PlantYield**) |
| The stash jar was the best part, and their own harvest wasn't | *First sale* and *First sale of their own harvest*, with your notes on both | `FrontedProductGrams` in `DT_GameRules`: 4, or 0 |

### The plant

| You saw | Check this in the report | Then try |
| --- | --- | --- |
| It needs water all the time | *Waterings*, with most of them into a thirsty pot | `SoilDryingPerGameDay` in `DT_PlantRules`, down |
| They drowned it | *Time spent soaked*, *Waterings* into a pot that wasn't thirsty | If they poured straight after planting: `StartWater` in `DT_PlantRules`, below its 0.4, a little at a time ([the measurements](../demo/first-ten-minutes.md#measured-what-first-timer-habits-do-to-the-first-harvest)). If they kept pouring: the wet soil doesn't look wet enough, which isn't a number |
| It burned and they didn't see why | *Time spent too near the lamp*, *Lamp moves* | `BurnDistanceCm` of `Lamp_GC75` in `DT_Equipment`, down, if they did move the lamp. If they never did, it's teaching |
| They never went to look at it | *Days they looked at it unprompted* | Not a number. Can they see the closet from where they stand? Does the closet's light catch their eye? If the summary had a plant line, did it say something they'd act on? |

### The table and the door

| You saw | Check this in the report | Then try |
| --- | --- | --- |
| Weighing is fiddly | *Grabs and real time for a bag* | `HandfulGrams`, `PinchGrams` and `CrumbGrams` in `DT_CraftRules`. A careful player needs about 15 grabs for a quarter, so well over that is a lot |
| Weighing is over before it starts | the same row: under 5 grabs | The same three numbers, the other way |
| Bags come out light and nobody minds | *Bags (light, heavy)* | `LightBagToleranceGrams` in `DT_Customers`, down |
| Trimming is a chore, or too easy | your notes | `PerfectBand` and `Window` of `Trim_Hand_1` in `DT_RecipeSteps` |
| Nobody ever haggles | *Haggles*: 0, 0, and *Highest price asked* still at the start price | `PaysPerGramUSD` in `DT_Customers`, down a dollar, so the starting price is above it. Or `StartingPricePerGramUSD` in `DT_GameRules`, up (**AskingPrice**). If they never opened the price screen, it's teaching |
| Everybody walks off | *Lost*: the first number, price | `HaggleLimitPerGramUSD` in `DT_Customers`, up (**BuyersPay** moves it and the price they pay together) |
| They open the door with nothing ready to sell | *Lost*: the third number, sent away | `DoorWaitMinutes` in `DT_GameRules`, up, if they were still weighing. If they had no product left, look at *Sales* first |
| Holding the price never costs anything | *Haggles: held*, with nothing lost | `WalkAwayChanceAtLimit` in `DT_Customers`, up |
| The knock comes when they can't get there | *Lost*: the second number, no answer | `DoorWaitMinutes` in `DT_GameRules`, up |

Things that are never in a table: how a pour sounds, how clear the droop is, whether the cash feels good in the hand. Those are sounds, materials and animation. Describe them to Claude in the tester's words.

## Before you change it

1. **See what it does to a whole week.** For the numbers with a name in brackets, ask the dashboard before you touch the table:

   ```fish
   bash Tools/balance-sweep.sh --try DayLength=12
   ```

   It plays a hundred weeks for each of the five simulated players, prints what would change and leaves the tables alone. Read the player your tester was closest to: the report names them. The page in `docs/balance/` says which commit's tables it was made from. If yours are newer, run `bash Tools/balance-sweep.sh` first to bring it up to date.
2. **Say what you expect.** Write it next to the finding: *"With a 12-minute day, the longest stretch of nothing should drop under 2 minutes."* If you can't say what should move, it isn't the right number yet.
3. **Change that one number** in the CSV, run `python3 Tools/check-data.py` and `bash Tools/test-sim.sh`, and play a day of it yourself.
4. **Commit it on its own, with the finding's name:** `balance: a 12-minute day, so quiet afternoons are shorter (F1-06)`. A label is fine in a commit. A name, or anything that could tell someone who it was, isn't.
5. **Close the loop.** In the next session, look at the same row of the report. Write under the finding whether it moved.

Things worth fixing that aren't numbers go into GitHub issues, with the **Bug report** or **Idea** form, and the finding's name in the title: *"Bug: lamp chain doesn't look like it moves (F1-02)"*. The repository is public, so an issue gets the finding's one line and nothing more about the person.

## What you can and can't tell from a log

The log knows when, how often and how much. It doesn't know why, and it can't see a face. A tester who looks at the plant fifteen times may love it or be worried sick about it. So the log never overrules your sheet about how somebody felt, and your sheet never overrules the log about how long something took: ten minutes of watching someone struggle feels like twenty.
