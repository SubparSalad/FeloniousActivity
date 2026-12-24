# Lamps, pots and buying gear

**Status: design version 1, 23 December 2026. Nothing here can be played yet.** It is the short spec that [step B6 of the phone game's plan](../browser/mobile-game.md#the-slices) asked for, and it takes over the lamp half of B11 and B12. It follows [the light rule](../to-review/open-choices.md#lighting-more-than-one-plant) the developer set: any number of plants under a lamp, strongest in the middle, weaker toward the edge, and "the name of the game is buy the equipment and grow a bigger operation". On cards the same day they picked **gear on sale at any time, if you can pay for it,** and **regulars who order bigger bags** once the grow outgrows them. What was picked without asking is in [the review list](../to-review/lamps-and-gear.md).

## The short version

1. **One rule for light, no new guesswork.** A plant as far to the side as the lamp hangs above it gets half the middle's light. That one line fits the light maps of five real lamps.
2. **The room grows from one plant to seven.** Three pots stand in the closet, then four more in a tent. It stays one room.
3. **Nothing is locked.** Every piece is on sale from the first morning, and money is the only gate. Two pots and a second lamp cost $55 of the $60 you start with, and give four times the harvest.
4. **Bigger only pays if somebody buys the bud.** So regulars ask for halves and ounces as they come to trust your bags, at a lower price per gram that still follows how fine the bud is. [Val](cheap-buyer-and-offers.md) keeps her 28 grams a week.
5. **Twelve small steps to build it,** smallest first, rules and page apart.

## What the player does, feels and risks

- **Does:** picks which pot gets the good place, hangs a lamp over the row, saves for the next piece, and chooses which packet goes under which lamp.
- **Feels:** the closet filling up. One plant in a pool of light turns into a row, then a glowing tent across the room.
- **Risks:** a seed wasted in a dim corner, a short plant left in the dark under a lamp hung for a tall one, and money spent on gear just before rent.

**The loop:** sell, buy one piece, see the patch of light get bigger, fill it with plants, sell more.

## How the light works

**The rule.** The light a plant gets from a lamp is what [the height rule](../../Plugins/FeloniousSim/README.md#how-the-plant-works-in-short) gives today, times a share for how far to the side it stands:

> share = height² ÷ (height² + side²), where height is the lamp above that plant's top and side is the distance from under the lamp

- A plant right under the lamp gets a share of 1, so today's one pot plays exactly as it does now.
- Below 30 cm the rule uses 30 cm. No maker publishes a map for a lamp hung closer.
- Two lamps add up. A plant can't use more than 1, the same cap as today.
- Burn counts the straight line from the lamp. A starter lamp hung too low burns the plant under it and not its neighbor. The two strong ones, almost touching the leaves, burn the neighbor a little too.
- Each lamp hangs at its own height. The lamps in one space share one timer, because a lamp left on breaks the night for [every flowering plant beside it](broken-nights.md). The closet and the tent each have their own.

| Lamp above the plant | 14 cm to the side | 28 cm (the next pot) | 42 cm (a tent's end pot) |
| --- | --- | --- | --- |
| 30 cm | 82% | 53% | 34% |
| 40 cm, the GC-75's best | 89% | 67% | 48% |
| 50 cm, the SP-200's best | 93% | 76% | 59% |
| 70 cm | 96% | 86% | 74% |

**Where it comes from.** Makers publish maps of how much light falls where. Thirteen maps of five lamps were read, at hanging heights of 12, 14 and 18 inches: the [Spider Farmer SF1000](https://trimleaf.com/products/spider-farmer-sf1000-dimmable-full-spectrum-led-grow-light), [AC Infinity S22](https://acinfinity.com/hydroponics-growers/ionboard-s22-full-spectrum-led-grow-light-115w-samsung-lm301h-2x2-ft-coverage) and [S24](https://trimleaf.com/products/ac-infinity-ionboard-s24-200w-full-spectrum-led-grow-light), [Mars Hydro TS1000](https://www.mars-hydro.com/ts-1000-led-grow-light?amp=1) and [Spider Farmer SF2000 Pro](https://www.spider-farmer.com/products/spider-farmer-sf2000pro-led-grow-light/). The best single number for all 29 edge and corner readings put half light at 109% of the hanging height, with a typical miss of 7 points. The game uses 100%. These are the makers' own numbers, not independent tests.

**It agrees with the 60% picked before.** Under the starter lamp at its best height, the pot beside the middle one gets 67% and the edge of a 2 x 2 ft patch gets 63%.

**Raising the lamp evens the light out and adds none.** On two of the three lamps mapped at several heights over a small patch, or a long one, the corners got no brighter as the lamp went up. The rule does the same.

**More light, more bud, with no sweet spot.** In [a 2021 study](https://pmc.ncbi.nlm.nih.gov/articles/PMC8144505) yield rose in a straight line all the way to very bright light. That is why a better lamp is always a fair thing to sell.

## What each step gives

Computed with the game's own plant code on the grower's cut's rules, every plant watered, the lamp always on until a plant needs 12-hour days, and kept at its best height. Grams are dry, for one round of every pot. The robot that plays the game today cuts 17.1 g from its one pot.

| Gear | Northern Lights Auto: each pot | Total | Maui Wowie: total |
| --- | --- | --- | --- |
| **1 pot, GC-75** (today) | 17.3 | **17** | **32** |
| 2 pots | 15.2 middle, 11.6 beside it | **27** | **50** |
| 3 pots | 15.2, and 11.6 on each side | **38** | **69** |
| 3 pots, two GC-75 | 24.7, and 23.7 on each side | **72** | **134** |
| 3 pots, one SP-100 | 24.7, and 23.2 on each side | **71** | **132** |
| 3 pots, two SP-100 | 24.7 each | **74** | **265** |
| Tent: 4 pots, SP-100 | 23.5 in the middle, 17.2 at the ends | **81** | **148** |
| Tent: 4 pots, SP-200 | 24.7 each | **99** | **266** |

Four things to know from it:

- **The second lamp is the big step, not the second pot.** Two pots more add 21 g, one lamp more adds 34 g.
- **The middle plant loses a little to its neighbors.** Plants in dim light stretch, the lamp has to go up for the tallest, and everybody gets less. Nobody wrote that in; it comes out of the rules.
- **A quick plant tops out.** Northern Lights Auto can't use more than half of full light, burning day and night. Two starter lamps already fill three of them, so the strong lamps are for Maui Wowie.
- **Don't mix packets in one space.** Northern Lights Auto beside Maui Wowie under one GC-75 gives 3.5 g in place of 17: the lamp hangs for the tall one, and the timer runs on its hours. With two lamps on the one timer it gives 11 g. The tent has its own timer, so it is the place for the second packet.

## What you can buy, and in what order

Everything is on sale from the first morning. The order below is the one the prices make, cheapest gain first. Every price is the one already in `DT_Equipment`. The last column is what real shops asked in December 2026, as read on their pages.

| | Buy | Price | What it gives | Real price |
| --- | --- | --- | --- | --- |
| 1 | **Second pot,** 11 liters | $5 | A plant beside the middle one | $3 to $4 each [in a pack of five](https://vivosun.com/vivosun-black-grow-bags-with-strap-handles-5-pack-p68320123310965170) |
| 2 | **Third pot** | $5 | The closet is full | Same |
| 3 | **Second GC-75 lamp** | $45 | Nearly doubles the closet | $60 for [a 100-watt one](https://vivosun.com/products/vivosun-2020-latest-vs1000-led-grow-light) |
| 4 | **Grow tent,** 2 x 4 ft | $80 | Room for four more pots, at $5 each | [$80](https://www.walmart.com/ip/Zimtown-48-x-24-x-72-Hydroponic-Water-Resistant-Grow-Tent-with-Removable-Floor-Tray-for-Indoor-Seedling-Plant-Growing/146385652) to [$159](https://trimleaf.com/collections/ac-infinity-cloudlab) |
| 5 | **Second outlet timer** | $9 | The tent keeps its own hours, so both packets grow well at once | [$7](https://www.homedepot.com/p/Defiant-24-Hour-Indoor-Plug-In-Basic-Mechanical-Timer-TM-022/320487027) |
| 6 | **SP-100 lamp** | $110 | Lights the tent, or replaces a GC-75 in the closet | $60 to $159 |
| 7 | **SP-200 lamp** | $190 | Lights the whole tent | [$146](https://www.spider-farmer.com/products/spider-farmer-sf2000pro-led-grow-light/) to $249 |

One of each, with four tent pots, comes to $464. After that a pair of SP-100s in the closet and a second SP-200 in the tent are still worth having for Maui Wowie, so there is something to save for up to about $870 in all. Each plant also costs a seed ($12 or $20) and a quarter of a $16 soil bag, so $16 for a Northern Lights Auto.

**One at a time, never as a kit.** Each piece shows its own difference in the room.

**A dim corner still pays, if somebody wants the bud.** Seed and soil cost $16, which is 4 g at Val's $4. The place beside the middle under one GC-75 gives 11.6 g.

**How the shop works.** A second page on the phone, there from day 1. Order tonight, and the parcel is on the mat in the morning, as in [step B2's catalog](../browser/mobile-game.md#four-small-parts). It warns once when an order would leave less than the rent and rent is due within two days, as already planned. Buying anyway is the player's own risk. The goal strip points at the shop once, after the first sale, so the first evening stays about one plant.

**Trouble doesn't come early.** In the phone game's plan a bigger grow brings [new problems](../browser/mobile-game.md#each-step-up-and-how-the-room-answers): seeds from a male, damp air, a neighbor who smells it. Their mornings are counted from the parcel, or from the first result card on day 14 if that is later. So a tent bought on day 6 doesn't bring mold into week one.

## Regulars order bigger bags

**Picked by the developer on a card, 23 December 2026:** as your name grows, regulars ask for halves and ounces at a lower price per gram, and Val stays at 28 g a week.

- **Who:** from the morning after the first result card (day 15), a regular who has had **two fair bags in a row** from you asks for the next size by text: an eighth, a quarter, a half, an ounce. *"Two mates want in. Can you do a half?"* It's the same count that brings [new numbers](../browser/mobile-game.md#after-the-fortnight).
- **A thin bag they notice sets them back one size.** So fair weight is what grows a business. So does a bigger bag they ask for and don't get, declined, never answered or left at the door: with one pot you often can't fill it, and somebody who only ever asked for what you haven't got would be lost for good. A haggle you couldn't agree on doesn't count. One they never notice counts as fair: if it stopped the count, light bags would be a way to keep them on the dearer small sizes.
- **How far:** Lenny and Kai go up to an ounce, Nadia to a half. The six new regulars are the same three kinds.
- **What they pay per gram** falls with size. An eighth and a quarter stay as they are: $10.00 and $9.29 a gram for Good bud. A half and an ounce start from **60 percent of the street price** in `DT_PackageSizes`, because whoever takes that much expects a deal.
- **The price follows the bud in every size,** by the grades already in `DT_GradePrices`. So finishing the bud well pays as much in an ounce as in an eighth:

| Bud | Half, 14 g | Ounce, 28 g |
| --- | --- | --- |
| Mids | $50 | $92 |
| Good | $72 | $132 |
| Loud | $108 | $198 |
| What the careful player sells, between Loud and Exotic | $120 | $220 |
| Exotic | $158 | $290 |

- **There's still one price on the phone,** settled with [the price at the door](../mechanics/16-the-price-at-the-door.md#1-the-deal-is-made-at-the-yes) on 24 December 2026. A half goes at 0.6 of your price per gram and an ounce at 0.5, and at the same share of what each customer usually pays. A Good half is then $76 for Lenny, $84 for Kai and $97 for Nadia, and a Good ounce $126 and $140, so the table above is close to the average. The build needs one number more for each size, the share of your price it goes at, and no second dial. The half was 0.5 too for an hour: then it brought no more than the quarter, and growing with a regular paid nothing for twice the bud. When what's left of their week's money doesn't cover the big size, they ask for the size below it.
- **Their week's money grows with the bag,** since the friends chip in: enough for two bags of the new size at what your bud fetches, and never less than two bags of Good bud.

**Why the last rule is there.** Without it a careful player's bud is so dear that the regulars' money runs out while the jars are still full, and a bigger grow never pays.

**Why the price follows the bud.** The first draft of this page capped a half and an ounce at the street price. The job that hunts for money exploits found the hole: from week 7 nearly everything goes in big bags, so drying and jarring stopped mattering. Measured in weeks 9 to 12 with the tent full, in dollars a gram:

| Player | With the cap | As it is now |
| --- | --- | --- |
| Careful | $8.06 | $8.07 |
| Careful, but never jars | $7.40 | $4.46 |
| Careful until the harvest, then dries by the lamp and never jars | $6.27 | $3.81 |

**In a week the nine regulars then take,** in the middle of 60 runs:

| Week | 1 | 3 | 5 | 6 | 7 | 9 | 12 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Careful: grams | 28 | 21 | 101 | 126 | 241 | 329 | 322 |
| Careful: money | $390 | $360 | $1,109 | $1,279 | $2,134 | $2,794 | $2,680 |
| Careless: grams | 27 | 34 | 69 | 95 | 120 | 165 | 194 |
| Careless: money | $215 | $208 | $379 | $453 | $517 | $686 | $747 |

The new numbers come on days 17 to 52, one a week. A careful player's Lenny asks for a half on day 26 and an ounce on day 33. A careless one's bags are often thin, and their Lenny stays at a half.

## Does it pay? Computed

Two simulated players, a careful one and a careless one, played twelve weeks of the grower's cut in a copy of the game's own selling rules with the bigger bags added, 60 runs each at every step of gear (30 for the first two weeks). More pots were stood in for by a heavier harvest with the right strength of light. Then a day-by-day ledger, from day 1 and the $60 in the jar, spent their money.

**What the gear grows in a week,** all Northern Lights Auto, and the week from which the regulars alone take all of it:

| Gear | Careful grows | Sold out from | Careless grows | Sold out from |
| --- | --- | --- | --- | --- |
| 1 pot, GC-75 | 39 g | week 4 | 18 g | week 1 |
| 3 pots, GC-75 | 86 g | week 5 | 42 g | week 5 |
| 3 pots, two GC-75 | 162 g | week 7 | 85 g | week 6 |
| The tent with an SP-100 as well | 345 g | week 11 | 179 g | week 10 |
| The tent with an SP-200 instead | 384 g | never | 201 g | never |

**When each piece starts to pay:**

| Piece | Careful | Careless |
| --- | --- | --- |
| Two pots and the second GC-75, $55 | Ahead for good from day 27. Before that the regulars buy too little to notice | From day 6. Without it they miss the rent on day 21 |
| Tent, SP-100, timer, four pots, $219 | Best bought around day 57, ahead for good from day 69. The jars saved up in the closet run empty on day 67 | Best bought around day 32 to 37, ahead for good from day 62. Jars empty on day 51 |
| SP-200, $190 | Hardly, with Northern Lights Auto: $138 to the good by day 84, after its price. It's for Maui Wowie | Never, with Northern Lights Auto |

**The tent is never worth it before somebody asks for a half.** Buying early costs little, though: a careful player who gets it on day 8 has $15,005 on day 84, against $16,333 with the best day and $13,160 without a tent. The difference is seed and soil for bud nobody wants yet.

**In the jar after rent,** by the ledger. Val comes on Saturdays, the day before rent:

| Player | Closet full, two lamps | Tent and SP-100 | Day 7 | Day 14 | Day 28 | Day 42 | Day 56 | Day 84 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Careful, buys as soon as the rent warning allows | day 1 | day 8 | $295 | $169 | $498 | $2,160 | $5,660 | $15,005 |
| Careful, fills the closet and stops | day 1 | | $295 | $367 | $1,036 | $3,080 | $7,029 | $13,160 |
| Careful, never buys | | | $252 | $483 | $911 | $1,365 | $1,633 | $2,033 |
| Careless, buys as soon as the rent warning allows | day 1 | day 25 | $124 | $110 | $3 | $330 | $970 | $2,757 |
| Careless, fills the closet and stops | day 1 | | $124 | $110 | $222 | $725 | $1,245 | $2,005 |
| Careless, spends the rent money | day 1 | day 7 | **$95 short** | | | | | |
| Careless, never buys | | | $34 | $4 | **short on day 21** | | | |

- **Day 1 has a real choice in it:** $55 fills the closet and plants all three seeds, and leaves $5 until the first sale. Or keep the money and grow one.
- **Gear is what saves a careless player.** Their one pot brings in less than the rent from week three on. A full closet pays it every week.
- **The tent is what sinks one,** bought with the rent money. Nobody who fills the closet and listens to the warning misses a rent, in the middle run or the lowest.
- **Moving up costs $4,000, paid out of the jar** as the deposit on the next place ([picked by the developer on a card](../to-review/open-choices.md#picked-on-the-cards), 24 December 2026). The table is for a player who hasn't paid it. A careful player has $1,000 by day 27 to 33, and passes $4,000 between the cards of day 42 ($2,160 to $3,080) and day 56 ($5,660 to $7,029). Paying on day 56 leaves them $1,660 to $3,029.
- **A careless player can't pay it in twelve weeks.** They have $2,757 at best on day 84. Better bud is their way there, which is the point of the price following it.
- **The money gets big.** From week 9 a careful player takes about $2,700 a week, and nothing else in one room costs that. The deposit takes most of the jar once. After it the pull has to come from better bud, your own cross and the next place.

**The whole game, eleven months.** Until step 2 the long game gave every plant its own $190 lamp. With one SP-200 for four plants in a tent (the average light is 0.79, against 0.80 before), a plant's gear falls from $235 to $72.50. Played again for step 2, on 24 December 2026, 40 times for each kind of player, on the same seeds. Each cell is a lamp for every plant, then shared lamps, both with the rules of that day:

| Player | Car, by day | First hire | Money kept |
| --- | --- | --- | --- |
| Careful | 41.5, now 38 | none | $90,868, now $97,862 |
| Steady | 56, now 48.5 | 159, now 137.5 | $142,606, now $161,564 |
| Hustler | 46.5, now 40 | 118.5, now 109 | $72,169, now $78,306 |
| Grower | 41.5, now 37.5 | none | $103,215, now $170,442 |

The one to watch is the Grower, 240 plants and few customers, who keeps two thirds more. At $102 a plant (a $159 tent and a $229 lamp) they still keep $164,464, against $170,195 at today's prices (100 games each). That is a later stage's question. The other is the Hustler, who in 12 of 40 games sells nothing in the last four weeks, against 8 before, mostly because the player in the script never takes seed money out of the bank.

**What these sums can't say:** they don't count taps, and no robot has yet grown in three pots at once. Offering a customer less, haggling, and jars that go stale aren't in them. Stale jars would make the tent pay sooner. The ledger moves money in weekly averages. Step 12 plays it for real.

## In the room

- **The closet holds three pots,** 28 cm apart, the width of a pot. The middle one stands right under the lamp. The shelf and the starter kit's box have to go: they are where the third pot stands. Jars, soil and seeds move to the table.
- **One lamp hangs in the middle. Two hang side by side,** 20 cm to each side. The game does it; there is nothing to aim.
- **The tent stands against the wall behind the table,** where [the later props list](../level/later-props.csv) already has it, with four pots in a row at 14 and 42 cm from its middle. The row there is for two.
- **You see the light before you plant.** The pool of light on the floor is bright in the middle and fades. While you carry a pot, the place under it glows as strongly as it is lit. No numbers.
- **You see it on the plant.** One at the edge is taller, thinner and has smaller buds, which the plant model already does for a plant short of light.
- **Chores go along the row.** Hold the can and draw it from pot to pot. Cutting stays one plant at a time. The busiest day has to stay under 130 taps; a harvest day with one pot takes 87.
- **One new line on the goal strip,** the first time a second pot is planted: "The outside pot gets less light".

## Going in, coming out, and the data

- **In:** where each pot stands, the seed in it, each lamp's place, height and hours, the money. **Out:** each plant's light, and through it grams, strength and look; what is on sale next.
- **New table, `DT_GrowSpots`:** one row for each place a pot stands or a lamp hangs: `Name`, `Version`, `Slice`, `Space` (the closet or the tent), `Kind` (`Pot` or `Hook`), `SideCm`, `LampsHung` (whether the hook is for one lamp or a pair).
- **`DT_Equipment`:** a new column, `LightSpreadPercent`, 100 for all three lamps, so each lamp can be made wider or narrower. `Lamp_SP200` goes from 0.80 "per plant" to **1.05 in the middle,** which gives the two tent plants of today's plan the same 0.80 and four in a row 0.80 on average. The tent's `PlantSlots` goes from 2 to 4 and the closet's from 1 to 3.
- **`DT_Customers`:** a new column, `TopOrder`, the biggest bag each regular asks for. **`DT_PackageSizes`:** the half and the ounce, there already for later versions, are let into the phone game's presets by their `Slice`.
- **Bigger bags in `DT_GameRules`:** three new columns, `BiggerBagsFromDay` 15, `BagsAWeekCovered` 2 and `BagsToStepUp`, which is the switch: 0 on every preset until the page can show it, then 2. **In `DT_PackageSizes`:** `PriceShare`, 0.6 for the half and 0.5 for the ounce. The shares are the numbers to turn if big bags bring too much or too little.
- **`DT_GameRules`:** `MovingUpSavingsUSD` is 4000 on `Phone`. It is paid, no longer only checked.
- **What is on sale:** `SoldBy` and `AvailableFromDay` in `DT_Equipment` already say it. The tent and the SP-200 go from day 6 to day 1. No unlock rows.
- **Version one doesn't change.** Its closet has one place and one lamp, and its phone has no shop.

## When it goes wrong

Mildest first. None of these ends a run by itself.

| What happens | What it costs | How the player finds out |
| --- | --- | --- |
| A seed in a dim place | Most of that plant | It stretches and stays small |
| A short plant beside a tall one | Most of the short one | The lamp is far above it |
| An autoflower on 12-hour days | Some of its weight | It grows slower than the last one |
| A lamp pulled low over a row | Burnt tips in the middle, dark ends | Tips curl on one plant only |
| More bud than the regulars take | Val takes 28 g at $4. The rest waits in the jars | The phone goes quiet and the jars stay full |
| Gear bought just before rent | At worst the room. In the first two weeks that means day 1 again, later the last card | One warning before the order goes out |

## Saves, debug and links

- **Saves.** Plants are already saved under a pot's name, so pots 2 to 7 get their own. New: a list of owned gear, for each lamp its place, height and switch, the hours of each space, and for each regular the size they're on and their fair bags in a row. An old save opens with one pot in the middle and one GC-75 above it, and plays on exactly as before. Every number a new value is saved under is already set aside in [the save plan](save-plan.md#reserved-numbers): take it from there, never the next free one. The same page says [in which order](save-plan.md#the-order-the-save-changes-merge-in) the save changes go in: step 3 is its PC6, step 4 is Web4, step 5 is PC7 and step 9 is PC9.
- **Debug, browser.** The Sandbox gets a switch for each piece of gear, a jump to "closet full" and "tent full", and a layer that writes each place's share of light on the floor.
- **Debug, Unreal, when these rules get there.** `fa.Own <row>` gives a piece of gear, `fa.Light` draws the patch as rings at 75, 50 and 25%, and `fa.Look` on a pot adds a line such as "beside the middle: 67% of the lamp".
- **Links.** New regulars and the shop ([B1 and B2](../browser/mobile-game.md#the-slices)). For [your own cross](your-own-cross.md) (B7): **the closet and the tent are two airs,** so a male seeds every flowering plant in his own and none in the other; plants in one space share its timer, so they flower together; and from step 5 on every command and view says which pot it means. More plants also make damper air (B8) and more smell (B11).

## The build, in small pull requests

Smallest first, each one playable or testable alone. **R** is rules, **P** is page or pictures, never both in one pull request. A step with both is two. Steps 4, 5 and 9 to 11 touch the game core, so they go one after another.

| | Step | Files | Done when |
| --- | --- | --- | --- |
| 1 R | **Light by place.** *Built.* One new function; nobody calls it yet | `Plugins/FeloniousSim`: new `Growing/GrowLights.h` and `.cpp`, `Tests/GrowLightsTests.cpp`. `Tools/speed/models.csv` | The table of shares above comes out of a test. Under the lamp it equals today's rule exactly |
| 2 R | **The places and the numbers.** *Built.* The new table has places for both spaces; only the long game reads it | a new table `DT_GrowSpots` in `Data/Growing`, with its row struct, `DT_Equipment.csv` and `EquipmentRow.h`, `Tools/check-data.py`, `Tools/check-structs.py`, `Data/README.md`, `Data/row-structs.md`, `Tools/balance/LongGame.cpp` and `LongGameWorld.h` | The checks refuse a place that isn't in the closet or the tent. The long game is played again with shared lamps |
| 3 R | **Regulars order bigger bags** ([the rule](#regulars-order-bigger-bags)). *Built in the plugin on 24 December 2026, with its save, with its save. In the real selling rules, with buds cut wet, a tent's regulars bring a careful player $2,778 in week 9 (the middle of 20 runs), against $2,794 in the table above. The page half is built too, and `GrowersCut` and `Phone` play it.* [Val](cheap-buyer-and-offers.md#building-it-small-pull-requests-smallest-first) comes on her own steps | `Economy/EconomyModel` and `EconomyDataRows`, their tests, the save's part for each regular ([PC6](save-plan.md#the-order-the-save-changes-merge-in)), `DT_Customers.csv`, `DT_PackageSizes.csv`, `DT_GameRules.csv`. Then the text and the bigger bag on the page: `Tools/prototype/core`, `web/phone.js`, as a second pull request | Two fair bags in a row bring a text for the next size, a noticed thin one goes back a size, and the weeks in the table above come out within a tenth. An ounce of Loud bud fetches half as much again as an ounce of Good. Before day 15 nothing changes |
| 4 R | **A list of pots, with one in it.** *Built.* Nothing looks different | `Tools/prototype/core`: `Game.h`, `World.h`, `Game.cpp`, `GameView.cpp`, `GameSave.cpp`; `interface.md`; `build/robot.mjs`; a game in `build/old-saves`. Web4 in the save plan | Every old save opens, and 100 robot runs give the same money as before |
| 5 R | **Three pots, two lamps, owned gear.** Commands say which pot and which lamp | The same core files, `Day/DayModel` for the morning's words about more than one plant, `Saving/SaveSections` for the lamps (PC7 in the save plan), a new example in `Tests/Fixtures/SaveRanges` | The robot grows three pots, saves and loads mid-grow, and the harvests match the table above within a tenth |
| 6 P | **The closet with room for three** | `Tools/browser-art/closet.py`, `closet_things.py`; `web/pictures`; `web/light.js` (it draws six lights at most and two lamps need seven) | The new pictures look right with one pot too, at every hour |
| 7 P | **Three pots on the page** | `web/closet.js`, `closetstage.js`, `closet.css`, `liveplant.js`, `main.js`, `goals.js` | Each pot can be tapped, watered and cut on a small phone. Three ripe plants keep a slow phone less than 45% busy (one takes 26%) |
| 8 P | **The second lamp on the page,** on the same timer | `web/closet.js`, `closetstage.js`, `plant.js`, `main.js` | Each lamp drags by itself, and its light on the wall moves with it |
| 9 | **The shop,** the first part of step B2: rules first, then the page | R: a small shop model in `Plugins/FeloniousSim`, the core, and its part of the save (PC9 in the save plan). P: `web/phone.js`, `door.js`, `goals.js` | Pots and the lamp can be ordered from day 1, arrive in the morning, and the rent warning shows |
| 10 P | **The tent's and the lamps' pictures** | `Tools/browser-art`: a new script for the tent, and `closet_things.py`; `web/pictures`; the scene's own script and style | Tent open and shut, SP-100 and SP-200 at three heights |
| 11 | **The tent in play,** with its own timer: core first, then the page | R: the core files. P: the tent's scene, `room.js`, `stage.js` | Four pots grow in it, and a save from step 9 opens |
| 12 R | **Play the month again** | `Tools/prototype/build/robot.mjs`, `Tools/balance`, the bigger bags' numbers, `MovingUpSavingsUSD`, this page | The ledger's days above hold within three days, the careless player with a full closet pays every rent, the busiest day is under 130 taps, and moving up first passes on day 56 |

**Until step 9 the gear can only be switched on in the Sandbox,** so an unfinished half never reaches a normal run.

**Pictures the steps need.** Sizes and minutes are guesses, from what [the rendered closet](../look/visual-style.md#the-browser-games-pictures) weighs today (about 300 KB) and how long it took.

| Step | New pictures | Can stay | Guess |
| --- | --- | --- | --- |
| 6 | The closet without shelf and box. The lamp's light on the wall from three places (middle, and the pair's left and right) at six heights each: 18 in place of 6. A mirrored picture won't do, since the door hangs on one side | Pots, can, plants, the GC-75 itself | 120 KB more, 30 minutes to render |
| 10 | The tent open, shut and lit at six heights. The SP-100 and SP-200, each seen from three heights | All plants and pots. The 3D models of the tent and both lamps exist in `SourceArt/Growing` | 230 KB more, 40 minutes |

**The phone is the tightest limit.** One ripe plant is 86 leaves, each moving. Four would keep a slow phone about 75% busy, by a straight-line guess. The page already has a lighter plant with a quarter of the leaves, not used yet: only the plant you're tending is drawn in full and sways.

## Assumptions, yours to reverse

1. **Prices stay as they are in the table.** They sit inside what real shops ask, or a little under.
2. **Three pots in the closet, four in the tent.** Growers put [two to four](https://edencannabisco.com/article/how-many-plants-can-you-grow-in-a-grow-tent) of this pot size in a 2 x 4 ft tent, so four is a full one.
3. **Decided by the developer, 23 December 2026: gear is on sale at any time, if you can pay.** Before that the plan opened it by the number of regulars, from day 30 on. The price of it: a careful player can have the tent on day 8, weeks before it pays. The gain: buying is there from the first evening, and this part can be built before the new regulars (B1).
4. **The height rule isn't touched.** It makes light fall off faster with height than the makers' maps do (a power of 2, where the four lamps mapped at 12 and 18 inches give 1.0 to 1.3). Softening it would change version one's week, so it's a job of its own. Tried here, it changes little: the short plant beside the tall one gives 5 g in place of 3.5.
5. **Neighbors don't shade each other,** and reflecting walls add nothing. No measured number was found for either.
6. **No power bill,** as [decided before](../browser/mobile-game.md#ways-not-taken).

**The scripts and raw results** are in the project's files, under `lamps-and-gear/`.
