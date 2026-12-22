# M4. Thirty seconds and a search

**In one line:** when the knock comes, hiding is a packing puzzle against the clock, and the search that follows is a real officer with a time budget walking your room in an order you can learn.

| | |
| --- | --- |
| **Fits** | Version 2 (the knock, thirty seconds to hide, the inspection notice and the warning ending). Stage 2 adds warrants and raids. Update 5 gives player cops the same search. |
| **Builds on** | #273 thirty seconds to hide, #116 the floorboard spot, #300 the inspection notice, #274 the warning ending, #154 property security, the law design's raids, the economy design's "cash takes space", G33 package smell, and 271, 291 and 299 in the 500-idea list (the panic drill, the friendly visit with no warrant, searches that run on a clock) |
| **New here** | Hiding spots with a size, items with a size and a smell, and a search model with an order, a time budget and a recap |
| **Size** | About 2 weeks for version 2 |

## How it plays

*Knock knock knock.* "Sheriff's office. Got a minute?"

You have thirty seconds, and the room is a mess. Three bags on the table, the scale, the trim tray, the cash jar, and the plant in the closet. The floorboard spot holds four liters, so the bags and the cash go in there. The cereal box takes the scale. The trim tray goes under the mattress, which is the first place anyone looks. The plant can't go anywhere in thirty seconds, so you shut the closet and hope.

You open the door on the chain. Deputy Coombs, the tired one. He looks past you into the room. If he sees nothing and smells nothing, he leaves you a card. If the room smells, he asks if he can come in. Say no and he leaves, but he writes it down. Say yes and he takes a look around: the closet first, then the mattress, then the shelf. He's tired, so he doesn't bother with the cereal box or the floor.

Afterwards the day summary shows his path: closet, mattress, shelf. Next time you know what Coombs checks. The stickler from the day shift checks everything.

## The rules

