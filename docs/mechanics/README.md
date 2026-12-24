# Mechanics worked out in depth

The design doc and the 500-idea list hold hundreds of ideas, most of them one line long. This folder takes ten mechanics and works each one out the whole way: how it plays moment to moment, the rules and numbers underneath, how it connects to growing, money, heat and the story, the data tables it needs, the smallest version worth building, and the test that says it's done. An eleventh, [M12](12-the-last-tenant-was-you.md), was picked from [a second round of ideas](#the-second-round) on 23 December 2026 and is worked out the same way.

Two of them have code already, built ahead and switched off: the plain memory under [M7's diary](../../Plugins/FeloniousSim/README.md#how-regulars-remember-in-short-demo-version-3) and the first slice of [M9, Nerve](../../Plugins/FeloniousSim/README.md#how-nerve-works-in-short). Version 3 needs that memory with or without M7, so cutting M7 drops no finished work: keeping or cutting it decides only the five extras [its page](07-regulars-keep-a-diary.md) lists. The rest isn't built, and nothing here changes version one. Each mechanic names the demo version or update it belongs to, so it waits there (CLAUDE.md's scope guard). They're numbered, M1 to M15 by now, so you can keep or cut them by number, the same way as the design doc. Kept ones get a # number when they move into the design doc.

**How numbers are written here:** #68 is an idea in the [design doc](https://claude.ai/artifact/Ptj1GLUosdvbepAJHhhn6y). A plain number with the list named, like "381 in the 500-idea list", is from [500 more game ideas](https://claude.ai/artifact/KoKkDEQtUAFFWdfYBT4E3S), whose numbers are different from the design doc's. G, L and O numbers are from the growing, law and outside-ideas designs listed in [docs/README.md](../README.md).

## The ten

| | Mechanic | In one line | Fits | Size |
| --- | --- | --- | --- | --- |
| M1 | [Bud by bud](01-bud-by-bud.md) | The harvest is real buds of different sizes, so an exact bag is a small puzzle | Version one (optional) or version 4 | 3 to 5 days |
| M2 | [Smell as air](02-smell-as-air.md) | Smell moves between rooms, and noses notice the change, not the level | Version 2 | 2 weeks |
| M3 | [The grapevine](03-the-grapevine.md) | Neighbors notice, remember, and warn you or call it in, depending on how they feel about you | Version 2, growing in stages 2 and 3 | 2 to 3 weeks |
| M4 | [Thirty seconds and a search](04-thirty-seconds-and-a-search.md) | Hiding is a packing puzzle, and the search is an officer with a time budget and an order you can learn | Version 2, then stage 2 | 2 weeks |
| M5 | [Who sent you?](05-who-sent-you.md) | Every new buyer is a bet, and both kinds of mistake cost you | Versions 2 and 3 | 1 to 2 weeks |
| M6 | [Making change](06-making-change.md) | Real bills in the jar, and change at a door held open on the chain | Version 3 | 1 week |
| M7 | [Regulars keep a diary](07-regulars-keep-a-diary.md) | Each regular remembers specific things you did, and their lines come from it | Version 3 | 1 to 2 weeks when it was sized. The plain memory is built since, so about 1 week of extras is left |
| M8 | [Hours in the day](08-hours-in-the-day.md) | Time is the first thing you're short of, and every upgrade buys it back at a price | Versions 4 and 5, stage 3, Updates 1 and 2 | 1 week to start |
| M9 | [Nerve](09-nerve.md) | Close calls rattle Ash's hands, and only ordinary life brings calm back | Version 5, starting in version 2 | 1 week when it was sized. The first slice is built since |
| M10 | [Lies are inventory](10-lies-are-inventory.md) | Every cover story is something you own, look after, and can lose | Version 5, stage 3, Update 3 | 1 day, then 2 weeks |

The sizes count only the extra work, on top of the version each mechanic belongs to. **None of that extra work is in the roadmap's count of weeks,** so every mechanic you keep makes its version longer. [What keeping them adds](#what-keeping-them-adds) has the sums.

## The second round

On 22 December 2026 five more ideas were put to the director as one line each, M11 to M15. **On 23 December the director picked M12.** The other four weren't picked for now. They keep their numbers and their one line here, with what would have to be settled before any of them is worked out.

| | Idea | In one line | Fits | Size | Where it stands |
| --- | --- | --- | --- | --- | --- |
| M12 | [The last tenant was you](12-the-last-tenant-was-you.md) | When a run ends with you leaving, your next run moves into the room you left: your note is under the floorboard, and the building talks about "the last one" | Version 6 | About 1 week | **Picked.** Worked out in full, waiting for version 6 |
| M16 | [The price at the door](16-the-price-at-the-door.md) | You name a price and they say yes, and now and then somebody tries to change it anyway, with a reason that is true or a bluff. Fat and thin bags let you charge more or less | The browser game first | Eleven small steps | **The director's own idea, 23 December.** Steps 1 to 6 of 11 are built: in the browser game the price sticks at your yes, the bag says its weight, and customers push at the door with a reason, with three ways to answer |
| M11 | Odd jobs that open doors | Short hands-on shifts, by day or night, that pay cash plus one useful thing: a key, a contact or a building's layout | Stage 3 | About 2 weeks for the first two jobs | Not picked for now |
| M13 | Made to order | Someone wants a certain strain and weight by a date, so you plan a grow around a promise | Stage 3 | About 2 weeks | Not picked for now |
| M14 | One bad night | Short standalone challenges, each a prepared save with a goal, such as "the search is at 9" | Stage 4 | About 1 week, then a few days each | Not picked for now |
| M15 | Sergeant moves in | Doreen's cat visits your room, and his ears turn before anyone knocks. He only changes pose when you look away, so he needs no walking animation | Version 2 | About 1 week | Not picked for now |

**Before any of the four is picked:**

- **M11** is close to two ideas you already have: 383 in the 500-idea list (day-job shifts as short hands-on minigames) and version 5's part-time job (#108). It also isn't needed to stop the evictions around day 18. [The economy test](../balance/long-game.md#which-systems-matter) fixes those with day work that already has a row, `OddJob` in `DT_DefenseWork`. What M11 would add is the hands-on shifts and what they open.
- **M13** needs a date that is at least one grow away. At the full game's pace the fastest strain's first crop is ready on day 21 ([two pacings](../design/progression.md#two-pacings)), so "two weeks out", as the idea was first written, can't be met by a grow started for the order.
- **M14** is close to 404 (a weekly demo challenge) and 718 (a 30-day challenge mode) in the 500-idea list. Pick one of the three, not all.
- **M15** lands in version 2, and so in stage 2, which has no weeks to spare. See the sums below.
- **M11 and M13** both land in stage 3, the fullest stage. Take one there at most.

## While you're away

[Page 13, While you're away](13-while-youre-away.md), is not one of the numbered ideas. It's the rules for Update 4's community servers: what happens to a crew's things while nobody in it is on. They're built ahead and switched off. It's page 13 of this folder, not M13: M13 above is Made to order, a different idea.

## Why these ten

Each one passes three tests:

1. **It goes deeper, not wider.** Each builds on ideas already kept or pending and works out the part they leave open. The table at the top of every page says what it builds on and what's new.
2. **It ties systems together.** Every mechanic here reads from at least one other system and feeds at least one more, through the shared event list.
3. **A beginner can build the first cut.** The simulation parts are plain C++ that automated tests can run without graphics, and every number is in a data table.

They also line up with what the [similar-games research](../research/similar-games.md) found:

| What the research found | Mechanics that answer it |
| --- | --- |
| Nobody does exact weighing where a short bag has consequences. Schedule I packs by count. | M1, M6, M7 |
| Nobody builds a case against you. Police elsewhere are chases and wanted meters, and Schedule I's police are a top complaint. | M2, M3, M4, M5: every visit traces back to something you did, and the recap shows what |
| Late games end in timers or become a slog. | M8: the job changes from doing to managing, one rung at a time |
| Hands-on simulators sell (Cash Cleaner Simulator, TCG Card Shop Simulator). | M1, M6: small physical skills at the scale and the door |
| Clones flop. Winners have their own twist. | M3 and M10 make the case against you personal: it's your neighbor and your mom who notice, not a meter |

## How they connect

Each arrow is an event on the shared event list. The plant simulation already exists, and so do the plain memory behind M7's diary and the arrow from a close call to shaky hands. M12 isn't in the picture: it reads how a run ended and talks only to the story.

```mermaid
flowchart LR
  Plant[Plant simulation] -->|smell by stage| Smell[M2 Smell as air]
  Plant -->|harvest weight, health| Buds[M1 Bud by bud]
  Smell -->|a nose notices| Grape[M3 The grapevine]
  Door[Visitors at the door] --> Grape
  Grape -->|tip| Heat[Heat level and leads]
  Heat -->|knock| Search[M4 The search]
  Smell -->|room smell| Search
  Buds -->|bag weight and look| Diary[M7 Regulars keep a diary]
  Change[M6 Making change] --> Diary
  Vet[M5 Who sent you?] -->|undercover sale| Heat
  Vet --> Diary
  Search -->|close call| Nerve[M9 Nerve]
  Lies[M10 Lies are inventory] --> Nerve
  Grape -->|what people know| Lies
  Nerve -->|shaky hands| Buds
  Nerve -->|nervous answers| Search
  Hours[M8 Hours in the day] -->|tired| Nerve
  Hours -->|fans, filters| Smell
```

**New events this would add**, in the same style as the tags in `Data/Story/DT_StoryTags.csv`:

| Event | Sent by | Read by |
| --- | --- | --- |
| `Package.Sealed` (weight, target, look) | M1 | M7, the heat log |
| `Heat.Smell.Noticed` (who, where) | M2 | M3, the existing `SmellLeak` heat event |
| `Heat.Observed` (who saw what, how sure) | M3 | M4, M10, the caught ending's recap |
| `Heat.Tip.Called` | M3 | The law side's leads |
| `Heat.Search.Finished` (path, what was found) | M4 | M9, the day summary |
| `Visitor.Vetted` (checked, sold, refused) | M5 | M3, M7 |
| `Cash.ChangeGiven`, `Cash.ChangeShort` | M6 | M7, the ledger (#228) |
| `Customer.<Name>.Remembers.<Event>` | M7 | Story scenes, with `OnlyIf` |
| `Cover.<Claim>.Told`, `Cover.<Claim>.Broken` | M10 | M9, story scenes |
| `Tenant.Left`, `Story.Tenant.NoteFound` | M12 | The tally, the achievements |

## A suggested order

If you keep them all, they slot into the demo versions like this, each in the version that already has its neighbors:

1. **Version one, only if feature 9 has room:** M1. If it doesn't, M1 moves to version 4 and nothing else changes.
2. **Version 2:** M2, M3 and M4 together. They are the same story told three ways (smell reaches a nose, the nose talks, the talk brings a knock), and together they pass version 2's test: *a player who gets caught can say what gave them away.* M5 for Mitch, and the first slice of M9.
3. **Version 3:** M6 and M7, which together pass version 3's test, and the rest of M5.
4. **Version 4:** M8's time card and first rung, the outlet timer. The timer itself now comes earlier, with [the grower's cut](../demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator), so M8 starts from its time card.
5. **Version 5:** the rest of M9, and M10's single lie to Mom.
6. **Version 6:** M12, once the endings are in.

None of them adds a version. Each one does add weeks to the version it lands in.

## What keeping them adds

An earlier version of this page said that every mechanic fits inside a version that is already planned, so the roadmap's dates hold. **That was wrong.** Each mechanic fits its version's theme, but its weeks come on top, and [the roadmap count](../proposals/roadmap-order.md) holds none of them.

| Version | Planned | Mechanics that land there | Extra weeks | The stage it's in |
| --- | --- | --- | --- | --- |
| 2 | About 12 weeks | M2, M3, M4, and M5 for Mitch. M9's first slice is built | 7 to 8 | Stage 2: 26 weeks, 30 planned already |
| 3 | About 8 | M6, M7's extras, the rest of M5 | 1 to 3 | Stage 3: 43 weeks, 64.2 planned already |
| 4 | About 10 | M8's first rung, and M1 if it didn't go into version one | 1 to 2 | Stage 3 |
| 5 | About 8 | The rest of M9, M10's one lie | Up to 1 | Stage 3 |
| 6 | About 6 | M12 | 1, or 1.5 with all three endings | Stage 4: 52 weeks, 43.5 planned, so this one fits |

All of them together come to about 10 to 15 extra weeks before Early Access, in a plan that already holds 142.7 weeks of work for 126 weeks. That count is from before [the grower's cut](../demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator) was decided on 23 December 2026. The cut adds about 12 build weeks of its own after version one, and the dates will be counted again when it's planned, so the weeks get tighter, not looser.

**Version 2 is the one to watch.** M2 to M5 would make it more than half as long again, in a stage with no weeks to spare, and M15 would add a week more. Version 2 already has a plain form of each of them: smell in the hallway (#231), the neighbor (#165), thirty seconds to hide (#273) and the undercover buyer (#34). So none of the four is needed to pass version 2's test. I'd decide them at the fun check, one at a time, and add one only where the plain form tests flat.

## Not here

- **Crafting.** The crafting system is designed on its own: its recipes and rules are in [the crafting tables](../../Data/README.md#crafting) and its model is in the [simulation plugin](../../Plugins/FeloniousSim/README.md). The crafting ideas that came up while writing these (hiding spots as recipes, a maker's mark that forensics can match, props that back a lie, repairs, cash bricks) belong there.
- **The law side's own mechanics.** Leads, case files, warrants, court and prison are already worked out in the law design. M3 and M4 feed it rather than repeat it.

## Content rules

Every page ends with its content-rules check. The two that need the most care are M4 and M5 (rule 10: hiding spots and buyer clues stay at TV-drama and news level, never real-world advice) and M9 (rule 3: nothing Ash grows or sells ever calms Ash down, and the data check enforces that).
