# M7. Regulars keep a diary

**The plain version is built**, switched off until demo version 3: a diary of up to 12 memories for each regular, memories that fade, order texts and door lines picked by the strongest memory, and trust that moves how often a regular orders, what they pay and whether they send a friend. [How it works](../../Plugins/FeloniousSim/README.md#how-regulars-remember-in-short-demo-version-3) has the details, and the numbers are in `Data/Economy/DT_TrustRules.csv` and `Data/Economy/DT_TrustEvents.csv`. Where this page and the tables differ, the tables win.

Version 3 needs that plain version with or without this page. So keeping or cutting M7 now decides only what isn't built, which is five ideas:

- **How much each regular cares** about each kind of memory. Today a light bag is the same memory for Nadia as for Lenny.
- **Making it right:** the `MadeItRight` memory. Today an exact bag after a light one only adds a fair one.
- **Grudges that don't fade.** Today every memory fades until it's forgotten.
- **Story tags from memories,** such as `Customer.Nadia.Remembers.LightBag`. The event goes out today, and no tag is set from it.
- **Passing a memory on to a friend.** Today a friend starts with a share of the regular's trust, not with a memory.

The rest of this page is the proposal as it was first written, and three things in it were built differently:

| This page says | What was built |
| --- | --- |
| Two new columns for the trust events, `MemoryHalfLifeDays` and `BarkSituation`, and bad memories that fade twice as slowly as good ones | The columns are `HalfLifeDays`, `OrderLine` and `DoorLine`. Every row has its own half-life, from 2 days to 14 |
| `OrderAfterGreatBag` and `DoorAfterGreatBag` | `OrderAfterGoodBag` and `DoorAfterGoodBag` |
| 36 new lines for six situations | The lines are written: 19 situations, each with a wary and a loyal version |

**In one line:** each regular remembers a few specific things you did, good and bad, and what they say and do next comes from those memories, so a light bag on day 2 is still in Nadia's voice on day 5.

| | |
| --- | --- |
| **Fits** | Version 3, whose test is *a regular acts differently on day 5 because of day 2* |
| **Builds on** | #8 living customers, #21 word of mouth, #204 customers whose lives change, the rows of `DT_TrustEvents` (13 when this was written, 18 now), the bark situations in `DT_Barks`, and story flags in `DT_StoryScenes` |
| **New here** | Memories as a short list of specific events that fade at different speeds, lines picked by memory, and a way to make things right |
| **Size** | About 1 week for the five ideas that aren't built, and that's a guess. It was 1 to 2 weeks and about 36 lines before the plain version was built |

`DT_TrustEvents` already says how much each thing you do changes a regular's trust. Trust is one number, though, and a number can't remember *why*. This adds the why.

## How it plays

Day 2, Nadia's bag is 0.4 g light. She texts that night: "It was 3.1. I'll assume that was a mistake."

Day 5, her order text is different: "Same time. I'll be weighing it." At the door she doesn't say thank you.

Day 6 you make her bag 3.6 and add a line: "Extra for last time." That's a new memory: you made it right.

Day 9: "You've been consistent. My friend Wren might call you." The light bag isn't forgotten, but it has faded behind three good ones.

Meanwhile Lenny remembers you gave him credit on day 4 (#24) and mentions it in nearly every text, warmly at first. Kai remembers you were late once and makes it a running joke. They are different people, so the same events weigh differently.

## The rules

**A diary per regular.** It holds up to 12 memories. Each is the trust event's name, the day it happened and how vivid it is. When the diary is full, the faintest memory goes.

**How vivid.** A new memory starts at the size of its trust change, scaled by how much that regular cares about it: light-bag memories scale with how strict their `LightBagToleranceGrams` is (Lenny, at 0.2, is the strictest), and bag-appeal memories (M1) scale with `LookWeight` (Nadia, at 0.4, cares most). Vividness halves every few days (`MemoryHalfLifeDays`). Bad memories fade about twice as slowly as good ones, which matches the note already in `DT_TrustEvents` that bad news travels twice as fast.

**What reads the diary.**

- **Order texts.** The game picks a bark whose situation matches the most vivid memory, if it's above a threshold, such as `OrderAfterLightBag` or `OrderAfterLate`. Otherwise it picks the usual `Order` line.
- **Door lines.** Same idea at the door: `DoorAfterLightBag`, `DoorAfterGreatBag`.
- **Habits.** The existing numbers move with trust: how often they order (`OrdersPerWeek`), how far they haggle, whether they refer someone. A streak of good memories raises the referral chance on top of trust.
- **Story.** A memory above the threshold also sets a story tag, such as `Customer.Nadia.Remembers.LightBag`, so a scene in `DT_StoryScenes` can check it with `OnlyIf`, the same way story flags already work.

**Making it right.** After a bad memory, a heavy bag, a top-up or a small discount with an apology line adds a `MadeItRight` memory and halves the bad memory's vividness. Doing it right away works best. This gives the player a choice besides "be perfect": mess up, then fix it, which is how real regulars get loyal.

**Grudges that don't fade.** A few events never fade below a floor: a bad batch (`SoldBadBatch`, -20) and, later, being sold out to police. Customers are allowed to hold on to some things for good.

## How it connects

- **Exact bags (M1) and making change (M6):** light, heavy, short change and top-ups all become memories.
- **Who sent you? (M5):** turning away someone a regular sent becomes a memory for that regular.
- **Word of mouth (#21):** when a regular talks to a friend, they pass on their most vivid memory, not an average. "Weighs right, but was late twice" is more useful to a new customer, and funnier, than "trust 62".
- **Story:** Lenny's slide (#204) can read his diary. The more credit you gave him, the more the later scenes mention it.

## Data it needs

| Table | Columns | Meaning |
| --- | --- | --- |
| `DT_TrustEvents` | `MemoryHalfLifeDays`, `MemoryFloor`, `BarkSituation` | How fast each memory fades, how low it can fade, and which lines it unlocks |
| `DT_TrustEvents` | new row `MadeItRight` | The apology memory |
| `DT_Barks` | situations `OrderAfterLightBag`, `OrderAfterLate`, `OrderAfterCredit`, `OrderAfterGreatBag`, `DoorAfterLightBag`, `DoorAfterGreatBag` | Two lines per regular per situation: 3 regulars, 6 situations, 2 lines, so 36 lines |

## Build it small

- **Server side.** A diary is a small array on each customer, saved with the rest of the game. Saves record changes as they happen (#95), so a new memory is one saved event.
- **Plain C++.** Memory fading and picking the strongest are pure functions, tested without Unreal.
- **Writing.** The 36 lines follow each regular's voice from the demo story: Lenny's long signed texts, Kai's lowercase, Nadia's exact times. The story tools check them like any other bark.

## Done when

- The automated test plays a light bag on day 2 and checks that Nadia's day 5 order text comes from `OrderAfterLightBag`. After a `MadeItRight` and two exact bags, her day 9 text is back to the usual lines.
- In the editor, two runs that differ only in day 2's bag give different texts from Nadia on day 5. That is version 3's test.

## Risks

- **Repetition.** If the same memory line plays every day, it grates. Each memory line plays at most once every few days, and the usual lines fill the gaps.
- **Writing load.** 36 lines is manageable. Add situations only when a test shows players miss them.

**Content rules:** customers use off screen and are all adults, and their memories are about service, not about using product (rules 3 and 5).
