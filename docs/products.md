# The invented product line

**Status: working notes, unfinished.** The line below is settled enough to build on. The data tables, the script that plays the numbers and the finished version of this page don't exist yet. [What's left](#whats-left) says where to pick up. Every number here is a first guess that no script has tested.

This follows the crafting design's recommendation that anything made in a lab is an invented substance (its open question G23). The director hasn't answered that question yet, so the whole line is reversible: nothing in the game reads any of it.

## The idea

**Five kinds of company.** Corvale is short of company, and somebody started selling it. Each product sells a feeling people are short of, and takes the real one as payment. In town the trade is called **riverwork**. The lab looks like a potter's and candle maker's back room at two in the morning: buckets, a ticking kiln, cords hung like washing.

## Rules for the whole line

1. Everything is worn, held, lit, hung or opened. Nothing is swallowed, smoked or injected, so nothing stands in for a real drug or a way of taking one. (Second Helping, the one edible, is made from the plant the game already has.)
2. Each one looks like something from a craft stall, never a pill, powder, crystal, sweet or toy.
3. Nobody takes one by accident. It is sold "asleep" until somebody ties, warms, lights, hangs or opens it on purpose.
4. Making it uses a potter's, candle maker's and dyer's moves. Targets are marks from 0 to 100 on a made-up gauge, never real temperatures, times or amounts.
5. Each one has a tell that police and rivals can learn, and a cost to people who buy too much.
6. The player never uses one. There is no button for it and no column for a player effect.
7. Each one is best at something and worst at something.

## The products

| Product | What it is | What it sells | What it costs regulars | The tell | What kind of problem it is | Arrives |
| --- | --- | --- | --- | --- | --- | --- |
| **Second Helping** | A tray of plain oat squares made from trim | An easy evening | Nobody waits, and everyone has a second helping | Uneven squares, complaints | Teaches the lab's moves with nothing dangerous in it | Update 1, built first |
| **Half Hitch** ("a hitch") | Dark waxed ship's cord with one colored thread, worn on the wrist for an evening | Being part of the crowd | Mornings, rent, friends outside the crowd | Your color, seen on wrists | It advertises you to buyers and to police, and the Twofers copy your colors | Update 1, first lab product |
| **Clinker** | A fired clay bead held in the palm, which stays warm | Somebody holding your hand | They stop reaching for anyone and stop answering the door | It clinks in pockets | Tiny and dear, easy to move, power-hungry to make | Update 1 to buy from Slip Nine, Update 2 to make |
| **Kiln Seconds** | Flawed Clinker, only ever bought | The same, until it isn't | Hospital | It crumbles, and the hospital reports it | The story's "line": pays best for two weeks, worst by about week 8 | Update 1 |
| **Housewarming** | A candle in a jar | Being welcome, a full house | The only house they visit is their own | A glow in the window, labeled jars on the curb | Bulky and breakable, sold by party hosts who know names | Update 2 |
| **Passenger** | A printed card hung from a car mirror | Company on a long drive | Attention, so crashes | In plain view through a windshield | Legal until the state lists it | Update 3 |
| **Last Summer** | A folded handkerchief in a dated tin, opened once | One afternoon you miss | The present | The date on the lid | Patience: it gains value with age, and orders follow weddings, funerals and retirements | Update 4 |
| **Small Hours** | A tray of pale glowing mushrooms (an invented species) that you sit up with | Wonder | Sleep | Light under a door | Grown on a clean-room version of the plant sim | Later |

Update 5 adds none: that is when player cops learn to read the tells. Flower stays in the product table as the yardstick.

## First-guess numbers

| Product | Price each | Size | Batch | Notes |
| --- | --- | --- | --- | --- |
| Half Hitch | $15 | 6 g, 0.03 L | 60 | Bought 4 to 6 at a time. A cord spool is about $30, 90 work minutes, hangs a day, keeps 10 days. Word of mouth ×1.6, loudness 1.8. |
| Clinker | $80 | 4 g, 0.004 L | 24 | One every 10 days or so per buyer. The kiln draws about 3,500 W for 8 hours. Loudness 0.5. About $48 each wholesale, in crates of 50. |
| Kiln Seconds | $45, or sold as Clinker | As Clinker | Bought | Costs about $9. About 8% are bad, against 0.3% of real Clinker. |
| Housewarming | $110 | 0.5 L jar, about 1 kg boxed | 30 | A host sells 6 to 10 and keeps 25%. Look matters most. Talk risk about 0.35. |
| Passenger | $6 while legal, about $30 after | Flat card | 100 | Costs about $3.50 while legal. |
| Last Summer | $140 at 4 weeks, up to ×3.5 at 26 weeks | Tin | Small | The best age to sell should be a middle value, not forever. |

New products should mostly move money people already spend. Money that is new to a district stays under about 25% of what it spends, because buyers are the only money printer.

## Making it

- **Merrow silt** is the source: river silt the color of a pigeon's neck, kept wet. It comes from the old clay pit in the Brickyard (Update 1, free, two buckets a week, poor, and digging at night is heard), the harbor dredge through Slip Nine (Update 1, better, priced by your standing, customs cameras watching), and the pond off Quarry Road in Pellmoor (Update 2, best, few buckets, nosy neighbors). Harrow's creek comes later. Cord, jars, tins, card and cloth come from Corvale Hardware.
- **The old jar** is a starter handed down by the retired cook, needed to settle silt. It is fed every few days and can be split with friends, sold or stolen. It is the lab's mother plant, and it carries the batch signature: at first you share that with everyone the cook ever taught, then it drifts and becomes yours.
- **Recipes** take two inputs and up to four steps, in the same shape as [DT_Recipes](../Data/Crafting/DT_Recipes.csv). Everything starts with **Settle** (stir steadily, hold it warm, pour off on the right color). Half Hitch: warm the bath, draw the cord through steadily, take it down when the color turns. Clinker: portion, fire, cool slowly. Housewarming: warm, pour, set the label straight. Passenger: press, wait for the color. Last Summer: color, then fold and seal. Second Helping: stir it even, cut it even, no heat.
- **Three new hand controls:** Heat, Pour and Color.
- **Stations:** settling bench and dipping rail (Update 1), bench kiln and pouring table (Update 2), card press (Update 3), tin shelf (Update 4).
- **What goes wrong:** Haze (overheated silt lets the feeling out, and the whole stairwell starts calling their mothers; you lose an hour and somebody complains, and it never helps you), a kiln fire, a tripped breaker, a cracked batch.
- **Bigger batches** save time, narrow the safe windows and leave a bigger trail.
- **The hired cook** in [the crew design](crew.md#the-jobs) runs two batches a shift from Update 2. Batch numbers here have to agree with that.

## Who teaches it, and which skills it uses

The retired cook teaches Settle and Half Hitch for a favor and sells the Clinker sheet. The realtor passes on Housewarming, and lights one at every showing. Someone you meet inside teaches Passenger. The old head introduces you to the club that keeps Last Summer. Recipe sheets come with blanks, and the windows shift from world to world.

Chemistry widens the windows and shows where they are. Post-harvest covers Second Helping, Engineering the benches, Street smarts reading the tells, Charm the hosts, Driving the fragile jars, Bookkeeping selling Passenger through a front, and Horticulture Small Hours.

## Police and rivals

- **Evidence to add:** a haze complaint, the maker's color, a lab seized, silt traces, a batch match, a hospital report, names from a host, a dated tin. Each unit needs a weight it counts as, so the existing weight charges work. One new charge, Manufacture (severity 4, bail about $20,000).
- **The Twofers** copy your colors and sell Seconds. **Slip Nine** holds the harbor silt, Clinker and Seconds, and closes the tap when you start making Clinker. **The Pressers** find beads in coat pockets at the dry cleaner's and sell Clinker from Update 2. **The Carpool** sells its own Housewarming at hosted dinners. **Splinter** sells Seconds and bootleg Passenger. **Bellwether** sells nothing, keeps a cellar of Last Summer and takes its tax in tins.
- **Hints the story could use:** Kai likes Half Hitch, Lenny takes to Clinker, and Nadia never touches riverwork and leaves if you sell Seconds.

## What's left

1. One name check: the 2018 edition of the federal slang list still has to be read. The 2017 edition has none of the main words in these names, a drug compound database has nothing for "clinker" or "merrow", and general web searches found no drug, strain or product with these names. Those searches were read by title only.
2. The tables, in their own folder beside [the rival tables](../Data/Rivals/README.md), each row with a `Release`: products, buyers by district (everyone 21 or over), rivals, evidence, Passenger's law timeline, lab items, stations, recipes, steps, hazards, silt sources and batch sizes. Then the matching checks in [check-data.py](../Tools/check-data.py).
3. A script like [turf.py](../Tools/turf.py) that plays the numbers and fails if a rule breaks: no product beats another at everything; Seconds win for about two weeks and lose by week 8; flower still earns its place; a careless maker earns under about 60% of a careful one and leaves about twice the trail; demand stays inside what the districts spend; a big batch isn't a free win; Last Summer has a best age; a beginner lands Mids to Good and an expert Loud to Exotic.
4. The finished version of this page, in the shape of [Rivals and territory](rivals.md): build order with "Done when" tests, numbered decisions for the director, the [content rules](content-rules.md) check and sources.
5. Links from the roadmap, the progression page, the data guide and the changelog.
