# What goes wrong with a grow

> **Strain names changed on 23 December 2026.** This page uses the old ones. Short Notice is now Northern Lights Auto, Quiet Neighbor is Afghan Kush and Rent Party is Maui Wowie ([why](../research/cannabis-books.md#strains-and-breeding)).

**Status: the simulation is written and tested, and nothing in Unreal calls it yet.** It's switched off until the version that adds it. Every number is a first guess, tuned only with simulated grows, until somebody plays it. It covers #14, #15, #133, #289 and #290 from [the demo plan](../demo/one-room-demo.md). How the code works is in [the plugin's README](../../Plugins/FeloniousSim/README.md#what-goes-wrong-with-a-grow-in-short-demo-version-4), and how to change the numbers is in [Data/README.md](../../Data/README.md#what-goes-wrong-with-a-grow-demo-version-4).

## The idea

The closet's air is worked out once per in-game hour: how hot, how damp, how still. Mold, pests and feeding problems grow when the air, the soil or the food suits them, and fade when it doesn't. Nothing is a dice roll, so every problem has a cause the player can find and fix. A moldy batch reaches the customer, who gets sick and remembers.

## When each part switches on

| Part | From demo version |
| --- | --- |
| Burnt tips curl as well as turn brown | 1 (a look for the plant's model in Unreal, not a rule) |
| A plant cut while its pot is soaked gives a batch with some mold, so the bad batch scene can happen | 3 |
| Customers get sick from a moldy bag, and the regulars remember | 3 |
| Room air, pests, mold on the plant, soil pH, and drying in the room's air | 4 |

Versions 1 and 2 play exactly as they did before any of this was written. A test compares every plant and batch number with a fingerprint taken before.

## The nine problems

One row each in `DT_GrowProblems`. The first time a sign can be seen, the game sends `Grow.Trouble.` plus the row name.

| Row | Cause | Shape sign | What fixes it |
| --- | --- | --- | --- |
| `Hungry` | Soil food runs out, under a bigger lamp than the first one | Lowest leaves drop | Plant food (`Food_Plant`, $8) |
| `FeedBurn` | Too much plant food | Leaf tips curl | Flush the pot with water |
| `PhLockout` | Soil pH drifts, from tap water and plant food | New leaves twist | Test and fix the pH. More food makes it worse |
| `HeatStress` | A strong lamp in a shut closet | Leaf edges fold up like a taco | Exhaust fan, open door, weaker lamp |
| `SpiderMites` | Hot, dry air | Fine webbing, pale specks | Wipe the leaves, predator bugs, leaf spray |
| `FungusGnats` | Soil that never dries on top | Tiny flies over the pot | Let it dry, sticky traps |
| `PowderyMildew` | Damp, still air | Raised white patches | Fan, wipe the leaves, leaf spray |
| `BudRot` | Damp, still air around full buds, worst with the lamp off | Gray fuzz on a sunken bud | Cut it out and lose those buds, dry the air |
| `RootRot` | Roots kept soaked | Hangs limp in wet soil | Let the pot dry out |

The shape comes first, and the color only helps: `Tools/check-data.py` refuses a problem without a shape sign. In version one the lamp can already burn leaf tips, and those have to curl as well as turn brown.

## What the player can do

One row each in `DT_GrowRemedies`. The five items are in `DT_Equipment` from version 4.

| Row | What it does | The catch |
| --- | --- | --- |
| `WipeLeaves` | Takes off half the mites or mildew | Never all of it, so you do it again |
| `LeafSpray` | Takes off most of the mites and mildew at once | It has to wear off before harvest, or the buds taste of it and aren't safe |
| `StickyTraps` | Catch the gnats for nearly three days | The soil still has to dry |
| `HelpfulBugs` | Eat the mites for two days and leave nothing behind | Dear, and slower than spray |
| `CutOutRot` | Cuts out nearly all the bud rot | Good buds go with it, and it comes back unless the closet is aired |
| `FixPh` | Brings the soil back to where the plant can feed | Tap water turns it again |
| `CleanCloset` | Wipes out what the last grow left around the room | Does nothing for the plant that's in there now |

Everything else is in the room already: a fan, an open door, a weaker lamp, less water, plain water to flush the pot.

## A bad batch

- **How a batch goes bad.** Mold on the plant comes along at harvest, buds hung too damp or a jar closed too early grow it, and leaf spray that hadn't worn off counts too.
- **You can see it.** Under `BadBatchSafety` anyone can tell (`Product.Batch.Bad`). A jar smells damp before it goes bad (`Cure.Jar.Damp`), and opening it in time saves it.
- **Three ways out.** Throw it out, pick it over and lose a good part of it, or sell it and hope.
- **If you sell it.** Under `SickBelowSafety` the buyer gets sick half a day later. They text, cancel, stay in bed for two days and remember it (`SoldBadBatch`), and it adds heat (`CustomerSick`). It's saved, so a reload can't undo it. The undercover buyer never gets sick or mentions it: his bag goes into an evidence bag.

## What the simulated grows say

- With the starter lamp or the SP-100, a careful grower with an $18 clip fan, who leaves the closet open at night, sees nothing go wrong. The bigger strains also need filtered water.
- There is time to act. With every usual mistake, planted at any hour of the day, the first sign comes at least 16 in-game hours before the harvest, and mostly days before. The tightest is Short Notice in a closet nobody looks after, at 18 hours. A player who acts half a day after the sign saves at least two thirds of the plant and has buds fit to sell. A jar that smells damp gives about 12 in-game hours.
- A closet kept shut and still, watered every morning, gives a batch that makes people sick. Of a Short Notice worth $78 as it is, $62 is left once the moldy buds are thrown away. Rent Party's fat buds rot right through.
- A careful second grow in that same closet sells for $146 (Short Notice) or $317 (Rent Party).
- **The biggest lamp asks for more, on purpose.** The SP-200 is sold for the tent, which holds [up to four pots](lamps-and-gear.md); these grows were measured with two, at the 0.80 of full light each of them gets. It runs hot and dry enough to bring mites to everybody, even with the exhaust fan and the closet open at night. Over two plants it gives half as much again as the SP-100 over one if the mites are ignored (Short Notice) and about twice as much with the bigger strains. Helpful bugs win most of the rest back, and so does leaving the door open by day, which lets light and smell out. Rent Party is hardy enough that mites cost it only 8%, and bugs win none of that back. Over a single plant it only beats the SP-100 if the mites are dealt with, and for Short Notice only with the door open.
- A Rent Party under the SP-100 that is never fed gives 49 g in place of 58 g.
- An exhaust that dies in early flower costs 30% (Rent Party) to 40% (Short Notice) of the harvest, not all of it.

## Still to do in version 4

- The closet's component in Unreal, the nine shapes on the plant's model, and the events above.
- A person playing it. Simulated growers never miss a sign, and real ones do.
