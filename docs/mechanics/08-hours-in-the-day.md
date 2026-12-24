# M8. Hours in the day

**In one line:** time is the first thing you're short of, not money. Every upgrade buys back time, and pays for it with a sound, a smell, a bill, a receipt or a way to break, so growing the business slowly turns doing the work into managing it.

| | |
| --- | --- |
| **Fits** | Version 4 (the first upgrades, such as the outlet timer) and version 5 (#108 a legal part-time job). Stage 3 adds the cover life. Update 1 and Update 2 climb the ladder to grow setups and hired help. |
| **Builds on** | #263 time passing, #101 meeting windows, #108 a cover life that counts, #259 one early upgrade, #99 no menu busywork, #233 grow setups, G26 hired workers and G27 automation from the growing design, the `DT_Equipment` table, and 383 and 386 in the 500-idea list (day-job shifts, tiredness that shows in your hands) |
| **New here** | A time card in the day's summary, a rule every upgrade must pass, and the ladder as the path from doing to managing |
| **Size** | About 1 week for the first cut in version 4 |

The similar-games research names a late game that changes the job as one of the gaps nobody fills: other games end in timers or turn into a slog. This is the frame that makes the job change on purpose, one rung at a time.

## How it plays

Version 5, a Tuesday. You wake at 7. Check the plant, water it, switch the lamp on. Bag what's left from the weekend. Your shift at the garden center is 10 to 4 (#108), and Kai's window is 5 to 7. You get home at 4:20, switch the lamp... it's been on all day, which was the point, but now it needs to go off at 10, and Nadia's window is 9:30 to 10:30.

The $9 outlet timer means never thinking about the lamp again. The cheapest upgrade in the game, and it feels like a raise. Then one week it sticks on, the plant gets no dark period, and you only notice because the leaves look wrong (#255).

The day summary gets a new line, a time card: *Grow 1h 10m. Selling 45m. Work 6h. Travel 40m. Sleep 7h.* After a few weeks you look at it the way you look at the cash jar.

## The rules

**Chores take in-game time.** Each chore has a time in in-game minutes. In version one's day, an in-game hour passes in about 37 real seconds, so these are the minutes the clock moves while you do them by hand.

**The day has fixed blocks you can't be in two of.** Your shift, the customers' windows (#101), sleep, and the plant's needs at set times. Most of the pressure comes from overlaps, not from how many minutes you have.

**Every upgrade passes one rule.** To go in the game, an upgrade must:

1. Save at least a third of the time of the chore it replaces, or remove a fixed time you had to be somewhere.
2. Add at least one cost besides its price: power, noise, smell, a receipt or online order that leaves a trail, a person who knows, or upkeep.
3. Have one way to fail that you can see coming if you look.

An upgrade that fails the rule is either busywork or a free win, and both are boring.

**The ladder.** Each rung takes over a chore and adds what the rule says. These examples use rows already in `DT_Equipment` where they exist.

| Chore | By hand | First rung | What it costs besides money | How it fails |
| --- | --- | --- | --- | --- |
| Lamp on and off | Flip it twice a day at set times | `Timer_Outlet` ($9, version 4) | Nothing much: it's cheap on purpose | Sticks on or off (G14) |
| Watering | The can, every day or two | A wick reservoir | Upkeep: refill it | Overfilled, it floods (#268) |
| Smell | Open the window, cook dinner | `Exhaust_FilterKit` ($70, version 2) | 28 W, 30 dB all night, a filter to replace | The filter wears out and smell comes back slowly |
| Trimming | Scissors over the tray | A hired trimmer (G26, Update 2) | A person who knows | They skim or talk (#174) |
| Bagging | By hand, bud by bud (M1) | Bags made the night before | Bags in the room at a knock (M4) | Pre-made bags sit there to be found |
| Selling | The door, in windows | A runner (Update 2, see [the crew](../design/crew.md)) | A person who knows, and their phone habits | They're late, they get stopped |
| Counting cash | Note by note (#69) | Bricks: `RubberBands_100` ($2, version 3) | A few minutes at the table for each, and a new band each time you open one to pay | A rushed brick has to be checked |
| Counting a lot of cash | Brick by brick | A money counter (529 in the 500-idea list) | It looks terrible in a search | None, but the search rule above is the cost |
| Change | From the jar (M6) | A float pouch | Small bills sit in one place | Runs empty mid-week |

**The time card.** The day summary (#230) shows the hours by activity. It's the honest scoreboard for this mechanic, and it makes the next upgrade's value obvious without a tooltip.

**Tired.** Staying up past a set hour makes the next day start tired: hands shake a little (Nerve, M9) and chores take longer. The game never forces sleep, but sleeping well is how you work well.

## How it connects

- **Growing:** the plant simulation already ticks hourly on the server. An upgrade is just a thing that does a chore at a set time, through the same requests a player would send.
- **Heat:** power, noise and smell from `DT_Equipment` go straight into smell (M2) and the heat events. The rule makes sure each rung adds one.
- **Economy:** the day job is a source of clean money and a time cost. Upgrades are a money sink with a reason.
- **Story:** Mom asks why you sound tired. Pruitt notices the electric bill.
- **The late game:** by Update 2 the time card says *Grow 0h. Managing 3h.* That's the job changing, and it's what the research says other games miss.

## Data it needs

| Table | Columns | Meaning |
| --- | --- | --- |
| `DT_Chores` (new) | `GameMinutes`, `SkillName`, `FixedTimeOfDay`, `AutomatedBy` | Every hand chore and what can take it over |
| `DT_Equipment` | `MinutesSavedPerDay` | What each upgrade gives |
| `DT_GearWear` (built) | `Life`, `Fails`, `SignsFrom`, `RepairsTo` and [the rest](../../Data/README.md#repairs-demo-version-5) | How it wears out, what you notice first and how well it can be fixed at home. Its rows are version 5, apart from the trim scissors and the scales in version 4; the timer's `Version` can go to 4 when this mechanic is built |
| `DT_GameRules` | `TiredAfterHour`, `TiredChoreMultiplier` | When staying up costs you |

## Build it small

- **Version 4.** Chores record their time, the summary shows the time card, and `Timer_Outlet` is the first rung, with its stuck failure.
- **Version 5.** The part-time job as a fixed block in the day, skipped with a short scene or played as a quick shift.
- **The rule as a check.** Add the three tests to the content checklist for any new equipment row, so the table can't fill up with upgrades that don't cost anything.

## Done when

- The day summary shows hours by activity, and the hours add up to the in-game day.
- Buying `Timer_Outlet` frees the lamp chore's minutes on the time card from the next day.
- Forcing the timer's stuck-on failure with a test key shows in the plant's look within an in-game day.

## Risks

- **Stress instead of fun.** Keep windows generous in version 4 and let difficulty presets (#218) widen them. The squeeze should feel like a puzzle, not a job you hate.
- **Optimal routines get solved.** Events (a late customer, a pipe, an inspection) break routines on purpose, so the time card never settles into one answer.

**Content rules:** chores and gear are generic household and garden items with invented brands (rules 1 and 6).