**Items** have a size in liters, a smell rating (from how they're packed, G33) and what they'd prove: a single bag proves little, a scale and bags together prove selling, and a plant proves growing.

**Hiding spots** have five numbers:

| Spot | Holds | Concealment | Smell seal | Seconds to search | Obviousness |
| --- | --- | --- | --- | --- | --- |
| Under the mattress | 10 L | 0.3 | 0.1 | 8 | 8 |
| Closet shelf | 20 L | 0.1 | 0.3 | 6 | 9 |
| Cereal box | 1 L | 0.5 | 0.2 | 5 | 5 |
| Floorboard (#116) | 4 L | 0.7 built perfectly, less if rushed or new | 0.3 | 20 | 3 |

*Concealment* is the chance a searcher misses what's inside when they do check that spot. *Obviousness* sets the order searchers go in. The numbers are starting picks for tuning week.

**Thirty seconds.** Every move costs time: picking up a small item and putting it in a spot takes 2 to 3 seconds, opening and closing the floorboard 7, and moving the potted plant 8 or more, so it almost never moves. Practice makes you faster (the panic drill, 271 in the 500-idea list), up to a limit.

**Cash takes space.** A banknote is about 1.1 cm³, so $1,000 in twenties is about 60 ml of paper. Loose, it takes about twice that: $1,000 still fits anywhere, while $20,000 is over two liters. That is the economy design's rule from the player's side: the jar is fine in week one, and the floorboard fills up once there are pounds to hide. It has room for about 14 ounces, or $33,000 in loose twenties. From version 3 you can band cash into [bricks](../../Plugins/FeloniousSim/README.md#how-cash-bricks-work-in-short), and neat ones take half the room.

**Three kinds of visit:**

| Visit | What the officer can do | Time budget |
| --- | --- | --- |
| At the door | Look and smell from the doorway only. Anything in the line of sight counts. | None |
| Consent search | Walk the room and check spots in order. You can say no. | Set by the officer |
| Warrant (stage 2) | Check every spot named, open anything, bring a dog later | Several times longer |

**The officer.** Each officer has a temperament (294 in the 500-idea list), and the temperament sets the search:

| Officer | Budget | Skips spots below obviousness | Order |
| --- | --- | --- | --- |
| Tired veteran | 45 s | 5 | Most obvious first |
| Rookie | 90 s | 2 | Mostly most obvious first, with some randomness |
| Stickler | 180 s | none | Every spot, most obvious first |

**What changes the budget.** A strong smell in the room (from M2) makes it 1.5 times longer and moves the leakiest spots up the list, since a nose leads the search. Calm answers shorten it and nervous ones stretch it (299 in the 500-idea list, and Nerve, M9). A tip about visitors (M3) makes the officer look for bags and cash; a tip about smell makes them look for the plant.

**The outcome** depends on what was found. Nothing found means a card and a note in the file. A single bag means a warning or a ticket. Bags plus a scale, or the plant, means the caught ending in the demo, and arrest from stage 2.

**The recap.** Afterwards, the day summary shows the officer's path in order and what each spot held. Each knock uses a seed, so the result is the same if you replay it, and tests can check it.

## How it connects

- **Heat:** the `Knock` level in `DT_HeatLevels` starts the visit. The existing `Room.Grow.Hidden` and `Room.Grow.Visible` story tags become "the plant is in a spot the officer checked or saw from the door".
- **The grapevine (M3):** what the tip said shapes the search.
- **Smell (M2):** room smell stretches the search and points it at leaky spots.
- **Economy:** cash found is seized (#38), so where you keep it matters as the jar fills.
- **Crafting:** hiding spots you build (272 in the 500-idea list) are a recipe, and a careful build hides better. New work looks new, so a fresh one hides worse for three in-game days unless you age it. The floorboard's numbers are in `DT_Equipment` and `DT_StashRules`, and [its model is built](../../Plugins/FeloniousSim/README.md#how-the-stash-works-in-short), switched off until version 2.
- **Story:** Deputy Coombs's lines, the inspection notice (#300) as a planned search you can prepare for, and the warning ending (#274).

## Data it needs

| Table | Columns | Meaning |
| --- | --- | --- |
| `DT_HidingSpots` (new) | `CapacityLiters`, `Concealment`, `SmellSeal`, `SearchSeconds`, `Obviousness`, `OpenCloseSeconds` | Every spot in the room |
| `DT_Items` (new) or new columns in `DT_Equipment` and `DT_PackageSizes` | `SizeLiters` (already in `DT_Equipment`), `SmellRating`, `ProvesCharge` | Every hideable thing |
| `DT_SearchProfiles` (new) | `BudgetSeconds`, `SkipBelowObviousness`, `OrderRandomness`, `SmellBudgetMultiplier` | One row per officer temperament and visit type |

## Build it small

- **Plain C++.** An `FSearchResolver` takes the spots, what's in them, the officer profile, the room's smell and a seed, and returns the path and what was found. The tests check that the same seed always gives the same path.
- **Version 2 cut.** Four spots, two officers (Coombs the tired veteran and one stickler), door look and consent search. No warrants yet.
- **Gray box.** Spots are boxes you can open. The officer walks between them, pausing for each one's search time.

## Done when

- The automated test, with a fixed seed: bags in the floorboard survive the tired veteran's consent search and are found by the stickler, and the returned paths are the same on every run.
- In the editor you can hide the bags, scale and cash in thirty seconds after practicing, answer the door, and see the officer's path in the day summary afterwards. In the two-player test, both players see the same officer open the same spots.

## Risks

- **Feels like a dice roll.** That's why the order is learnable, the budget is shown through how long the officer stays, and the recap shows everything. Losing should teach you something.
- **Too easy once learned.** Officers vary by temperament, a tip changes what they look for, and the floorboard fills up as product piles up, so the best spot doesn't stay big enough.

**Content rules:** spots are ordinary household places with abstract numbers, and searches work the way news reports describe them. Nothing here teaches a real hiding technique (rule 10).
