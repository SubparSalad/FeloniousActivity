# Week two's balance, with every waiting rule switched on

**Version 6, 24 December 2026.** Each seed now ripens up to 15 game hours early or late, not 6, so counting from the first flower no longer beats the loupe ([cutting without the loupe](#cutting-without-the-loupe)). Version 5: brown hairs now only hint: each seed's hairs run up to 9 game hours early or late, and [cutting without the loupe](#cutting-without-the-loupe) is measured again. Version 4 added [why the PC demo's two weeks look poorer](#why-the-pc-demos-two-weeks-look-poorer) than these. Version 3 added [two findings of the exploit hunt, checked](#two-findings-of-the-exploit-hunt-checked): one capful too many, and cutting without the loupe. Version 2 measured everything again after [a seed planted at dusk](../bug-hunt/bugs/a-seed-planted-at-dusk-is-starved-of-light.md) was fixed; only the rows with the lamp's dial moved, which are the Maui Wowie rows. Several rules of [the grower's cut](../demo/one-room-demo.md#the-growers-cut-what-makes-it-a-weed-simulator) are built and wait, switched off, for their screens: drying, the safety line at the door, hunger, and ripeness with the loupe. The second seed packet and the night rules are already in the table. This page plays the demo's first two weeks with all of them on together, for careful, casual and careless players, and says which table values should move.

**Nothing is switched on by this page and no table changed.** Every number below was played, 100 runs for each player, by the week playthrough test's own code. To play them again:

```text
bash Tools/cut-sweep.sh --rows on careful+capful casual+capful careless
bash Tools/cut-sweep.sh --rows ships careful+capful+tonight+second+dial=planting
```

## The short answer

| Question | Answer |
|---|---|
| Do both rents still get paid? | Careful and casual players: 100 of 100, on both table sets. The careless player pays the first rent in 100 of 100 and the second in **1 of 100** (65 today), or 38 of 100 if they plant Maui Wowie (1 of 100 if they also cut the first plant on the night of day 4) |
| Should a price move to save the careless player? | **No.** The director's pick, 23 December 2026: "Rarely, let the rules bite" |
| When is the first Maui Wowie sold? | By **day 11 in 100 of 100** for anybody who turns the dial when they plant it. By day 10 only for a player who cuts the first plant on the night of day 4, as [the lesson](../demo/first-ten-minutes.md) teaches: then 100 of 100 |
| Does the loupe pay? | Yes. Over two weeks the careful player takes $613 cutting by the loupe, $503 cutting the next morning, $459 cutting by the hairs, and $466 never feeding |
| Which table values should move? | **None.** The values that wait are right as they are. [What to set at switch-on](#the-values-that-switch-on) lists them |

## How it was measured

- **Today:** the `GrowersCut` rows as they are. The `Phone` row plays the same weeks for these players; only its real minutes differ.
- **Everything on:** the same rows with [the values that switch on](#the-values-that-switch-on).
- **Quick seeds only:** the three starter seeds, Northern Lights, one after another.
- **With Maui Wowie:** the second packet's seed goes in second, with the dial turned to 6 a.m. to 6 p.m. as it's planted. These players leave the closet shut while the lamp is off.
- **Money** is what sales brought in, in the middle run of the 100. Everybody starts with $60, and rent is $160 on days 7 and 14.
- **The players:** careful looks every hour, casual every 3 hours, careless every 8 hours and never feeds, never jars and never changes the phone's price. Careful and casual players feed a capful when the plant is hungry.

## Money and rent, today against everything on

Quick seeds only:

| Player | Money, both weeks: today | everything on | In the jar before rent two: today | everything on (1 run in 10 has less than) | Rent two paid: today | everything on |
|---|---|---|---|---|---|---|
| careful | $641 | $613 | $541 | $513 ($482) | 100 | 100 |
| casual | $574 | $452 | $474 | $352 ($328) | 100 | 100 |
| careless | $264 | $237 | $164 | $137 ($119) | 65 | **1** |
| shortcut (dries by the lamp, never jars) | $399 | $392 | $299 | $292 ($254) | 100 | 100 |

With Maui Wowie:

| Player | Money, both weeks: today | everything on | In the jar before rent two: today | everything on (1 run in 10 has less than) | Rent two paid: today | everything on |
|---|---|---|---|---|---|---|
| careful | $648 | $539 | $548 | $439 ($404) | 100 | 100 |
| casual | $600 | $456 | $500 | $356 ($333) | 100 | 100 |
| careless | $278 | $253 | $178 | $153 ($135) | 100 | **38** |
| careful, cuts the first plant the night of day 4 | $640 | $521 | $540 | $421 ($406) | 100 | 100 |
| casual, the same | $598 | $472 | $498 | $372 ($357) | 100 | 100 |
| careless, the same | $268 | $236 | $168 | $136 ($114) | 63 | **1** |

The first rent is paid in 100 of 100 by every player in every row.

**What it means for each player:**

- **Careful:** safe, with about $350 over after the second rent. That money is what gear is for, once the lamps and gear design lands.
- **Casual:** safe, but everything on costs them a fifth of their money ($574 to $452). Nearly all of it is drying: a plant cut in the morning isn't dry until the evening, so that day's texts go unanswered. It teaches itself, and the lesson already says it: cut in the evening.
- **Careless:** the second rent needs $320 by day 14 and they reach about $297. They were $4 over the line today, so any rule that costs them $5 sinks them, and the loupe's rules cost them $20: they sleep through the peak, the resin goes amber, and weak bud pays less.

## Money in the jar at bedtime, day by day

The middle run of 100, in dollars. Rent comes out at the end of day 7, so day 8 is the low point.

| Day | 1 to 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| careful, today | 127 | 299 | 299 | 398 | 238 | 238 | 289 | 289 | 441 | 541 | 541 |
| careful, everything on | 127 | 205 | 299 | 299 | 144 | 228 | 277 | 277 | 418 | 418 | 513 |
| casual, today | 127 | 275 | 275 | 365 | 205 | 205 | 251 | 296 | 388 | 473 | 473 |
| casual, everything on | 127 | 127 | 274 | 274 | 114 | 169 | 229 | 235 | 324 | 349 | 352 |
| careless, today | 127 | 192 | 192 | 192 | 32 | 97 | 97 | 101 | 102 | 158 | 164 |
| careless, everything on | 127 | 184 | 184 | 184 | 24 | 72 | 74 | 86 | 87 | 127 | 137 |
| careful with Maui Wowie, everything on | 127 | 294 | 294 | 294 | 134 | 134 | 269 | 271 | 421 | 421 | 421 |
| careless with Maui Wowie, everything on | 127 | 173 | 173 | 173 | 13 | 74 | 77 | 80 | 80 | 122 | 136 |

The two Maui Wowie rows cut the first plant on the night of day 4. With drying on, the first money of a harvest comes a day later for everybody, and day 8 gets tighter: the careful player ends day 8 with $144, not $238.

## The first Maui Wowie sale

Runs of 100 where the first Maui Wowie was sold by that day, everything on, the dial turned at planting:

| Player | By day 10 | By day 11 | By day 12 |
|---|---|---|---|
| careful, cuts the first plant when the loupe says so | 61 | 100 | 100 |
| casual, the same | 37 | 100 | 100 |
| careless | 83 | 100 | 100 |
| any of the three, cutting the first plant the night of day 4 | 100 | 100 | 100 |
| careful, turns the dial only when the white hairs don't come | 0 | 100 | 100 |

On today's tables all of them sell it by day 10 in 100 of 100.

**Day 10 is the lesson's reward, not a number in a table.** The pot is the limit: Maui Wowie can't go in until the first plant comes out, and with ripeness on, a seed ripens up to 6 hours early or late, so for some players the first plant isn't ripe until the morning of day 5. No value reaches day 10 for them without making Maui Wowie quicker, and it's meant to be the slow, big one. A day later costs nothing that matters: both rents are paid either way.

**Cutting that night has a small price.** The first plant comes off about 9 hours early (on today's tables 19 g dry, not 23 g, for the careful player), and Maui Wowie planted at dusk flowers half a day younger: 35 g, not 40 g, on today's tables. With everything on there's nothing in it: 34.5 g against 35 g. Version 1 of this page showed a bigger loss, and for a casual player a much bigger one ($451 over two weeks on today's tables, where it's $598 now). That was [a bug](../bug-hunt/bugs/a-seed-planted-at-dusk-is-starved-of-light.md), fixed since: a new plant's first night was counted as a day without light.

**The fix costs one player: the careless one who cuts that night.** Their Maui Wowie goes in at 3 p.m., three hours before the lamp goes off, and its first night used to starve it. Now it grows at full speed from the first evening and is a fifth bigger by day 7. It reaches the lamp this player never raises in the first hours of day 7, where the starved one reached it later that day, so the lamp burns it through all of day 7's light as well as day 8's, and its pot runs dry before the morning look on day 8. It comes off at 14 g, not 17 g, and that player pays the second rent in 63 of 100 on today's tables (96 before the fix) and 1 of 100 with everything on (30 before). A healthy plant asks more of its grower. Read hour by hour from one run's diary.

**A player who never turns the dial** gets no Maui Wowie at all. The careful one lives off the first harvest and pays the second rent in 81 of 100 with everything on (100 today). The careless one's plant dies in 100 of 100 and they're evicted: it never flowers, grows past a metre and dies on day 9 with water and food in the pot, so most likely it reaches the lamp they never move. The page has to make the dial hard to miss.

## What Maui Wowie is worth in two weeks

With everything on, a careful player takes **$539 with Maui Wowie and $613 without**. The regulars buy 45 g to 48 g in two weeks whatever is in the jars, so the bigger harvest mostly isn't sold: 36 g is left on day 14, against 18 g. And the third harvest comes too late to sell. Counted as cash plus bud in the jars, Maui Wowie is ahead.

Its bud also scores the same as Northern Lights (69), though it's the stronger strain: 12 hours under the starter lamp is half the light a plant gets in 24.

So in the demo's two weeks the big strain earns less money, by design of the regulars and not by any price. The two things that would make it pay are designed and not built: [the Saturday buyer and "Offer less"](../proposals/cheap-buyer-and-offers.md), and a stronger lamp, from the lamps and gear design that's on its way. Nothing here stands in their way.

## What each rule costs alone

One rule switched on at a time, quick seeds only. Money over both weeks, and the careless player's second rent:

| Switched on | careful | casual | careless | careless pays rent two |
|---|---|---|---|---|
| nothing (today) | $641 | $574 | $264 | 65 of 100 |
| buds come off wet | $659 | $443 | $261 | 56 |
| the door turns away an unsafe bag | $641 | $574 | $264 | 65 |
| the plant gets hungry | $641 | $574 | $264 | 65 |
| ripeness and the loupe | $618 | $516 | $244 | 1 |
| everything | $613 | $452 | $237 | 1 |

- **Drying** is what costs the casual player, and it pays the careful one a little: slow-dried bud keeps its smell.
- **The safety line** turned away no bag in 1,800 runs. It only bites on moldy jars, and none of these players made one.
- **Hunger** costs nothing to a player who feeds, and the careless player's plant is held back by light before food. A careful player who never feeds takes $466, not $613.
- **Ripeness** takes a sixth off every harvest's weight (59 g, not 70 g, for the careful player's three), because buds slow down as they ripen, and it's the rule that sinks the careless player.

## The values that switch on

These are the numbers "everything on" played. **None of them should change.** The director looked at two of them on 24 December 2026 ([below](#two-findings-of-the-exploit-hunt-checked)): a capful too many stays deadly, and the hairs will get a roll of their own, which is a new value and not one of these. The loupe's values make the loupe worth $150 over cutting at the last brown hair, and softer values didn't save the careless player anyway (below).

| Table | Row | Column | Today | Switched on | Where the number waits |
|---|---|---|---|---|---|
| `DT_PlantRules` | `GrowersCut` | `WetMoisture` | 0.12 | 0.75 | the `Demo` row |
| `DT_GameRules` | `GrowersCut`, `Phone` | `RefuseBelowSafety` | 0 | 70 | [the proposal](../proposals/perfect-weed-simulator.md), slices 2 and 3 |
| `DT_PlantRules` | `GrowersCut` | `AmberPotencyLoss` | 0 | 0.35 | `WithFeedingAndLoupe` in `Plugins/FeloniousSim/Tests/PlantData.h` |
| | | `RipeBudGrowthLoss` | 0 | 0.6 | the same |
| | | `RipeningSpreadGameHours` | 0 | 15 | the same |
| | | `HairsTurnRipeness` | 0 | 0.3 | the same |
| | | `HairsBrownRipeness` | 0 | 0.7 | the same |
| | | `HairsSpreadGameHours` | 0 | 9 | the same |

**Hunger is switched on** (24 December 2026, with the bottle): `StartFeed` 0.45, `FeedUseMultiplier` 4.5 and `FeedPerCapful` 0.4 are in the table now, so they've left this list. `bash Tools/cut-sweep.sh` reads the last six from that file, so they're typed in one place. Rent, the buyers' budgets, what each grade pays, the starting cash and the packet's day all stay as they are.

## The careless player's second rent: what was tried

The director chose to change nothing. These are the measured choices, kept for the day it's looked at again. "Pays rent two" is out of 100, everything on. The Maui Wowie column runs from the player who also cuts the first plant on the night of day 4 to the one who cuts it when it's ripe.

| Change | careless, quick seeds | careless with Maui Wowie | What else moves |
|---|---|---|---|
| none (the pick) | 1 | 1 to 38 | |
| Mids pay 0.80 of the usual price, not 0.70 | 52 | 43 to 75 | shortcut player +$8 |
| Mids pay 0.85 | 65 | 62 to 83 | shortcut player +$26 |
| Mids pay 0.90 | 82 | 73 to 94 | shortcut player +$42 |
| Mids pay 0.85 and Shake 0.55, not 0.40 | 93 | 72 to 93 | shortcut player +$27 |
| start with $80, not $60 | 49 | 40 to 83 | everybody +$20 |
| start with $100 | 88 | 78 to 97 | everybody +$40 |
| a stash jar of 10.5 g, not 7 g | 74 | 51 to 82 | careful +$45 |
| `AmberPotencyLoss` 0.25, or 0.15 | 4, or 9 | 1 to 43, or 2 to 54 | the loupe matters less |
| `RipeBudGrowthLoss` 0.4 or 0.2 | 1 | 0 to 40 | |
| `RipeningSpreadGameHours` 3 | 0 | 0 to 43 | |

- **Only a price or the starting cash reaches them,** and neither touches a careful or casual player's money. Both are live tables: Mids at 0.85 today, before the rules go on, would lift the careless player from 65 to 99.
- **Room for what's planned:** [the cheap buyer's page](../proposals/cheap-buyer-and-offers.md) measured that "Offer less" lifts today's 65 to 92. With no price moved here, all of that room is still there.

## Two findings of the exploit hunt, checked

[The exploit hunt](../research/exploit-hunt.md) found two things by working the plant rules out for one plant. Both are played here over the whole two weeks, 100 runs each, everything on. A careful player who feeds right takes $613 and a casual one $452.

### One capful too many

Three mistakes with the bottle, each made on every plant: two capfuls when the leaves pale ("one for luck"), a capful in the can as well whenever the pot is topped up, and two capfuls on the seedling "to give it a start". Money is for both weeks.

| The values | careful, two when pale | careful, one in the can as well | careful, two on every seedling | casual, two on every seedling |
|---|---|---|---|---|
| as they wait: a capful adds 0.4, burn is total at 1.25 | $470 | $486 | every plant dies, evicted at the first rent | the same |
| a capful adds 0.25 (the hunt's repair) | $613 | $613 | $481 | $262, the first rent paid in 85 of 100 and the second in 56 |
| a capful adds 0.3 | $610 | $612 | $289, the second rent paid in 78 of 100 | not played |
| 0.3, and burn is total at 2 | $612 | $613 | $504 | $378 |
| 0.4, and burn is total at 2 | $510 | $577 | $358 | the first rent paid in 71 of 100, the second in 1 |
| 0.4, and burn is total at 2.5 | $592 | $596 | $467 | $314, the second rent paid in 99 of 100 |
| 0.4, and burn is total at 3 | $598 | $601 | $488 | $372 |

- **The finding holds.** With the values that wait, two capfuls on a seedling kill it, and a player who does it to every plant never harvests and is evicted at the first rent in 100 of 100. One for luck costs a careful player nearly a quarter of their money.
- **The smaller capful isn't enough.** Nothing dies for the careful player, but the casual one who doses seedlings still loses the run nearly half the time. And an extra capful on a grown plant then costs nothing at all, so "a capful in every can" becomes the right way to play and hunger stops being a choice. Two tests that hold the feeding design fail on it: one capful no longer lasts to the peak, and a capful with every can burns nothing.
- **A gentler burn keeps everybody in the game.** `FeedBurnMax` is the soil food where burn is total, 1.25 today. At 3, with the capful left at 0.4, every mistake costs money and none costs the run: about a fifth for the seedling mistake, $12 to $15 for the others. The price is a fainter warning: with it at 2.5 the leaf tips of a plant fed with every can brown to 0.03 or 0.04, where the design's test asks for 0.05, and it comes off 7% lighter, where the test asks for 10%.
- **Players who feed right don't notice:** $613 and $452 with a capful anywhere from 0.2 to 0.4, at 3 to 6 capfuls in two weeks, and they never reach burn.

How hard a mistake should hit is a choice about how feeding feels. **The director chose to keep it deadly** (card, 24 December 2026, 00:55 UTC): the values stay as they wait, a capful at 0.4 and burn total at 1.25. That puts it on the bottle's screen, point 7 of the list below.

### Cutting without the loupe

A player could skip the loupe by counting hours, from the last brown hair or from the first flower. **The director chose to close both** (cards, 24 December 2026): the hairs only hint (`HairsSpreadGameHours` 9, each seed's hairs early or late of its resin), and seeds of one strain finish further apart (`RipeningSpreadGameHours` 15 where it was 6, about 12 days either way in the plant's own time). The careful player, quick seeds, by how they decide to cut:

| They cut | With ripening 6 hours apart | With 15 |
|---|---|---|
| with the loupe, at the first look with the resin all cloudy | $604 | **$597** |
| with the loupe, the best share of cloudy resin tried (97%, then 99%) | $610 | **$601** |
| 48 hours after first seeing flower, the best count | **$619** | $590 |
| at the first look with every hair brown | $458 | $490 |
| the best count of hours after that look (12, then 11) | $596 | $551 |

Money is for both weeks, 100 runs each, with the hairs 9 hours apart in both columns.

- **The loupe is now the best way to cut.** Counting from the first flower takes $11 less than the loupe used well. Counting from the hairs takes $50 less and misses the first rent in 4 runs of 100.
- **With Maui Wowie** counting 17, 23 or 29 hours after the hairs takes $502, $497 or $473, against $506 with the loupe.
- **Nobody who was tested loses the first rent** for the wider spread: the careless first week still pays it in 100 of 100. The careful player's two weeks move from $613 to $606 and the casual one's from $452 to $450 ([the report](grower-cut.md)).
- **The hairs' 3 hours, as first proposed, did nothing.** Any cut from 9 to 14 hours after the last brown hair takes about the same money. 9 hours was the smallest spread tried that puts counting behind.

What the wider spread also changes, seed by seed, on the grower's cut with every rule on:

- **The hunger warning** comes 10 to 43 hours before a plant is ripe (the tests held 16 to 36). The latest seeds pale again before their peak after one capful, though they weigh the same, and one never fed loses up to 2% of its health.
- **An early seed can finish before broken-night seeds form:** 56 of 288 grows with both nights broken and nobody picking had none. Two broken nights cost 6.3% to 17.6% of the weight with every male flower picked.
- **Cutting on the brown hairs** loses anything from nothing to two thirds of one plant's weight, since a seed may brown in the night.

The other tables on this page were measured with ripening 6 hours apart.

## What the screens have to get right

Found while teaching the simulated players the new rules. Each one changed a result by more than any table value.

1. **The price is fixed when the buyer knocks.** A player who prices by the bud has to set it before the knock, not at the door. The simulated players set it at the door and lost a third of a week's money to buyers walking away. The page should show the next bag's bud beside the price. *Note, 24 December 2026: the price is now fixed at your yes to the text, so it has to be set before the yes, and the simulated players now set it there. The numbers on this page haven't been changed for it.*
2. **Pale leaves have two causes,** hunger and poor health. A player who feeds whenever the plant looks pale overfeeds a sick plant and burns it. The hungry look has to be told apart from the sick one.
3. **The pot has to last the dark.** A casual player who keeps the closet shut all night lost Maui Wowie to thirst in 30 of 100 runs until they topped the pot up at the last look before the lamp went off. A word from the game at that look would do it.
4. **Cut in the evening.** Buds cut in the morning are dry too late to sell that day.
5. **The dial.** A photoperiod seed under a lamp that never goes off makes nothing, and the careless player's dies.
6. **The lamp has to go up with the plant.** Maui Wowie passes a metre in three days of flowering. The careless player never raises the lamp, the plant grows into it and burns, and that costs them the second rent (above, under the first Maui Wowie sale).
7. **Never feed a seedling.** Overfeeding stays deadly by the director's choice: two capfuls on a seedling kill it, and one for luck on a grown plant costs nearly a quarter of the money. The bottle has to say how much, and the leaf tips have to show it early.

## Why the PC demo's two weeks look poorer

The PC demo has a two-week test of its own, `Plugins/FeloniousSim/Tests/DemoPlaythroughTests.cpp`. Until 24 December it stopped one step before day 14's rent. With the rent counted, its careful player ends with about $190 and its ordinary player can't pay the second rent in 3 runs of 10. On this page a careful player has $541 before that rent, so $381 after it, and everybody but the careless player pays both in 100 of 100. **Both are right: they play different games.** This page plays the `GrowersCut` row of `DT_GameRules`, which is the browser game. That test plays the `FullDemo` row, the PC demo as it will be once versions 2 to 6 are built, which nobody can play yet.

An ordinary player's two weeks, on today's tables (100 runs here, 500 there):

| | Browser game (`GrowersCut`), casual player | PC demo (`FullDemo`), normal player, Northern Lights Auto twice |
|---|---|---|
| In the jar at the start | $60 | $60 |
| Handed over at the start | 8 g, free, and three seeds | Plumber's ounce, 28 g, with $150 owed on day 10, and one seed |
| Harvests | three, 63 g in all | two of 14 g, and the second is dry too late to sell all of it |
| Sold | 47 g for $574, which is $12.20 a gram | 52 g for $489, which is $9.35 a gram |
| Both rents | $320 | $320 |
| Plumber's debt | | $150 |
| The second seed, a drying line and jars | | $40 |
| The electric bill | | $27 |
| Left after day 14's rent | **$314** | **about $35** in the 343 runs of 500 that pay it; the others are about $33 short |

- **The same customers buy about 50 g in both.** What differs is the price and the bills.
- **$85 more from the regulars, for 5 g less,** is the grower's cut: in the browser game a regular pays by the harvest's score (`bPriceFollowsScore`). In the `FullDemo` row that is switched off, so decent bud sells at the plain $10 or under.
- **$217 of bills** exist only in the PC demo: Plumber, the gear and the electricity. The fronted ounce pays for them once, and then there are only two small harvests to live on.
- **This page's own tool does take day 14's rent.** Checked run by run: the jar after the last night is the jar at bedtime less $160 in every run that paid, and no run that failed had more than $159 at bedtime. The tool only plays rows where a missed rent means eviction at once, which is all three of the browser game's.

**The good ending's bar of $140 is the right repair.** It was $300 while the test still counted the $160 of rent, so every player sits where they sat before. Over 500 runs each: a careful player with the stronger lamp, Maui Wowie for the second grow and the leftovers sold to Plumber ends with $152 to $289 and reaches it in 500; the same player without the lamp ends with $120 to $168 and reaches it in 201; an ordinary player never does. The lamp costs $110 and brings $165: $44 more at the door for better bud, and $121 for the 30 g more that Plumber takes at $4, because the second harvest comes too late for the regulars to buy more than 13 g of it.

**The ordinary player's second rent** is a real fault of the `FullDemo` row, and it's [written down](../bug-hunt/bugs/plain-player-short-on-day-14.md). Their account comes out $12 over the line on average, so three runs in ten fall under it. The smallest repair measured: Plumber is owed $110, not $150. Then the ordinary player and the careful one with no upgrades both pay both rents in 100 of 100, and the good ending's bar has to go up by the same $40, to $180, to stay as hard. It isn't made here. Before anybody plays that row, pay by score, bigger bags and gear are likely to reach it (an assumption: none is decided for it yet), and each moves this money more than $40 does.

## How the simulated players changed

`Tools/balance/CutSweep.cpp` plays the weeks with `Plugins/FeloniousSim/Tests/WeekPlaythroughTests.cpp`. That player learned the second packet, the dial and the closet door, capfuls, cutting by the hairs or the next morning, and the lesson's cut on the night of day 4. All of it is off unless a player is given the habit, so version one's weeks play as before.

One habit changed for everybody who prices by the bud: they now set the price before the knock (point 1 above). That moved today's numbers in [the grower's cut sweep](grower-cut.md): careful $619 to $641, casual $553 to $574. *Note, 24 December 2026: since the price is fixed at the yes, they set it before the yes. That moved the casual player from $574 to $572 and nobody else on today's tables. The tables on this page are from before that.*

## What this leaves out

- **"Offer less", the Saturday buyer and haggling by text** are designed and not built, so they aren't played.
- **Buying gear.** Nobody here spends money, so the jar only fills.
- **The browser's copy of the rules** wasn't run. The PC models were, and a check keeps the two the same.
- **Real players.** These are three fixed sets of habits. A first-time player is somewhere between casual and careless.
