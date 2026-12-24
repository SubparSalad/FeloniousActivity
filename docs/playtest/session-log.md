# The session log

While somebody plays, the game writes a plain text file with one line for each thing that happens: a seed planted, a pinch put on the scale, a text answered, a knock. Afterwards `Tools/replay-session.sh` plays the whole session again through the real simulation and prints a page of facts to read beside your notes.

**Status: the simulation's half is built and tested.** The format, the replay and the report are in the repository and checked on 200 simulated weeks. The browser version already writes it ([step through a run](step-through.md#on-your-phone-from-the-browser-version)). The Unreal game's half, which writes the lines while somebody plays, is a job for [build week 9](../guides/build-weeks/weeks-05-09.md), just before Checkpoint A. [What to ask Claude](#hook-it-up-in-week-9) is below.

## Why not just write notes

You can't watch and count at the same time. The log gets the times, the grams and the prices right, so your eyes can stay on the person.

A list of events alone would leave things out, though: how dry the pot was when they watered it, or how many minutes had nothing in them. Those live inside the simulation. So the log holds enough to play the session again: a copy of the save at the start, and then every call the game made into the simulation, with its exact numbers. The replay makes the same calls in the same order and ends up with the same plant, bags and cash. Then it can answer questions nobody thought of on the day.

It also **checks itself**. Anything the replay works out that the log also says has to match: a harvest's weight, a text's time, a sale. If they don't, either the game forgot to log something or a table changed, and the report names the first line where they part ways. From week 9 on, that makes every session you log a test of that week's wiring too.

## See one now

You don't need Unreal for this. One of the simulated players can write a log:

```fish
bash Tools/replay-session.sh --example casual
```

The whole log it played is kept in `Saved/Playtest/examples/casual.log`, which Git ignores. A few lines from such a log, from the first evening:

```
153125 665 0 Order.Requested order=1 customer=Lenny package=Quarter visit=1260
156250 670 1 Order.Answered order=1 accept=yes
156250 670 1 Craft.Scale.Added scale=Scale tray=Tray1 grab=handful grams=0.81489706
```

Each line starts with three numbers and a name:

| Part | In the first line | Means |
| --- | --- | --- |
| Real time | `153125` | Thousandths of a second since the sitting began, so 2 minutes 33 seconds in |
| Game time | `665` | In-game minutes since midnight on day 1, so 11:05 a.m. on day 1 |
| Player | `0` | 0 is the game itself, 1 is the host, 2 and up are guests |
| What happened | `Order.Requested` | The same dotted names as the shared event list |
| Details | `order=1 customer=Lenny` | Whatever that kind of line needs |

A line that begins with `#` is a note, and the replay skips it. One kind counts: a run from the [browser prototype's Sandbox](../../Tools/prototype/README.md#try-a-different-number) begins with a line such as `# numbers Rent=200 GrowSpeed=28`. `Tools/replay-session.sh` then plays it by those numbers and reports it apart from the others.

## Start a log

The log is off unless you ask for it, so nobody's game ever writes one by surprise.

| Where | How |
| --- | --- |
| In the editor | Type `fa.SessionLog D1` in the console as soon as you press Play, before you touch anything |
| A packaged build | Start it from a terminal with the tester's label: add `-SessionLog=F1` after the name of the `.sh` in the build's folder |

The label is `F1`, never a name ([how labels work](findings.md#names-for-testers-and-findings)). Each sitting gets a file of its own, named with the label, the date and the time:

- in the editor: `Saved/Playtest/` in the repository folder, which Git ignores,
- in a build made for testers (Shipping): `~/.config/Epic/FeloniousActivity/Saved/Playtest/`,
- in a test build for yourself (Development): `Linux/FeloniousActivity/Saved/Playtest/` inside the build's folder.

If somebody quits and carries on later, the second file starts from the save as it was, and both can go in the report.

## Read the report

```fish
bash Tools/replay-session.sh ~/Dev/Playtests/F-fun-check/F1.log
```

It takes about ten seconds and changes nothing. Give it several logs and the testers print side by side. In the last columns, in brackets, are the simulated players they were most like, playing the same tables. If somebody did far better or worse than their simulated twin, that's worth a look.

| Part | What it tells you |
| --- | --- |
| **The top lines** | Whether the replay agrees with the game, and which simulated player they were closest to |
| **Firsts** | When each first happened, in real time and by game day, next to its target. The targets are in `Tools/playtest/targets.csv` |
| **The plant** | On how many days they went to look at it before the game sent them (a nudge that day, or a plant line in the summary the night before), how they watered, and how much of its life it spent thirsty, soaked or too near the lamp |
| **The table and the door** | Bags and how exact they were, grabs and seconds for a typical bag, sales, haggles, sales lost and why, and the rent |
| **Real time awake** | Where the minutes went: doing something, something waiting to be done, waiting for a knock, or nothing at all |
| **Day by day** | The same for each day, then every watering and every sale. "Nudged" beside a day's looks means the game sent them |

**Doing something** counts ten seconds from each thing they did, because the log can't see somebody thinking. **Nothing needed doing** isn't the same as bored: they may have been enjoying the view. Your sheet says which.

**To see why a number came out as it did,** [step through the run](step-through.md): the same log as a page in your browser, one moment at a time, with `bash Tools/replay-session.sh --walk F1.log`.

[Findings](findings.md#from-a-finding-to-a-number) goes from each of these rows to the number that moves it.

### When the replay disagrees

| It says | Usually |
| --- | --- |
| *The replay parts ways with the game* at a line | A table changed since the session. Play it with the tables of the build they played, with that build's commit: `bash Tools/replay-session.sh --tables a1b2c3d F1.log`. If it still disagrees, the game made a call and didn't log it. Give Claude the first line it names |
| *The replay parts ways with the game* in a log from before 24 December 2026, at an order whose price was changed between the yes and the knock | Nothing is wrong. The price used to be fixed at the knock, and now it's fixed at the yes. That rule is in code, so `--tables` can't bring it back: check out the build they played and run the report there |
| *Skipped or missing* | A line it couldn't read. The rest still counts |
| *This build had no phone, jar or rent* | A log from before week 14. Only the plant and the table are in the report |
| *Cut off mid-line* | The game crashed, or was still running. Everything up to there counts |
| *This log can't be played again* | It has no copy of the save at the start, or a newer game wrote it |

When the replay disagrees, the times, sales, bags and rent still hold, because they come straight from the log. The plant's thirst and the waking minutes may be off.

## Hook it up in week 9

Do this after the lamp works and before Checkpoint A. It's an evening. Ask Claude:

> Build the session log's game side from docs/playtest/session-log.md, on a branch called `mcp/session-log`. Make a Game Instance Subsystem called Session Log in the FeloniousSim plugin that writes the lines from Playtest/SessionLog.h to a new file in Saved/Playtest/. Only the server writes, and only after `-SessionLog=<label>` on the command line or `fa.SessionLog <label>` in the console. Begin with SessionSim::Started and one SessionSim::State line for each component's save section: give each component a function that returns its section even while Save And Load is off. Then add the lines in "Who writes which line" for everything that exists so far, each one right after the call it describes, with the numbers the server really used. Write each line to disk as it happens. Follow "Four rules that keep it replayable". Add an automation test that plays a few in-game hours with a log on and reads it back with SessionSim::ParseLog with no problems. Then tell me how to start a log, and run Tools/replay-session.sh on my first one.

**You should see:** a new file in `Saved/Playtest/` that grows while you play, and a report that says *the same plant as in the game*.

**From then on,** each week adds its own lines from the table. Before you tick a week's **Done when**, play a day with the log on and run the report. *The same plant, bags and cash as in the game* means the week's wiring is right.

## Four rules that keep it replayable

1. **Every call into a model gets a line, in the order the calls were made.** That includes the calls the clock makes. If the game calls it and the log doesn't say so, the replay goes its own way from there.
2. **Log what the server used and not what the player asked for.** If a pour was capped, log the capped amount.
3. **The minute is the simulation's own.** The selling code moves in steps, so for a price, an answer or a bag, use the minute the Economy component had reached.
4. **Never change what a name or a detail means.** Add a new one, or raise `FormatVersion` in `SessionLog.h`, so an old log is never misread.

## Who writes which line

Each has a function in `Playtest/SessionLog.h` that fills in the details, so the game and the replay can't disagree about spelling.

**The start of the file**

| Line | Written by | Details |
| --- | --- | --- |
| `Session.Started` | Session Log | The format's version, the build (its commit), the `DT_GameRules` row and the tester's label |
| `Session.State` | Session Log, once for each save section that exists: pots, trays, scale, bags, supplies, and from week 14 the money, orders, bills and regulars | The section, exactly as [the save](../../Plugins/FeloniousSim/Saving.md) would hold it, random rolls included |

**What was done to the simulation.** The replay does these again.

| Line | Written by | From week |
| --- | --- | --- |
| `Grow.Seed.Planted`, `Grow.Pot.Cleared` | Plant Growth, on **Plant Seed** (with `ripen`, the seed's own head start or delay, where the rules have one) and when the pot is emptied | 9 |
| `Grow.Plant.Watered` | Plant Growth, on **Add Water**, with the share of the pot poured, and `capfuls` when plant food was in the can | 9 |
| `Grow.Lamp.Set` | Plant Growth, on **Set Lamp**, once the player lets go of the chain. If the lamp moved and an hour is about to pass, before that hour | 9 |
| `Grow.Hours.Passed` | Plant Growth, on **Advance Game Hours**, with the hours. A night can be one line. `lamp=no` when a timer had the lamp off, and `lit=yes` when the room's light reached the plant in a way that counts; neither is written otherwise. A pot beside the middle, or under two lamps, adds `side`, `spread`, `hung` and `high` (where it stands, where the lamp hangs and how high), and `hung2` and `high2` for the second lamp | 9 |
| `Grow.MaleFlowers.Picked` | Browser game only so far: the male flowers after broken nights are picked off | |
| `Grow.Plant.Harvested` | Plant Growth, on **Harvest Into**, with the clean cuts, the trim and the grams | 10 |
| `Craft.Hours.Passed` | Product Batch, on **Advance Game Hours** | 10 |
| `Craft.Scale.Added`, `Craft.Scale.Taken` | The scale, for each handful, pinch or crumb, with the grams it really moved | 11 |
| `Craft.Bag.Sealed` | The scale, with the target, the reading and the true weight. Bags count from 1, and any on the shelf at the start come first | 12 |
| `Order.Answered`, `Sale.Price.Set` | Economy, on **Answer Order** and **Set Price Per Gram** | 14, 17 |
| `Visitor.Answered`, `Sale.Bag.Offered`, `Sale.Haggle.Answered`, `Visitor.SentAway` | Economy, on **Answer Door**, **Offer Sealed Bag**, **Answer Haggle** and **Send Away** | 16, 17 |
| `Sale.Bag.Offered` with `weighed=yes`, `Sale.Haggle.Answered` with `text=yes` | A bag asked at what it weighs, and an answer to a push on the phone ([the price at the door](../mechanics/16-the-price-at-the-door.md)). `Sale.Extra.Refused` and `Sale.Push.Settled` are what came of them | None |
| `Time.Sleep.Started`, `Time.Sleep.Ended` | The mattress | 20 |
| `Time.CameBack` | The browser game only, when a regular's text is waiting for somebody back after a day away. The replay sends the same text ahead of its hour | None |

**What came of it.** The replay works these out for itself and checks them.

| Line | Written by | From week |
| --- | --- | --- |
| `Grow.Plant.StageChanged` | Plant Growth, on **On Stage Changed** | 9 |
| `Order.Requested`, `Order.Declined`, `Order.Expired`, `Order.Offered` (you offered a smaller bag), `Order.Offer.Answered` (`takes` or `waits`), `Visitor.Arrived`, `Visitor.Left`, `Sale.Countered`, `Sale.Completed`, `Sale.Lost`, `Rent.Reminder`, `Rent.Paid`, `Rent.Missed`, `Demo.Ending.Evicted`, `Time.Day.Ended` | Economy, one for each event it sends out: hand the event to `SessionSim::Happened` and write what comes back | 14 |

Version 3's regulars add `Visitor.Waiting`, `Sale.Tipped`, `Sale.Credit.Repaid`, `Regular.Referred`, `Regular.Remembered` and `Regular.Stopped` the same way, and version 4's pre-rolls add `Sale.PreRolls`, with nothing more to do. An event with no name yet is written as `Selling.Event` with its number, so none is ever lost.

**What only the game can see.** The report uses these, and the simulation doesn't.

| Line | Written by | From week |
| --- | --- | --- |
| `Grow.Plant.Checked` | The player's look-at code on the server: within reach of the pot, looking at the plant for a full second. Once per look | 9 |
| `Room.Closet.Opened` | The closet door | 9 |
| `Teach.Nudge.Played` | Whatever plays the [nudges](../demo/first-ten-minutes.md#nudges-for-a-player-who-stalls), with the step's name. The day summary writes one too when it shows a plant line, with the line's situation (`Summary_Thirsty`), before the player wakes. Money lines don't count | whichever week adds the nudge; 21 for the summary |

A line the replay doesn't know is kept and ignored, so you can log anything else from the shared event list that you're curious about.

## Privacy

- The file stays on the PC the game ran on. The game sends it nowhere. If you ask Claude to read it, what Claude reads goes to Anthropic, the company that makes Claude, and the [tester notice](../legal/privacy-notice.md#part-1-for-testers) says so.
- It holds a label, never a name. The product name the player types is left out, because people type their own names, and so is the date (it's only in the file's name).
- Tell every tester about it before they play. The [script](running-a-session.md#what-to-say-first) has the words. If they'd rather not, leave the log off.
- Logs don't go in the repository, which is public. They live in `~/Dev/Playtests/`. Delete a tester's if they ask.
- It's a tool for people who agreed to test. If a public demo should ever send anything home, that's a new decision, with its own screen where players choose.

## What it can't do

- **It doesn't record the picture.** It says they stood at the pot for a second and not where they looked before that. If you want that too, ask the tester whether you may record the screen, and keep the recording with the log.
- **It doesn't know why.** That's what the sheet and the talk are for.
- **It plays version one.** Heat, the police, the front business and skills have their own models. Each will need its own lines when it reaches the game, and a skill that changes a sale or a bag has to go on that line too. Until then the replay notices and says where.
- **It's small.** A whole simulated week with every pinch in it is under 50 KB, so there's no reason to leave anything out.
