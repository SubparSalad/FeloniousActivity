# Lamps, pots and buying gear

**Status: design version 1, 23 December 2026. Nothing here is built.** It is the short spec that [step B6 of the phone game's plan](../mobile-game.md#the-slices) asked for, and it takes over the lamp half of B11 and B12. It follows [the light rule](../to-review/open-choices.md#lighting-more-than-one-plant) the developer set: any number of plants under a lamp, strongest in the middle, weaker toward the edge, and "the name of the game is buy the equipment and grow a bigger operation". On a card the same day they picked **gear on sale at any time, if you can pay for it.** What was picked without asking is in [the review list](../to-review/lamps-and-gear.md).

## The short version

1. **One rule for light, no new guesswork.** A plant as far to the side as the lamp hangs above it gets half the middle's light. That one line fits the light maps of five real lamps.
2. **The room grows from one plant to seven.** Three pots stand in the closet, then four more in a tent. It stays one room.
3. **Nothing is locked.** Every piece is on sale from the first morning, and money is the only gate. Two pots and a second lamp cost $55 of the $60 you start with, and give four times the harvest.
4. **Bigger only pays if somebody buys the bud.** The regulars can't take it all, and [Val](cheap-buyer-and-offers.md) takes 28 grams a week. So she gets a second, lower price for the rest: $2 a gram.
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
- Burn counts the straight line from the lamp, so a low lamp burns the plant under it and not its neighbor.
- Each lamp hangs at its own height and has its own hours. Every plant under it shares them.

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

Computed with the game's own plant code on the grower's cut's rules, every plant watered and the lamp kept at its best height. Grams are dry, for one round of every pot.

| Gear | Northern Lights Auto: each pot | Total | Maui Wowie: total |
| --- | --- | --- | --- |
| **1 pot, GC-75** (today) | 13.0 | **13** | **32** |
| 2 pots | 11.6 middle, 8.7 beside it | **20** | **49** |
| 3 pots | 11.6, and 8.7 on each side | **29** | **68** |
| 3 pots, two GC-75 | 19.5, and 17.8 on each side | **55** | **131** |
| 3 pots, one SP-100 | 20.8, and 17.4 on each side | **56** | **130** |
| 3 pots, two SP-100 | 24.7 each, all this strain can give | **74** | **260** |
| Tent: 4 pots, SP-100 | 18.3 in the middle, 12.9 at the ends | **62** | **147** |
| Tent: 4 pots, SP-200 | 24.7 in the middle, 22.8 at the ends | **95** | **257** |

Four things to know from it:

- **The second lamp is the big step, not the second pot.** Two pots more add 16 g, one lamp more adds 26 g.
- **The middle plant loses a little to its neighbors.** Plants in dim light stretch, the lamp has to go up for the tallest, and everybody gets less. Nobody wrote that in; it comes out of the rules.
- **A quick plant tops out.** Northern Lights Auto can't use more than about 0.65 of light, so the strongest lamps are for Maui Wowie.
- **Don't mix heights under one lamp.** Northern Lights Auto beside Maui Wowie under one GC-75 gives 3 g in place of 12: the lamp hangs for the tall one, and the timer runs on its hours. With a lamp each it gives 10 to 11 g. That is the reason to own a second lamp and a second timer.

## What you can buy, and in what order

Everything is on sale from the first morning. The order below is the one the prices make, cheapest gain first. Every price is the one already in `DT_Equipment`. The last column is what real shops asked in December 2026, as read on their pages.

| | Buy | Price | What it gives | Real price |
| --- | --- | --- | --- | --- |
| 1 | **Second pot,** 11 liters | $5 | A plant beside the middle one | $3 to $4 each [in a pack of five](https://vivosun.com/vivosun-black-grow-bags-with-strap-handles-5-pack-p68320123310965170) |
| 2 | **Third pot** | $5 | The closet is full | Same |
| 3 | **Second GC-75 lamp** | $45 | Nearly doubles the closet | $60 for [a 100-watt one](https://vivosun.com/products/vivosun-2020-latest-vs1000-led-grow-light) |
| 4 | **Second outlet timer** | $9 | Each lamp can keep its own hours, so both packets grow well at once. Without it both lamps share one timer | [$7](https://www.homedepot.com/p/Defiant-24-Hour-Indoor-Plug-In-Basic-Mechanical-Timer-TM-022/320487027) |
| 5 | **Grow tent,** 2 x 4 ft | $80 | Room for four more pots, at $5 each | [$80](https://www.walmart.com/ip/Zimtown-48-x-24-x-72-Hydroponic-Water-Resistant-Grow-Tent-with-Removable-Floor-Tray-for-Indoor-Seedling-Plant-Growing/146385652) to [$159](https://trimleaf.com/collections/ac-infinity-cloudlab) |
| 6 | **SP-100 lamp** | $110 | Lights the tent, or replaces a GC-75 in the closet | $60 to $159 |
| 7 | **SP-200 lamp** | $190 | Lights the whole tent | [$146](https://www.spider-farmer.com/products/spider-farmer-sf2000pro-led-grow-light/) to $249 |

One of each, with four tent pots, comes to $464. After that a pair of SP-100s in the closet and a second SP-200 in the tent are still worth having for Maui Wowie, so there is something to save for up to about $870 in all. Each plant also costs a seed ($12 or $20) and a quarter of a $16 soil bag, so $16 for a Northern Lights Auto.

**One at a time, never as a kit.** Each piece shows its own difference in the room.

**A corner pays for itself, or it doesn't.** At Val's $2 a gram, a plant has to give 8 g to pay for its seed and soil. The place beside the middle under one GC-75 gives 8.7 g. So a dim corner is worth filling when a regular wants the bud and hardly worth it when nobody does.

**How the shop works.** A second page on the phone, there from day 1. Order tonight, and the parcel is on the mat in the morning, as in [step B2's catalog](../mobile-game.md#four-small-parts). It warns once when an order would leave less than the rent and rent is due within two days, as already planned. Buying anyway is the player's own risk. The goal strip points at the shop once, after the first sale, so the first evening stays about one plant.

**Trouble doesn't come early.** In the phone game's plan a bigger grow brings [new problems](../mobile-game.md#each-step-up-and-how-the-room-answers): seeds from a male, damp air, a neighbor who smells it. Their mornings are counted from the parcel, or from the first result card on day 14 if that is later. So a tent bought on day 6 doesn't bring mold into week one.

## Does it pay? Computed

Two simulated players, a careful one and a careless one, played the grower's cut for eight weeks, 60 runs each, at every step of gear and with 3 to 9 regulars. More pots were stood in for by a heavier harvest with the right strength of light. Then a day-by-day ledger, from day 1 and the $60 in the jar, spent their money.

**Money from regulars in a week,** weeks 5 to 8, in the middle run:

| Gear | Careful, 3 regulars | 6 | 9 | Careless, 3 regulars | 6 | 9 |
| --- | --- | --- | --- | --- | --- | --- |
| 1 pot, GC-75 | $300 | $463 | $432 | $115 | $123 | $125 |
| 3 pots, GC-75 | $258 | $516 | $774 | $132 | $246 | $264 |
| 3 pots, two GC-75 | $238 | $476 | $714 | $153 | $308 | $462 |
| 7 pots, everything above | $238 | $476 | $714 | $162 | $322 | $484 |

**The regulars alone don't reward a bigger grow.** With three of them a careful player earns *less* from more pots, because they never run short and sell plainer bud. With a full closet and the SP-100 tent, 342 g a week find no buyer.

**And [Val's](cheap-buyer-and-offers.md#what-she-pays) tin is too small for a tent.** Her design has her take 28 g every Saturday at $4 a gram. That's right for one pot. What each step then adds in a week, with six regulars, seed and soil paid:

| Step | Price | Careful, only 28 g | **The rest at $2** | The rest at $4 | Careless, only 28 g | **The rest at $2** | The rest at $4 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Second pot | $5 | $101 | **$101** | $101 | $45 | **$45** | $45 |
| Third pot | $5 | -$30 | **$13** | $56 | $36 | **$36** | $36 |
| Second GC-75 | $45 | -$40 | **$153** | $346 | $122 | **$128** | $135 |
| Tent, SP-100, timer and four pots | $219 | -$169 | **$222** | $613 | -$92 | **$25** | $142 |
| SP-200 | $190 | $16 | **$78** | $140 | $16 | **$53** | $89 |

**So Val gets a second price: the first 28 g at $4, and the rest at $2.** When the tin is full, the rest goes in her trolley.

- **Nothing changes with one pot.** It never leaves more than her tin holds, so the two weeks measured on her page stay as they are.
- **With 28 g only,** the tent loses money every week for everybody, and a careful player who buys it has $964 on day 56 in place of $2,308.
- **At $4 for everything,** the tent pays for itself in three days and its price stops mattering.
- **At $2** the second lamp pays back in two days, the tent in a week and the SP-200 in two and a half, for a careful player. Careless bud fetches about 60% of that in these runs, so for that player the tent takes two months. It's a prize for growing well.
- **It fits real prices.** The study on her page found the price per gram falls by about 0.24% for each 1% more bought. From $4 at 28 g that gives $2.19 a gram for 342 g, and the two prices together give $2.16. Michigan's own [average wholesale price](https://www.michigan.gov/taxes/business-taxes/wholesale-marijuana-tax/average-wholesale-prices/2026/price-guidance-2026-q4) for the last quarter of 2026 is $631 a pound, $1.39 a gram, and the US average was [$1,011 a pound](https://statista.com/statistics/1036563/cannabis-spot-price-by-month-us) in January 2024, $2.23 a gram.

**When each piece is bought,** by the ledger. Val comes on Saturdays, the day before rent:

| Player | Closet full, two lamps | Tent and SP-100 | SP-200 | In the jar after rent on day 7, 14, 28 and 56 |
| --- | --- | --- | --- | --- |
| Careful, listens to the rent warning | day 1 | day 7 | day 14 | $177, $249, $1,625, $5,353 |
| Careful, always keeps a rent back | day 11 | day 14 | day 21 | $203, $151, $1,009, $4,738 |
| Careful, fills the closet and stops | day 1 | | | $396, $775, $1,556, $4,085 |
| Careful, never buys | | | | $213, $423, $883, $1,948 |
| Careful, spends the rent money | day 1 | day 6 | day 7 | **$13 short on day 7** |
| Careless, listens to the rent warning | day 1 | day 24 | day 36 | $124, $159, $53, $865 |
| Careless, fills the closet and stops | day 1 | | | $124, $159, $272, $1,044 |
| Careless, spends the rent money | day 1 | day 7 | | **$95 short on day 7** |
| Careless, never buys | | | | $33, $4, then **short on day 21** |

- **Day 1 has a real choice in it:** $55 fills the closet and plants all three seeds, and leaves $5 until the first sale. Or keep the money and grow one.
- **Gear is what saves a careless player.** Their one pot brings in less than the rent from week three on. A full closet pays it every week.
- **The tent is what sinks one,** bought with the rent money. Nobody who listens to the warning misses a rent, in the middle run or the lowest.
- **A careful player owns one of everything by day 14 to 21.** After that the pull has to come from new regulars, better bud, the pairs of bigger lamps, and moving up.
- **Moving up has to cost more.** The plan wants the sticker on day 56. With this gear a careful player has $1,000 on day 20 to 27. **$4,000** is passed between the cards of day 42 ($2,741 to $3,357) and day 56 ($4,738 to $5,353).

**The whole game, eleven months.** The long game gives every plant its own $190 lamp today. With one SP-200 for four plants in a tent (the average light stays 0.80), a plant's gear falls from $235 to $72.50. Played 40 times for each kind of player, on the same seeds:

| Player | Car, by day | First hire | Money kept |
| --- | --- | --- | --- |
| Careful | 41.5, now 37 | none | $90,198, now $96,037 |
| Steady | 53.5, now 47 | 153, now 143 | $130,314, now $139,252 |
| Hustler | 51, now 40.5 | 119, now 105.5 | $56,601, now $54,178 |
| Grower | 41.5, now 38.5 | none | $103,135, now $172,744 |

Nothing breaks. The one to watch is the Grower, 240 plants and few customers, who keeps two thirds more. At $101 a plant (a $159 tent and a $229 lamp) they still keep $155,093. That is a later stage's question, for the job that changes the tool in step 2.

**What these sums can't say:** they don't count taps, and no robot has yet grown in three pots at once. Offering a customer less, and haggling, aren't in them. The ledger moves money in weekly averages. Step 12 plays it for real.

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
- **Val's table,** planned on [her page](cheap-buyer-and-offers.md#data): a new column, `RestPerGramUSD`, 2. Poor bud lowers it just as it lowers her $4. Her `MostGramsPerVisit`, 28, becomes the most she takes at the first price.
- **`DT_GameRules`:** `MovingUpSavingsUSD` is 4000 on `Phone`.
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
| More bud than the regulars take | Sold to Val, 28 g at $4 and the rest at $2 | The phone goes quiet and the jars stay full |
| Gear bought just before rent | At worst the room. In the first two weeks that means day 1 again, later the last card | One warning before the order goes out |

## Saves, debug and links

- **Saves.** Plants are already saved under a pot's name, so pots 2 to 7 get their own. New: a list of owned gear, and for each lamp its place, height, switch and hours. An old save opens with one pot in the middle and one GC-75 above it, and plays on exactly as before.
- **Debug, browser.** The Sandbox gets a switch for each piece of gear, a jump to "closet full" and "tent full", and a layer that writes each place's share of light on the floor.
- **Debug, Unreal, when these rules get there.** `fa.Own <row>` gives a piece of gear, `fa.Light` draws the patch as rings at 75, 50 and 25%, and `fa.Look` on a pot adds a line such as "beside the middle: 67% of the lamp".
- **Links.** New regulars and the shop ([B1 and B2](../mobile-game.md#the-slices)). For [your own cross](your-own-cross.md) (B7): **the closet and the tent are two airs,** so a male seeds every flowering plant in his own and none in the other; plants under one lamp, or under two lamps on one timer, flower together; and from step 5 on every command and view says which pot it means. More plants also make damper air (B8) and more smell (B11).

## The build, in small pull requests

Smallest first, each one playable or testable alone. **R** is rules, **P** is page or pictures, never both in one pull request. A step with both is two. Steps 4, 5 and 9 to 11 touch the game core, so they go one after another.

| | Step | Files | Done when |
| --- | --- | --- | --- |
| 1 R | **Light by place.** One new function; nobody calls it yet | `Plugins/FeloniousSim`: new `Growing/GrowLights.h` and `.cpp`, `Tests/GrowLightsTests.cpp`. `Tools/speed/models.csv` | The table of shares above comes out of a test. Under the lamp it equals today's rule exactly |
| 2 R | **The places and the numbers** | a new table `DT_GrowSpots` in `Data/Growing`, with its row struct, `DT_Equipment.csv` and `EquipmentRow.h`, `Tools/check-data.py`, `Tools/check-structs.py`, `Data/README.md`, `Data/row-structs.md`, `Tools/balance/LongGame.cpp` and `LongGameWorld.h` | The checks refuse a place that isn't in the closet or the tent. The long game is played again with shared lamps |
| 3 R | **Val's second price.** Steps 4a, 4b and 5 of [her page](cheap-buyer-and-offers.md#building-it-small-pull-requests-smallest-first) come first | `Economy/BulkBuyers`, its tests, her table. Then one line under the tin in `Tools/prototype/web`, as a second pull request | Spare bud always sells. Selling to a regular always pays more. With one pot nothing changes |
| 4 R | **A list of pots, with one in it.** Nothing looks different | `Tools/prototype/core`: `Game.h`, `World.h`, `Game.cpp`, `GameView.cpp`, `GameSave.cpp`; `interface.md`; `build/robot.mjs`; a game in `build/old-saves` | Every old save opens, and 100 robot runs give the same money as before |
| 5 R | **Three pots, two lamps, owned gear.** Commands say which pot and which lamp | The same core files, `Day/DayModel` for the morning's words about more than one plant, `Saving/SaveSections` for the lamps, `SaveRanges.txt` | The robot grows three pots, saves and loads mid-grow, and the harvests match the table above within a tenth |
| 6 P | **The closet with room for three** | `Tools/browser-art/closet.py`, `closet_things.py`; `web/pictures`; `web/light.js` (it draws six lights at most and two lamps need seven) | The new pictures look right with one pot too, at every hour |
| 7 P | **Three pots on the page** | `web/closet.js`, `closetstage.js`, `closet.css`, `liveplant.js`, `main.js`, `goals.js` | Each pot can be tapped, watered and cut on a small phone. Three ripe plants keep a slow phone less than 45% busy (one takes 26%) |
| 8 P | **The second lamp and its timer on the page** | `web/closet.js`, `closetstage.js`, `plant.js`, `main.js` | Each lamp drags by itself, and its light on the wall moves with it |
| 9 | **The shop,** the first part of step B2: rules first, then the page | R: a small shop model in `Plugins/FeloniousSim`, the core. P: `web/phone.js`, `door.js`, `goals.js` | Pots and the lamp can be ordered from day 1, arrive in the morning, and the rent warning shows |
| 10 P | **The tent's and the lamps' pictures** | `Tools/browser-art`: a new script for the tent, and `closet_things.py`; `web/pictures`; the scene's own script and style | Tent open and shut, SP-100 and SP-200 at three heights |
| 11 | **The tent in play:** core first, then the page | R: the core files. P: the tent's scene, `room.js`, `stage.js` | Four pots grow in it, and a save from step 9 opens |
| 12 R | **Play the month again** | `Tools/prototype/build/robot.mjs`, `Tools/balance`, Val's second price, `MovingUpSavingsUSD`, this page | The ledger's days above hold within three days, the careless player with a full closet pays every rent, the busiest day is under 130 taps, and moving up first passes on day 56 |

**Until step 9 the gear can only be switched on in the Sandbox,** so an unfinished half never reaches a normal run.

**Pictures the steps need.** Sizes and minutes are guesses, from what [the rendered closet](../visual-style.md#the-browser-games-pictures) weighs today (about 300 KB) and how long it took.

| Step | New pictures | Can stay | Guess |
| --- | --- | --- | --- |
| 6 | The closet without shelf and box. The lamp's light on the wall from three places (middle, and the pair's left and right) at six heights each: 18 in place of 6. A mirrored picture won't do, since the door hangs on one side | Pots, can, plants, the GC-75 itself | 120 KB more, 30 minutes to render |
| 10 | The tent open, shut and lit at six heights. The SP-100 and SP-200, each seen from three heights | All plants and pots. The 3D models of the tent and both lamps exist in `SourceArt/Growing` | 230 KB more, 40 minutes |

**The phone is the tightest limit.** One ripe plant is 86 leaves, each moving. Four would keep a slow phone about 75% busy, by a straight-line guess. The page already has a lighter plant with a quarter of the leaves, not used yet: only the plant you're tending is drawn in full and sways.

## Assumptions, yours to reverse

1. **Prices stay as they are in the table.** They sit inside what real shops ask, or a little under.
2. **Three pots in the closet, four in the tent.** Growers put [two to four](https://edencannabisco.com/article/how-many-plants-can-you-grow-in-a-grow-tent) of this pot size in a 2 x 4 ft tent, so four is a full one.
3. **Decided by the developer, 23 December 2026: gear is on sale at any time, if you can pay.** Before that the plan opened it by the number of regulars, from day 30 on. The price of it: a careful player has bought one of everything within three weeks. The gain: buying is there from the first evening, and this part can be built before the new regulars (B1).
4. **The height rule isn't touched.** It makes light fall off faster with height than the makers' maps do (a power of 2, where the four lamps mapped at 12 and 18 inches give 1.0 to 1.3). Softening it would change version one's week, so it's a job of its own. Tried here, it changes little: the short plant beside the tall one gives 5 g in place of 3.
5. **Neighbors don't shade each other,** and reflecting walls add nothing. No measured number was found for either.
6. **No power bill,** as [decided before](../mobile-game.md#ways-not-taken).

**The scripts and raw results** are in the project's files, under `lamps-and-gear/`.
