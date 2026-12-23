# The long game: eleven months of play

Six kinds of simulated player each play 330 in-game days, 40 times over, to find where the whole game's economy breaks. Made by `bash Tools/long-game.sh`. The tables in this page are filled in by that script, and the words around them are written by hand, from the tables as of 22 December 2026.

**The first report found a stall, and five numbers were changed to fix it.** The last of them, when crew can join, was the director's choice. A sixth change brought the Boss rung to its planned day. They're all in the whole game's own rows. The one-room demo, version one and the 14-day demo, plays exactly as it did, and version one has [its own sweep](week-one.md). The other findings end with a **lever**: which number to move, and what moving it did here. Those are still the director's call.

**What it can and can't tell you.** It counts dollars, days and arrests. It can't tell you what's fun, and a clever person will find things these players don't. Trust the size and direction of a result, not its last digits. [What was real and what was a stand-in](#what-was-real-and-what-was-a-stand-in) is at the bottom.

## The short version

1. **The start moves now.** The car comes around day 43 instead of day 69. The plan says 35.
2. **The laundromat is in reach.** It arrives around day 65, 52 real hours, and the economy design hoped for 40 to 55. At its whole price and the old numbers hardly anybody ever bought it.
3. **A runner is worth hiring,** and the first one comes around day 120 to 145, near the plan's day 130. Before, a crew cost the Steady player $30,000 over the eleven months. Now it brings $20,000. Players who stay small never have a crew. Growers and trimmers still aren't needed.
4. **Growing pays.** The Steady player, with 48 plants, keeps more than the Careful one with 12.
5. **Big grows are safe from searches.** Even 240 plants hardly ever bring a warrant. What gets people caught is selling to the undercover officer and traffic stops.
6. **Boss comes on time now,** around day 214 to 228 against the plan's 220. It takes a block that's yours and $45,000 saved. It took only 40 customers before, and came around day 55.
7. **Without honest day work, everybody is evicted around day 18.** The first month needs it, or a softer debt.
8. **No runaway money.** Weekly sales level off for everybody, or fall.

## What changed, one number at a time

Each row adds one change to the row above it. Days are for the middle one of five players (everyone but Careless), and then the earliest and latest of the five.

<!-- made by Tools/long-game.sh: steps -->
| Change | First $1,000 | Car | Laundromat | Steady hires | Hustler hires | Steady keeps | Hustler keeps |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Before any change | day 30 (24 h), 29 to 31 | day 72 (58 h), 57 to 84 | day 160 (128 h), 128 to 177 | day 101 | day 100 | $93,506 | $67,776 |
| The ounce at $120 | day 25 (20 h), 22 to 26 | day 62 (50 h), 57 to 70 | day 114 (91 h), 100 to 128 | day 82 | day 80 | $132,865 | $78,570 |
| And the car at $600 | day 25 (20 h), 22 to 26 | day 43 (34 h), 42 to 51 | day 97 (78 h), 90 to 111 | day 95 | day 101 | $143,548 | $81,977 |
| And a runner brings 20 orders a shift | day 25 (20 h), 22 to 26 | day 43 (34 h), 42 to 51 | day 97 (78 h), 90 to 121 | day 95 | day 101 | $160,235 | $117,583 |
| And the laundromat for $500 down | day 25 (20 h), 22 to 26 | day 43 (34 h), 42 to 51 | day 65 (52 h), 58 to 65 | day 93 | day 102 | $159,462 | $112,492 |
| And crew from 100 customers: **the tables now** | day 25 (20 h), 22 to 26 | day 43 (34 h), 42 to 51 | day 65 (52 h), 58 to 65 | day 145 | day 120 | $173,244 | $122,894 |
<!-- end: steps -->

| Number | Before | Now | Where |
| --- | --- | --- | --- |
| The Plumber's ounce | $170 | $120 | `ContactOuncePriceUSD`, in the new `FullGame` row of `DT_GameRules` |
| The first car | $1,500 | $600 | `Car_Private` in `DT_Unlocks` |
| Orders a runner brings in a shift | 10 | 20 | `Runner` in `DT_CrewRoles` |
| What Lorna wants first for the laundromat | $1,500 | $500 | `DownPaymentUSD` in `DT_FrontRules` |
| Customers before anybody joins your crew | 25 | 100 | `Runner_Hire` in `DT_Unlocks`, and the trimmer and lookout rows |
| What makes you a Boss | 40 customers | $45,000 saved, and a block that's yours | `Block_Hold` in `DT_Unlocks` |

- **The ounce** did the most. At $170, with each one in the same week 10% dearer, there was hardly anything left in the fifth. It can't go below $112: the Plumber buys back at $4 a gram, so a cheaper ounce could be sold straight back at a profit.
- **The car** at $600 is a rough one from a private seller. At $800 the middle player has it on day 46.
- **The runner's** wage stays at $120 a shift.
- **The laundromat** keeps its $9,000 price, its income, and half of each week to Lorna until she's paid. Only the first payment is smaller, so she's paid about two weeks later, after 17 weeks instead of 15. The [front design](../fronts.md) agrees. $750 down brings it about three weeks later than $500 does, and $1,000 about four.
- **Crew from 100 customers** is the director's choice. At 25 a player could hire around day 40, about 50 days before a runner earned their wage. The Steady player reaches 100 around day 132 and the Hustler around day 104. The Careful, Grower and Casual players never do, so they work alone.
- **Boss** isn't in the table of steps, because it changes no money: changed by itself, it left every other number the same to the dollar. [More on it below](#how-long-the-climb-takes).
- **The demo is untouched.** Its rows in `DT_GameRules` haven't changed, and the whole game has a row of its own, `FullGame`. No build uses that row yet.

**These numbers don't match the first report's "before".** The simulated players used to hire by a simple rule and keep people who cost more than they brought in. Now they hire when somebody looks likely to earn their wage and more, and let go of a runner who doesn't. The rows above all play the new way, so they compare fairly. They also all buy the laundromat on Lorna's terms, which the money code doesn't have yet.

## The six players

- **Careful**: filters on every tent, few callers, a clean car, 12 plants.
- **Steady**: grows at a sensible pace and backs off when people talk. 48 plants.
- **Hustler**: every customer, every address, every hire, and no to every rival.
- **Grower**: few customers, most of the crop sold by weight off the map.
- **Careless**: no filters, short bags, bags on the car seat.
- **Casual**: a few hours a day, the regulars, 6 plants.

## How long the climb takes

Real pace: an in-game day is 48 real minutes, so hours are real hours of play. A day counts when at least half of the 40 playthroughs got there.

<!-- made by Tools/long-game.sh: rungs -->
| Rung | Planned | Careful | Steady | Hustler | Grower | Careless | Casual |
| --- | --- | --- | --- | --- | --- | --- | --- |
| The door | day 14 (11 h) | 15 (12 h) | 14 (11 h) | 14 (11 h) | 15 (12 h) | 30 (24 h) | 14 (11 h) |
| On the road | day 35 (28 h) | 42 (34 h) | 51 (41 h) | 43 (34 h) | 42 (34 h) | 137 (110 h) | 49 (39 h) |
| Supplier | day 70 (56 h) | 57 (46 h) | 71 (57 h) | 71 (57 h) | 106 (85 h) | no | 155 (124 h) |
| Operator | day 130 (104 h) | no | 132 (105 h) | 104 (83 h) | no | no | no |
| Boss | day 220 (176 h) | no | 214 (171 h) | 228 (182 h) | no | no | no |
| The way out | day 300 (240 h) | 267 (214 h) | 303 (242 h) | no | no | no | no |
| First $1,000 earned | day 19 to 26 (15 to 21 h) | 26 (21 h) | 25 (20 h) | 22 (18 h) | 26 (21 h) | 43 (34 h) | 25 (20 h) |
<!-- end: rungs -->

**The first half fits the plan, or nearly.** The first $1,000 is in its band, On the road is a week or two behind, and Supplier is on time for the players who grow the business.

**Operator is on time for the players who grow,** and out of reach for those who stay small. It needs 100 customers for a runner.

**Boss is on time too.** It takes two things:

- **A block that's yours.** You make half its sales and somebody from your crew is posted there, as `Holding` in `DT_TurfLevels` says. The first report skipped this and counted anybody with 40 customers. By itself it would still come too soon, around day 148 for the Steady player and day 132 for the Hustler.
- **$45,000 saved,** cash and bank together. That's what `DT_Rungs` already planned for an Operator to save before moving up. You need to have it, not spend it.

Steady gets there in nearly every playthrough and the Hustler in more than four of five. The others never have a crew, so they never hold a block. The amount isn't touchy: anything from $35,000 to $60,000 keeps both players between about day 184 and day 232.

**The Steady Boss is a small one.** `DT_Rungs` plans $30,000 of sales a week for a new Boss. The Steady player sells about $8,900 by then, and the Hustler touches $30,000 only in their best weeks. That's a question for when blocks and factions are built.

## The first two months

The Steady player sells $800 in week 4 and $2,250 in week 10, where the old numbers gave $1,300. They still sit between $2,200 and $3,000 from week 8 to week 16, saving for the house and the second grow, and then climb to about $8,900 a week.

**Lever:** `ShopAroundPercentPerDay` in `DT_TurfRules` from 6 to 12 brings the Steady player's car from day 56 to day 46 and the first $1,000 from day 29 to day 22. It's the next number to try if the start still feels slow in play.

## Where everybody ends up

<!-- made by Tools/long-game.sh: ends -->
| Player | Sales | Kept after costs | Cash at the end | In the bank | Customers | Plants | Ever arrested | First arrest | Days inside |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Careful | $134,334 | $91,534 | $1,672 | $78,832 | 40 | 12 | 0% | not reached | 0 |
| Steady | $293,918 | $173,244 | $87,526 | $75,336 | 116 | 48 | 100% | day 56 | 5 |
| Hustler | $441,682 | $122,894 | $5,567 | $53,564 | 208 | 240 | 100% | day 41 | 18 |
| Grower | $267,055 | $88,304 | $74,484 | $3,031 | 31 | 240 | 0% | not reached | 0 |
| Careless | $9,807 | -$50 | $230 | $8 | 0 | 3 | 100% | day 20 | 143 |
| Casual | $93,373 | $48,583 | $1,492 | $18,021 | 26 | 6 | 100% | day 86 | 3 |
<!-- end: ends -->

*Kept after costs* is sales minus everything spent on the business. It leaves out clean money from a front.

Cash in hand at the end of each month:

<!-- made by Tools/long-game.sh: cash -->
| Player | Month 1 | 3 | 5 | 7 | 9 | 11 |
| --- | --- | --- | --- | --- | --- | --- |
| Careful | $396 | $1,690 | $3,792 | $1,978 | $1,644 | $1,608 |
| Steady | $412 | $1,123 | $1,336 | $24,116 | $53,312 | $76,914 |
| Hustler | $455 | $648 | $1,876 | $4,908 | $46,964 | $15,739 |
| Grower | $404 | $1,613 | $970 | $2,266 | $3,868 | $56,202 |
| Careless | $178 | $180 | $376 | $320 | $284 | $254 |
| Casual | $402 | $1,070 | $2,368 | $4,340 | $5,085 | $1,370 |
<!-- end: cash -->

Low cash in the Careful and Casual rows isn't trouble: their money is in the bank, washed.

**The Hustler does worse than the Steady player.** They sell half as much again and keep less, mostly because of their own habits: they bank half as much again as they can explain, and push the shop's books past what's safe. The same player with honest books keeps $198,000 instead of $117,000 (60 games each). That's the game working: greed at the till is what the auditor is for.

## Who is worth hiring

Money kept over eleven months, 100 games each:

| Who they hire | Steady | Hustler | Grower |
| --- | --- | --- | --- |
| Nobody | $153,000 | $116,000 | $92,000 |
| Runners only | $176,000 | $178,000 | never hires |
| Trimmers only | never needs one | $120,000 | never hires |
| Growers only | never needs one | never needs one | never hires |
| Whoever looks worth it | $173,000 | $123,000 | never hires |
| *Whoever looks worth it, with the old numbers* | *$105,000, against $136,000 alone* | *$79,000, against $109,000 alone* | *$78,000, the same as alone* |

- **A runner earns it for the Steady player,** clearly. For the Hustler runners alone bring much more, but the growers they then hire to fill their days take most of it back.
- **Growers still aren't worth their wages.** One costs $1,000 a week and tends 12 plants a shift, which grow about $2,300 worth on the street if there's somebody to buy it.
- **This leans on a guess:** that looking after one plant takes 3 in-game minutes a day. At 9 minutes the Steady player's crew still pays. At 20 it doesn't, and everybody earns far less.

**Lever:** `WorkPerShift` for the Grower in `DT_CrewRoles`. I left it alone, because one kind of worker worth hiring was the goal, and Update 2 is far away.

## Two loopholes, closed

### Crew on $1 a shift ([issue 95](https://github.com/SubparSalad/FeloniousActivity/issues/95))

A crew cut to $1 a shift used to stay for months. Two rules end that:

1. **A pay cut hurts at once.** Cutting the whole wage costs 40 loyalty (`PayCut` in `DT_CrewLoyalty`) and a smaller cut costs its share. Any cut costs at least the 8 a raise earns, so cutting a wage and putting it back gains nothing.
2. **Nobody starts without a week's wage up front,** at the wage they ask and on top of their pay. For a runner that's about $600.

How many of four people are still there after 2, 8 and 26 weeks, paid on time every Friday, 200 playthroughs each:

| Pay | Before | Now |
| --- | --- | --- |
| Raises given when asked | 100 / 99 / 99% | 100 / 99 / 99% |
| Raises ignored | 100 / 99 / 77% | 100 / 99 / 77% |
| 10% less than they ask | 100 / 94 / 33% | 100 / 94 / 33% |
| A quarter less | 100 / 94 / 33% | 100 / 90 / 27% |
| Half | 100 / 94 / 33% | 77 / 60 / 3% |
| **$1 a shift** | **100 / 94 / 33%** | **17 / 1 / 0%** |
| Cut to $1 every Friday, put back an hour later | 100 / 100 / 99% | 39 / 0 / 0% |

And what the player keeps over the eleven months, 60 games each:

| Pay | Steady before | Steady now | Hustler before | Hustler now |
| --- | --- | --- | --- | --- |
| What they ask | $170,000 | $173,000 | $119,000 | $130,000 |
| Half | $126,000 | $132,000 | $96,000 | $85,000 |
| $1 a shift | $106,000 | $68,000 | $52,000 | $62,000 |

Working alone keeps $153,000 and $116,000, so paying badly is now always worse than having nobody. The differences between before and now in the first row are luck: somebody who pays properly hardly notices.

**It takes both rules.** With only the pay cut, people on $1 leave before they know enough to talk, the player replaces them for free, and the Hustler keeps $131,000, more than by paying fairly. With only the week up front, a $1 crew stays and talks to police.

I first tried a third rule, being underpaid hurting more the further under it is. It turned out not to be needed.

### The laundromat open all night ([issue 96](https://github.com/SubparSalad/FeloniousActivity/issues/96))

Every hour past the usual 98 a week now costs an attendant's wage, $16.20, and new hours count from the next week, so changing them just before the books close does nothing. A full shop leaves $1,032 a week at the usual hours and $966 around the clock, where it used to leave $1,759. Staying open until midnight still pays for a full shop, $1,166, and only for one. [The front design](../fronts.md#opening-late) has the whole table. The players here never open late, so it moves nothing else in this report.

## The laundromat

`DT_FrontTypes` asks $9,000 of clean money. A new player's clean money is the cash they can bank without questions, $1,200 a month of Cover (`DT_MoneyRules`). At that pace the $9,000 alone takes seven and a half months, and there's little spare cash to bank in the first few. With the old numbers hardly anybody got there in eleven months, and with the quicker start the Careful and Hustler players get there around day 300. $500 down is what somebody can have banked by the third month.

**Soap is tight at first.** Somebody who spends their last $500 on the shop can pay for a full soap order in their second week two times in three, and nine in ten by the fourth. They catch up either way, because small honest weeks still bring money in. With $1,500 down it's eight in ten in week two. Lorna could mention keeping $150 back.

**These days lean on a guess:** that a player still saving for a car or a bigger room banks at most a quarter of the week's sales.

**Once it's open it fits.** A laundromat leaves about $880 a week clean with three visits, though half of it goes to Lorna for about the first 17 weeks. That's a bit over a quarter of the Careful player's $3,200 week, inside the 20 to 30% the economy design aims at. It's a tenth of the Steady player's week, so later rungs need bigger fronts.

**Two things to fix in the money code when stage 3 is built.** Clean pay from a front goes into the bank and also raises Cover, so each clean dollar lets one more street dollar be banked without questions. And if the seller takes half, her half shouldn't count as the player's income.

## Who gets caught, and how

- **Careless** is arrested on day 20 and four or five times in all, and spends 143 days inside. The game does punish carelessness.
- **Steady, Hustler and Casual** are nearly always arrested in the end, first between day 41 and day 86, from selling to the undercover officer or from a stop on the road. They lose 3 to 18 days.
- **Careful and Grower**, who never sell to strangers who ask too much, are never arrested.
- **Searches hardly happen.** Careless is searched in 70% of playthroughs, the Hustler in 8%, Casual in 2%, and the Steady player and the Grower never, with 240 plants. A search warrant needs 50 points tied to one address, and power and smell never add up to that, however big the grow is: `PowerBillSpike` counts the same for a bill a little over normal as for one ten times over, and splitting plants between addresses splits the evidence.

**Lever:** make power and smell evidence grow with the size of the grow. A crude version (bigger `StrengthPerUnit` in `DT_CaseFeeds`, bigger `MaxStrength` in `DT_CaseEvidence`) got every Steady player searched and left them next to nothing, so the lever works and that setting is far too strong. Something near a third of it is my guess for a first try.

## Which systems matter

Each system switched off in turn: sales, and money kept after costs, over 16 playthroughs.

<!-- made by Tools/long-game.sh: off -->
| Switched off | Careful | Steady | Hustler | Grower | Careless | Casual |
| --- | --- | --- | --- | --- | --- | --- |
| Nothing: the tables as they stand | $135,445 / $92,832 | $288,913 / $167,157 | $448,722 / $133,676 | $261,283 / $88,192 | $9,501 / -$137 | $90,705 / $47,346 |
| Skills | $135,101 / $92,416 | $283,597 / $159,615 | $377,893 / $82,304 | $258,560 / $84,435 | $8,539 / -$856 | $87,817 / $46,017 |
| Referrals | $49,668 / $19,943 | $69,311 / $27,464 | $95,816 / $21,398 | $57,906 / $15,988 | $10,000 / -$538 | $52,151 / $24,600 |
| Strangers shopping around | $142,422 / $97,755 | $173,667 / $105,452 | $224,280 / $56,697 | $288,055 / $110,903 | $6,478 / -$4,252 | $112,550 / $53,780 |
| Rival crews | $135,305 / $92,699 | $290,847 / $180,530 | $452,179 / $130,611 | $261,283 / $88,192 | $9,501 / -$137 | $90,705 / $47,346 |
| The case file | $135,075 / $92,214 | $329,020 / $204,173 | $714,018 / $357,697 | $282,422 / $94,561 | $59,605 / $6,643 | $100,599 / $53,676 |
| Heat | $133,684 / $91,267 | $297,369 / $180,137 | $528,989 / $217,773 | $281,380 / $94,445 | $10,449 / $432 | $89,952 / $47,787 |
| Fronts | $132,968 / $90,377 | $302,469 / $183,600 | $590,743 / $272,034 | $275,418 / $91,852 | $9,709 / -$54 | $92,242 / $47,589 |
| Crew | $135,445 / $92,832 | $244,054 / $151,499 | $356,850 / $131,373 | $261,283 / $88,192 | $9,501 / -$137 | $90,705 / $47,346 |
| Off-map buyers | $135,445 / $92,832 | $279,581 / $160,987 | $445,381 / $127,282 | $109,189 / $38,322 | $9,501 / -$137 | $90,705 / $47,346 |
| Grades | $111,050 / $65,313 | $212,782 / $99,634 | $279,570 / $47,480 | $107,363 / $23,227 | $7,976 / -$938 | $80,399 / $32,887 |
| Honest day work | $273 / -$60 | $308 / -$60 | $308 / -$60 | $273 / -$60 | $325 / -$60 | $308 / -$60 |
<!-- end: off -->

- **Referrals and grades carry the economy.** Without referrals sales drop by two fifths to four fifths for everyone but Careless. Without grades they drop by a tenth to three fifths. Keep both.
- **Strangers shopping around feed the big players.** Without them the Steady and Hustler players sell about half to three fifths as much.
- **Skills hardly show in the money.** Without them nobody's sales fall by more than a sixth. Only Charm changes a price, and the rest give information or comfort. A player may ask what level 8 Horticulture got them.
- **A front costs the big players some of what they keep,** because cash goes into the bank instead of the next grow. The Hustler pays most, for the reason above. What they get is money they can spend in the open.
- **The police are the Hustler's biggest cost.** Without the case file they'd keep almost three times as much.
- **Rivals hardly show in the money,** about $13,000 for the Steady player and nothing clear for anyone else.
- **Off-map buyers matter to the Grower,** and a little to the Steady player.
- **Honest day work is what keeps the first month alive.** The debt to the Plumber, the rent and the next ounce all fall due before the first crop on day 27. The rules offer it from stage 2 on: `OddJob` in `DT_DefenseWork`, $70 a shift, two shifts a week for anybody with less than $260 (`DayWorkPerWeek` and `BrokeBelowUSD` in `DT_CustodyRules`).

**Lever for the first month:** a third shift a week, or the Plumber's due date after the first harvest.

## Every lever, for the Steady player

<!-- made by Tools/long-game.sh: levers -->
| Try | First $1,000 | On the road | Supplier | First front | Kept after costs | In the bank | Ever searched |
| --- | --- | --- | --- | --- | --- | --- | --- |
| The tables as they stand | 29 (23 h) | 56 (44 h) | 78 (62 h) | 65 (52 h) | $167,157 | $74,015 | 0% |
| The front for its whole price | 29 (23 h) | 56 (44 h) | 78 (62 h) | never | $183,600 | $7,848 | 0% |
| The front for $750 down | 29 (23 h) | 56 (44 h) | 78 (62 h) | 93 (74 h) | $169,826 | $70,258 | 0% |
| Cover of $2000 a month | 29 (23 h) | 56 (44 h) | 78 (62 h) | 65 (52 h) | $163,261 | $77,295 | 0% |
| A runner brings 30 orders a shift | 29 (23 h) | 56 (44 h) | 78 (62 h) | 65 (52 h) | $167,340 | $73,853 | 0% |
| Crew after 80 customers | 29 (23 h) | 56 (44 h) | 78 (62 h) | 65 (52 h) | $158,120 | $71,439 | 0% |
| Word travels twice as fast | 22 (17 h) | 46 (37 h) | 71 (57 h) | 65 (52 h) | $175,733 | $76,772 | 0% |
| The house for $1000 | 29 (23 h) | 56 (44 h) | 78 (62 h) | 76 (60 h) | $176,842 | $77,316 | 0% |
| Power bills and smell say more | 29 (23 h) | 61 (48 h) | 85 (68 h) | 86 (69 h) | $3,232 | $0 | 100% |
| Crew on $1 a shift | 29 (23 h) | 56 (44 h) | 78 (62 h) | 65 (52 h) | $65,824 | $49,514 | 0% |
| Prices 40% up | 96 (77 h) | never | never | never | -$3,149 | $0 | 0% |
| Off-map ceiling $5000 | 29 (23 h) | 56 (44 h) | 78 (62 h) | 65 (52 h) | $162,125 | $74,059 | 0% |
| Off-map ceiling $80000 | 29 (23 h) | 56 (44 h) | 78 (62 h) | 65 (52 h) | $170,157 | $74,047 | 0% |
| Prices 10% down | 29 (23 h) | 57 (46 h) | 82 (65 h) | 69 (55 h) | $133,973 | $64,828 | 0% |
| Prices 15% up | 42 (33 h) | 70 (56 h) | 124 (99 h) | 90 (72 h) | $94,228 | $52,340 | 0% |
| Plants take three times as long | 29 (23 h) | 56 (44 h) | 78 (62 h) | 65 (52 h) | $170,949 | $74,834 | 0% |
<!-- end: levers -->

- **$10 a gram is a good price.** 10% less and 15% more both leave less. 40% more ruins the player.
- **How much off-map buyers can take** hardly matters to this player.
- **A runner who brings 30 orders** makes little difference to this player. The Hustler would gain.

Try one yourself: add a line to `Tools/balance/long-game-tries.csv` and run `bash Tools/long-game.sh --only YourTry`. It works on a scratch copy.

## What I'd change next

In this order, one at a time, each with a new run:

1. Day work available from day 1. The rules for it are written for stage 2: two shifts a week for anybody with less than $260 (`DayWorkPerWeek` in `DT_CustodyRules`). That's $140 of the $160 rent, so a first month without sales would need more than this.
2. Power and smell evidence that grows with the grow.

None of these matter before stage 2.

## What was real and what was a stand-in

| Played by the game's own code and tables | By rules from a design page | Guesses |
| --- | --- | --- |
| Growing, strains, trimming and bagging | New customers shopping around, rivals and blocks ([rivals](../rivals.md)) | Minutes a plant, a visit or an address takes |
| Orders, prices, regulars and their memory | Court, jail and what an arrest keeps ([after the arrest](../after-the-arrest.md)) | How much people save before they wash, and that they keep half of a sale when they reckon what a runner is worth |
| Heat, neighbors, knocks | Rungs and unlocks ([progression](../progression.md)) | What off-map buyers pay and how much they take |
| The case file, warrants, traffic stops | How busy a laundromat gets, and its terms ([running a front](../fronts.md)) | How much cash each stash hides |
| Crew, skills, money washing | | |
| Renting, moving in, late bills and rooms for plants ([the town](../world/README.md#getting-a-place-and-keeping-it)) | | |

**The numbers on this page are from just before places had rules of their own.** Until then rent and rooms were stand-ins. A check of 80 playthroughs each, with the real rules, and with the stand-ins on the same day's code, left the steady player's car on day 48, moved the first hire from day 143 to 146 and Boss from day 211 to 207, and left the hustler's laundromat on day 58. No milestone of any of the six players moved by more than five days. The next full run fills these tables in again.

**Since then, day work has a limit and the bank has a cash machine.** The simulated players now work two days a week at most, and only with less than $260, as `DT_CustodyRules` says. In 80 playthroughs each, two shifts and three gave the same days to within a few for everybody who sells, so the first month isn't too hard. The careless player loses the room in 9 of 80 instead of 3, after three arrests or more. Players also take the rent out of the bank when a search has emptied the jar. Before, 7 in 80 steady players and 33 in 80 hustlers lost the room that way, with thousands in the bank.

Most guesses are rows in `Tools/balance/long-game.csv` marked *Stand-in*, and can be changed there. A few rules about how these players behave are in `Tools/balance/LongGame.cpp` itself: a day of honest work leaves 40% of the day, nobody buys a car before 8 customers and a full first tent, somebody is hired when they look likely to bring in a quarter more than their wage, a runner who brings in less than four fifths of it after three weeks is let go, nobody walks a delivery while they hear police are asking about them, people with more texts than evenings turn down the small bags, and a trip to the truck stop needs 112 g to spare.

**Left out:** the bike, cooked products, breeding your own strains, buying a house instead of the way out (`BuyHouse` switches it on), renting out property, friends playing together, and anything a player does for fun. The electricity bill is worked out by this tool, because the selling code can't charge by the unit yet.

**Checked:** every playthrough's money adds up to the cent, and the same seed gives the same answer twice. `bash Tools/long-game.sh --quick` checks both, and GitHub runs it.
