# The quiet opening days: options and a recommendation

**Status: decided on 21 December 2026.** You chose the recommendation: an 8 g stash jar of Plumber's Choice in the closet, sleep as the way to skip a wait, and the new tuning target. You also chose `StartWater` 0.4, from the first-ten-minutes design. Its table and text changes are in the data now (see [What was applied](#what-was-applied)). Every number on this page was measured before that, with no stash jar in the tables.

Every number here comes from the week playthrough, which plays version one through the real plant, crafting, selling, save and heat code. Run `bash Tools/test-sim.sh` and look for the test called *ways to fill the quiet opening days*. It plays each option 100 times for a careful, a casual and a careless player, in about three seconds, without touching the tables.

## The short version

Version one's first four days are 37 real minutes with about one minute of things to do in them. Nothing can be sold before day 5, because the only product is a plant that ripens at 10 p.m. on day 4. And the first rent isn't tight for anyone: careful and casual players have $104 left, and careless players never pay it.

**Recommendation: put a small stash jar in the closet, and make sleep the way to skip a wait.**

1. **A stash jar of 8 g of Plumber's Choice on the closet shelf on day 1,** beside the seed packet and well away from the cash jar by the door. This is the `FrontedProductGrams` column that already exists for the full demo, set to 8 in the `VersionOne` row with no debt. Lenny's first text can be answered, and his first knock (the "plant money" envelope) becomes the first sale, on the evening of day 1.
2. **When nothing needs doing, the game shows that the mattress skips the wait.** Sleep already moves the clock to the next morning. The [first-ten-minutes design](../demo/first-ten-minutes.md#nudges-for-a-player-who-stalls) has the hint, without any text: by day the mattress reads "Hold E  Sleep until morning", and after 45 quiet seconds Ash yawns and sunlight falls across it.
3. **Two more "turned down" replies for each regular,** so the dry spell between the stash jar running out and the harvest doesn't repeat one line six times.

**Cost:** about half a build week (8 to 12 hours) inside features 9 and 16. No new system and no new table column.

What it does, for the careful player unless a column says otherwise:

| | Before | Recommended, player stays up | Recommended, player sleeps when idle |
| --- | --- | --- | --- |
| First sale | day 5, 44 real min | **day 1, 7.5 min** | **day 1, 7.5 min** |
| First sale from your own harvest | day 5, 44 min | day 5, 44 min | day 5, 15 min |
| Real minutes with nothing to do, days 1 to 4 | 36.7 | 33.6 | **4.8** |
| Longest stretch with nothing to do, days 1 to 4 | 8.1 min | 8.1 min | 2.5 min |
| Texts turned down before the harvest | 9 | 6 | 0 |
| Rent paid, careful player | 100 of 100, $104 left | 100 of 100, $171 left | 100 of 100, $171 left |
| Rent paid, careless player | **0 of 100** | **100 of 100, $37 left** | 100 of 100, $37 left |
| Real minutes awake from day 1 to rent day | 66 | 66 | 32 |

Real players will land between the two right-hand columns: some stay up and watch the plant, some sleep the moment there's nothing to do.

## What was wrong

The [week playthrough](../../Plugins/FeloniousSim/Tests/WeekPlaythroughTests.cpp) found four things, and they all start in the same place: version one has nothing for the player to sell, and nothing to happen, until the plant is ripe.

1. **The first sale waits for day 5.** The plant ripens at 10 p.m. on day 4 for every kind of player, the minute they go to bed. The first sale lands at 44 real minutes, at the very top of the demo plan's 30 to 45 minute target.
2. **Days 1 to 4 are empty.** 37.5 real minutes awake, 36.7 of them with nothing to do. The longest gap is 8 minutes on day 4.
3. **The phone's first lesson is "no".** Each regular's first text comes before there's anything to sell, so the player turns down 9 texts before the harvest. Kai's first text even opens with *"word is you got something now??"*. Three of the eleven version one order lines use `{ProductName}`, which has no value until the harvest is named on day 5.
4. **Rent is tight for nobody.** Careful and casual players keep $104 after paying $160. Careless players are evicted every time. There's no kind of player for whom rent day is a close call.

**Why the days are empty.** Every scripted scene written for week one belongs to a later version, and the ones that do fire early all land on day 1 or at the harvest:

| Scene | Version | Starts on | Lands on |
| --- | --- | --- | --- |
| Plumber's move-in, plant, lamp and water lessons | 3 | first morning, closet, seed, lamp | day 1, morning |
| `Tut_Growing`, the plant's first new stage | 3 | first stage change (seedling) | day 1, mid-morning |
| Mom's first voicemail | 5 | day 1 evening | day 1 |
| `Tut_Sleep`, "that mattress is a time machine" | 3 | day 1 night | day 1 |
| Doreen at the door | 2 | day 3 evening | day 3 |
| Mom's second voicemail | 5 | day 4 evening | day 4 |
| Ready, harvested, named, door and bag lessons | 3 and 4 | ripe, harvest, first order | day 4 night and day 5 |

Version one itself has no scripted line in days 2 to 4 at all. Pulling Plumber's lessons forward would fill day 1, which the first-ten-minutes design already fills, and leave days 2 to 4 as they are.

## How it was measured

- **The players.** Careful looks every in-game hour and keeps the lamp at its best height; casual looks every 3 hours; careless twice a day and leaves the lamp hanging. They are the same players as in the week playthrough, and their care, trim and bagging habits are described in the [plugin README](../../Plugins/FeloniousSim/README.md#the-week-playthrough-in-short).
- **Nothing to do** means awake while the plant needs nothing, no text is waiting, no bag needs making and no knock is due today. Waiting for a knock that's coming tonight is counted separately.
- **Real minutes** use the `VersionOne` day: 15 real minutes per in-game day, awake from 7 a.m. to 10 p.m., so 9.4 real minutes a day.
- **"Sleeps when idle"** is the extreme: the player goes to bed the moment nothing is pending, as the impatient player in the week playthrough does. Real players sleep less often than that.
- **The balance sweep** ([week one](../balance/week-one.md)) plays the same players while it changes one table number at a time. Its *as the tables stand* row matches the first row here. It doesn't try a stash jar or sleep.
- **What it can't tell you.** Simulated players answer every text and knock at once and never get distracted, and a simulation can't say whether something is fun. It says when things happen, how much time is empty and where the money ends up. The fun check is still the judge.

## The options

A build week is about 20 hours, as in the [demo plan](../demo/one-room-demo.md). Every option was played with the tables as they are except for the change named.

| Option | Build cost | First sale | Careful rent | Careless rent | Turned down | Nothing to do, days 1 to 4 |
| --- | --- | --- | --- | --- | --- | --- |
| As the tables are | none | day 5, 44 min | $104 | 0 of 100 | 9 | 36.7 min |
| A. `BiologySpeed` 24 and `FirstDay` 4 | none | day 4, 35 min | $104 | 63 of 100, $2 | 0 | 30.4 min |
| B. 12 real minutes a day | none | day 5, 35.5 min | $104 | 0 of 100 | 9 | 29.4 min |
| C. Texts wait for the harvest (`FirstDay` 5) | none, or half a week as a proper gate | day 5, 44 min | **$37** | 0 of 100 | 0 | 36.7 min |
| D. The starter pot holds a 1-day sprout | about 4 hours | day 4, 35 min | $104 | 100 of 100, $37 | 6 | 30.3 min |
| E. Sleep through the wait (sleeps when idle) | about 4 hours | day 5, 7.3 min | $104 | 0 of 100 | 0 | 0.2 min |
| F. A stash jar of 4 g | about 8 hours | day 2, 16.9 min | $139 | 100 of 100, $5 | 6 | 33.4 min |
| F. A stash jar of 8 g | about 8 hours | day 1, 7.5 min | $171 | 100 of 100, $37 | 6 | 33.6 min |
| F. A stash jar of 11 g | about 8 hours | day 1, 7.5 min | $206 | 100 of 100, $69 | 3 | 30.2 min |
| **E and F (8 g), recommended** | **about 12 hours** | **day 1, 7.5 min** | **$171** | **100 of 100, $37** | **0 to 6** | **4.8 to 33.6 min** |

Careful players paid rent in all 100 weeks of every option. The full printout, with the casual player and a few more combinations, is at the end.

### A. Tune the grow and the first texts

Set `BiologySpeed` to 24 in the `VersionOne` row of `DT_PlantRules`, and every regular's `FirstDay` to 4 in `DT_Customers`. The week playthrough found this as its best lever.

- **Gains:** free; the first sale moves to day 4 at 35 minutes, inside the target; no texts are turned down, because the first text comes with the harvest close.
- **Costs:** days 1 to 3 are still empty, only one day shorter. Every grow speeds up, so the second plant ripens before rent day. The casual player drops to $37, because their harvest now lands under the 21 g cliff the week playthrough found (no second quarter for Lenny).

### B. Shorter days

Set `RealMinutesPerGameDay` to 12.

- **Gains:** free; everything is a fifth shorter, so the first sale comes at 35.5 minutes.
- **Costs:** the quiet shrinks in proportion but keeps its shape. The knock window, the chores and the first-ten-minutes teaching all get squeezed too: a regular waits at the door for 60 real seconds instead of 75.

### C. Texts wait for the harvest

No regular texts until there's something to sell. As data, every `FirstDay` set to 5. As a proper rule, a gate in the selling model that holds the texts until the first bag exists, about half a build week with tests. Version 3 already does this through the story: Lenny's first text starts on `Story.Tutorial.RulesDone`, after the harvest is named.

- **Gains:** the phone never says "no" before there's product.
- **Costs:** the careful player ends the week with **$37 instead of $104**. A regular's wish to buy grows from their `FirstDay`, so holding back their texts also holds back their wanting, and Lenny doesn't come back for a second quarter before rent. Any gate has to keep the wish growing while the texts wait. On its own it also leaves the days just as empty.

### D. The starter pot holds a sprout

The kit's pot arrives with a seedling already a day old. Schedule I opens this way: the RV's pots already hold planted seeds, and the first advice in its beginner's guide is to water them ([Switchblade Gaming](https://www.switchbladegaming.com/schedule-i/beginners-guide-2/)). It needs a new `DT_GameRules` column and the server growing the starter plant for that many hours when the run starts.

- **Gains:** the first sale moves to day 4 at 35 minutes; the careless player pays rent every time, with $37 left, because the sprout's first day was grown with care.
- **Costs:** there's no seed to plant on day 1, and planting is the first hands-on moment the first-ten-minutes design teaches from. Days 1 to 3 stay empty. And the size is delicate: a 12-hour sprout ripens at 10 a.m. on day 4, a careful player cuts it in its first ripe hour at 19.5 g, falls off the 21 g cliff and ends with $37.

### E. Sleep through the wait, and say so

The mattress already ends the day and moves the clock to the next morning (feature 16). Add one thing: when nothing needs doing for a little while (the plant is fine, no text is waiting, no knock is due today), the game shows that lying down at noon is fine. The [first-ten-minutes design](../demo/first-ten-minutes.md#nudges-for-a-player-who-stalls) has worked out how, without any text: by day the mattress prompt reads "Hold E  Sleep until morning", and after 45 real seconds with nothing pending Ash yawns and a beam of sunlight falls across the mattress. Its cost is part of feature 16.

- **Gains:** for a player who sleeps whenever there's nothing to do, the empty time in days 1 to 4 drops from 36.7 to 0.2 real minutes, money doesn't change, and texts that arrive while they sleep cost nothing (the regular texts again later). This is the loop Stardew Valley uses for the same four days: its first parsnips also take four days, and the player does the chores, goes to bed and wakes up to see what grew ([StrategyWiki](https://strategywiki.org/wiki/Stardew_Valley/First_Spring)). Version one's plant looks different every morning, which is the point of feature 4.
- **Costs:** on its own it makes the first week very short (24 awake minutes to rent day for that player) and the first sale still waits for day 5. The first 7 minutes of play have no selling in them.

### F. A stash jar in the closet: an earlier small sale

`FrontedProductGrams` in the `VersionOne` row goes from 0 to a few grams, and `FrontedDebtUSD` stays 0: a stash jar of ready buds on the closet shelf, labeled Plumber's Choice. The column, the name and the jar already exist for the full demo, where Plumber fronts an ounce on credit (`Tut_FrontedOunce`, version 4). Version one keeps it small and free, and doesn't say who Plumber is. Version 3 answers that when Plumber's first text arrives, and version 4 adds the bill.

The [first-ten-minutes design](../demo/first-ten-minutes.md#if-the-starter-stash-goes-in) puts it beside the seed packet, so it's found with the kit (beats S1 to S8). The cash jar is a pickle jar by the door, and the game's lines already call it *the jar*. So everything that names this one says *stash jar* or *Plumber's Choice*, and never just *the jar*.

To build it: the game spawns the stash jar as a container holding that many grams (feature 8 already gives containers a weight, and feature 9 weighs from them), and the label's name fills `{ProductName}` until the player names their own harvest, so the naming moment stays with the first harvest. The save code already writes a container of buds, so the stash jar needs nothing new there.

| Stash jar | What it covers | First sale | Careful rent | Careless rent |
| --- | --- | --- | --- | --- |
| 4 g | one eighth | Kai, day 2, 16.9 min | $139 | 100 of 100, $5 |
| 8 g | Lenny's quarter | Lenny, day 1, 7.5 min | $171 | 100 of 100, $37 |
| 11 g | a quarter and an eighth | Lenny, day 1, 7.5 min | $206 | 100 of 100, $69 |

Each size leaves a little over the bag, so a careful hand can weigh an exact bag from it.

- **Gains:** the selling loop that the fun check is betting on (scale, bag, door, haggle, cash jar) is taught on day 1, when the stakes are low. The story page already imagines the first sale this way: through the chain lock, to Lenny with an envelope marked "plant money", whose door scene is written for version one. The waiting days then mean something: each text turned down is now a sale the player knows the value of, which is a reason to go and look at the plant, the first thing the fun check watches for. It also makes the first rent tight but payable for a careless player, instead of impossible. And with 8 g there's a small first choice with no new system: Lenny's quarter tonight, or two eighths for whoever texts next.
- **Costs:** the first sale isn't the player's own harvest, so it may get less of a reaction. Rent gets looser for careful players ($171 left). Rent can't fix that: at $200 careful players keep $131 but careless players can't pay at all, 0 of 100. No single number can make rent tight for both, because the $134 gap between them is the reward for growing well. On its own the stash jar barely shortens the quiet (36.7 to 33.6 minutes).

### G. Plumber's lessons in version one

Pull the version 3 tutorial texts forward. About a build week, for a scene player that runs `DT_StoryScenes` on the phone. As the table above shows, they all land on day 1 or at the harvest, so they don't touch days 2 to 4. Teaching belongs to the first-ten-minutes design; this isn't a pacing fix.

### H. Things to do while it grows

A second plant slot (#276), one early upgrade (#259), drying and curing (#17) and a legal part-time job (#108) would all give the waiting days real work. They belong to versions 4 and 5. The demo plan already names #259 and #276 as the first ideas to pull forward if fun check testers ask for something to spend money on, so they stay there.

### Also measured

- **`StartWater` 0.4** (proposed by the first-ten-minutes design, because the soggy start teaches first-timers to overwater): the careless player pays rent 66 times in 100 with $2 left, and the careful player doesn't change. With the 8 g stash jar as well, the careless player ends with $69. You chose it on 21 December 2026, so version one's pot now starts at 0.4.
- **Regulars waiting 2 hours at the door** instead of 1: the first-ten-minutes design has since set `DoorWaitMinutes` to 120 in the `VersionOne` row, and every number on this page was measured again with it. Nothing changed, because simulated players always answer at once. How long a first-timer at the scale needs is a playtest question.

## Recommendation

**E and F together, with an 8 g stash jar, plus two more turned-down replies for each regular.**

Neither works alone. The stash jar fixes the first sale and gives the wait some stakes, but it barely shortens the quiet. Sleep removes the quiet, but leaves the first sale on day 5. Together the first sale lands on day 1 for every kind of player, a player who sleeps through the waits reaches their own first harvest sale at 15 real minutes, and the careless player pays rent with $37 left instead of being evicted.

The 30 to 45 minute target in the demo plan then needs new words. I'd suggest: **the first sale on day 1, and the first sale from your own harvest within 45 minutes.**

**Why 8 g and not 4.** At 4 g the first sale waits until Kai on day 2, and Lenny's first door scene, the funniest in version one, is no longer the first sale. At 11 g everyone has a lot of free money and fewer texts to turn down, so the wait loses its stakes.

**With `StartWater` 0.4 as well,** which you also chose, careless players end the week with $69 instead of $37. Judge rent at the fun check rather than retune now. If it turns out too loose there, the stash jar is the knob: 4 g puts the careless player back at $37, at the price of the first sale moving to day 2.

**What to watch at the fun check:**

- **Where the first reaction comes.** If testers light up at the stash jar sale and shrug at their own harvest, Plumber's Choice is covering for the plant: shrink it to 4 g, or take it out.
- **Whether they sleep.** If testers sit through empty stretches without going to bed, the hint shows too late or too quietly. If they sleep through everything and never look at the plant, it shows too soon.
- **Whether they check on the plant without being told.** The stash jar sale and the turned-down texts after it are meant to make them, because now they know what each day of waiting costs.

## What was applied

The recommended changes went in after this page, in one commit of their own, once you chose them. It changed:

- `Data/Core/DT_GameRules.csv`: `FrontedProductGrams` 8 in the `VersionOne` row, with its note. `FrontedDebtUSD` stays 0.
- `Data/Story/DT_Barks.csv`: two more turned-down replies each for Lenny, Kai and Nadia, and a line for looking at the stash jar, so its name can be read on day 1.
- `Data/Story/DT_StoryScenes.csv`: Plumber's version 4 line "the jar on the shelf is mine" says "the jar in the closet", so it can't mean the cash jar.
- `Data/Story/Tokens.csv`'s note on `{ProductName}`, and the demo script, rebuilt by `python3 Tools/story.py build`.
- `CHANGELOG.md`: one line under **Unreleased**.
- The demo plan's tuning target, feature 9's note about the stash jar, feature 16's note about sleep, the data README's tuning checks and the story page's decision about the fronted ounce, updated to match.

The sleep hint isn't in the commit, because the first-ten-minutes design already has it.

**The balance sweep, since.** The [balance sweep](../balance/week-one.md) used to judge the first sale against the old 30 to 45 minute target. It now judges the new one: the first sale on day 1, and the first sale from your own harvest within 45 real minutes (`Tools/balance/targets.csv`). Its report was rerun with the stash jar in, and finds no disagreements between the systems.

**The first text, since.** In the measured runs Lenny's first text came late in the morning of day 1 in one run and close to 6 p.m. in others, so the phone could stay silent for almost seven real minutes. Playing it on a phone made that plain. A regular's very first text now comes before noon (`FirstTextBeforeHour` 12 in the `VersionOne` row): 1.9 to 3.0 real minutes in over 100 runs, and 2.5 typically. The dice fall the same, so a knock only moves where the first text used to come after 5 p.m. and left it fewer hours to pick from: Lenny's in 10 of those runs, usually by an hour either way. The typical first sale, the rent and the money on this page come out the same. The quiet minutes in days 1 to 4 drop by about two, to 31.5 for the careful player who stays up and 2.6 for the one who sleeps when idle.

**To check it:** run `bash Tools/test-sim.sh`. The week test's *as the tables are* row now shows the first sale on day 1. Every other row is the tables, with the stash jar and `StartWater` 0.4, plus the change it names. The *before* row puts both back and matches the first row of the printout below. There's nothing to try in the editor yet, because the stash jar, the scale and the mattress are features 8, 9 and 16, which aren't built.

## Decisions

All decided on 21 December 2026, as recommended:

1. **A stash jar of Plumber's Choice in the closet in version one:** 8 g, free, with no debt.
2. **Sleep is the way to skip a wait,** taught by the mattress prompt and its nudge in the [first-ten-minutes design](../demo/first-ten-minutes.md#nudges-for-a-player-who-stalls).
3. **The tuning target** is "the first sale on day 1, and the first sale from your own harvest within 45 minutes".
4. **`StartWater` 0.4** in the `VersionOne` row of `DT_PlantRules`, from the first-ten-minutes design. With the stash jar, careless players pay the first rent every time with about $69 left.

## Content rules

Plumber's Choice is the design's own invented name. A web search in December 2026 found no strain or brand called that; the nearest were Plumberry and Plumber's Krack. Nobody gains anything from using product, every regular is an adult, and nothing here describes a real-world method. The stash jar is free in version one and carries no debt until version 4 brings Plumber's bill.

## The full printout

From `bash Tools/test-sim.sh`, 21 December 2026, before the stash jar and `StartWater` 0.4 went into the tables. Run it now and every row starts from both, and the *before* row gives this printout's first row again. Rent columns show weeks of 100 that paid it and the cash left in a typical one. "no'd" is texts turned down before the harvest; "stash sales" is bags sold from the stash jar; "quiet d1-4" and "longest quiet" are real minutes with nothing to do in days 1 to 4; "awake week" is real minutes awake from day 1 to rent day.

```
                                                       first sale    own first   careful      casual       careless     texts  stash quiet  longest awake
    change (careful player unless named)               day, real min sale        rent, left   rent, left   rent, left   no'd   sales d1-4   quiet   week
    as the tables are                                  d5 44.4       d5 44.4     100 $104     100 $104       0 -        9      0     36.7   8.1     66
    tune: BiologySpeed 24, FirstDay 4                  d4 35.0       d4 35.0     100 $104     100 $37       63 $2       0      0     30.4   2.5     66
    texts wait for the harvest (FirstDay 5)            d5 44.4       d5 44.4     100 $37      100 $37        0 -        0      0     36.7   8.1     66
    shorter days (12 real min a day)                   d5 35.5       d5 35.5     100 $104     100 $104       0 -        9      0     29.4   6.5     52
    kit pot holds a 1-day sprout                       d4 35.0       d4 35.0     100 $104     100 $104     100 $37      6      0     30.3   8.1     66
    sleep when there's nothing to do                   d5  7.3       d5  7.3     100 $104     100 $104       0 -        0      0     0.2    0.1     24
    tune, and sleep when idle                          d5  7.3       d5  7.3     100 $104     100 $104      63 $2       0      0     0.2    0.1     24
    a stash jar of 4 g in the closet                   d2 16.9       d5 45.0     100 $139     100 $139     100 $5       6      1     33.4   8.1     66
    a stash jar of 8 g in the closet                   d1  7.5       d5 44.4     100 $171     100 $171     100 $37      6      1     33.6   8.1     66
    a stash jar of 11 g in the closet                  d1  7.5       d5 44.4     100 $206     100 $206     100 $69      3      2     30.2   8.1     66
    stash jar of 8 g, rent $200                        d1  7.5       d5 44.4     100 $131     100 $131       0 -        6      1     33.6   8.1     66
    stash jar of 8 g, sleep when idle                  d1  7.5       d5 15.4     100 $171     100 $171     100 $37      0      1     4.8    2.5     32
    pot starts less wet (StartWater 0.4)               d5 44.4       d5 44.4     100 $104     100 $104      66 $2       9      0     36.7   9.4     66
    stash jar of 4 g, StartWater 0.4                   d2 16.9       d5 45.0     100 $139     100 $139     100 $37      6      1     33.4   9.4     66
    stash jar of 8 g, StartWater 0.4                   d1  7.5       d5 44.4     100 $171     100 $171     100 $69      6      1     33.6   9.4     66
    stash jar of 8 g, StartWater 0.4, sleep when idle  d1  7.5       d5 15.4     100 $171     100 $171     100 $69      0      1     4.7    1.9     32
```

A careful player's week with the 8 g stash jar, from the test *a careful player's week with a stash jar of 8 g in the closet*:

```
      day 1 07:00  planted a seed (2 left)
      day 1 11:10  Lenny texted for 7 g around 21:00: accepted
      day 1 21:00  sold Lenny 6.957 g for $67
      day 2 10:30  Kai texted for 3.5 g around 21:00: nothing to sell, turned down
      day 2 19:00  the plant started flowering
      day 3 12:50  Nadia texted for 3.5 g around 18:00: nothing to sell, turned down
      day 3 17:30  Kai texted for 3.5 g around 21:00: nothing to sell, turned down
      day 4 13:50  Nadia texted for 3.5 g around 18:00: nothing to sell, turned down
      day 4 16:00  Lenny texted for 7 g around 20:00: nothing to sell, turned down
      day 4 17:00  Kai texted for 3.5 g around 19:00: nothing to sell, turned down
      day 4 22:00  the plant is ripe (the player is asleep)
      day 5 07:00  cut and trimmed the plant: 23.39 g, trim 1
      day 5 18:00  sold Nadia 3.465 g for $35
      day 5 20:00  sold Kai 3.472 g for $35
      day 5 21:00  sold Lenny 6.968 g for $67
      day 7 18:00  sold Lenny 6.986 g for $67
      day 8 00:00  rent paid: $160, $171 left in the jar
```
