# The long game: eleven months of play

Six kinds of simulated player each play 330 in-game days, 40 times over, to find where the whole game's economy breaks. Made by `bash Tools/long-game.sh`. The tables in this page are filled in by that script, and the words around them are written by hand, from the tables as of 23 December 2026.

**The first report found a stall, and five numbers were changed to fix it.** The last of them, when crew can join, was the director's choice. A sixth change brought the Boss rung to its planned day. They're all in the whole game's own rows. The one-room demo, version one and the 14-day demo, plays exactly as it did, and version one has [its own sweep](week-one.md). The other findings end with a **lever**: which number to move, and what moving it did here. Those are still the director's call.

**What it can and can't tell you.** It counts dollars, days and arrests. It can't tell you what's fun, and a clever person will find things these players don't. Trust the size and direction of a result, not its last digits. [What was real and what was a stand-in](#what-was-real-and-what-was-a-stand-in) is at the bottom.

## The short version

1. **The start moves now.** The car comes around day 43 instead of day 69. The plan says 35.
2. **The laundromat is in reach.** It arrives between day 58 and day 65, 46 to 52 real hours, and the economy design hoped for 40 to 55. At its whole price and the old numbers hardly anybody ever bought it.
3. **A runner is worth hiring,** and the first one comes between day 110 and day 150, around the plan's day 130. Before, a crew cost the Steady player $30,000 over the eleven months. Now it brings $20,000. Players who stay small never have a crew. Growers and trimmers still aren't needed.
4. **Growing pays.** The Steady player, with 48 plants, keeps more than the Careful one with 12.
5. **Big grows are safe from searches.** Even 240 plants hardly ever bring a warrant. What gets people caught is selling to the undercover officer and traffic stops.
6. **Boss comes on time now,** between day 208 and day 228 against the plan's 220. It takes a block that's yours and $45,000 saved. It took only 40 customers before, and came around day 55.
7. **Without honest day work, everybody is evicted around day 18.** The rules offer it from stage 2 on, two shifts a week, and that's enough for everybody who sells.
8. **No runaway money.** Weekly sales level off for everybody, or fall.

## What changed, one number at a time

Each row adds one change to the row above it. Days are for the middle one of five players (everyone but Careless), and then the earliest and latest of the five.

<!-- made by Tools/long-game.sh: steps -->
| Change | First $1,000 | Car | Laundromat | Steady hires | Hustler hires | Steady keeps | Hustler keeps |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Before any change | day 31 (25 h), 31 to 35 | day 78 (62 h), 69 to 91 | day 149 (119 h), 128 to 191 | day 99 | day 115 | $64,777 | $70,020 |
| The ounce at $120 | day 25 (20 h), 22 to 27 | day 62 (50 h), 57 to 68 | day 118 (94 h), 100 to 142 | day 78 | day 73 | $133,511 | $71,374 |
| And the car at $600 | day 25 (20 h), 22 to 27 | day 43 (34 h), 43 to 51 | day 100 (80 h), 93 to 128 | day 96 | day 101 | $150,461 | $86,295 |
| And a runner brings 20 orders a shift | day 25 (20 h), 22 to 27 | day 43 (34 h), 43 to 51 | day 100 (80 h), 93 to 114 | day 96 | day 101 | $168,386 | $112,046 |
| And the laundromat for $500 down | day 25 (20 h), 22 to 27 | day 43 (34 h), 43 to 51 | day 58 (46 h), 58 to 65 | day 96 | day 102 | $159,466 | $90,574 |
| And crew from 100 customers: **the tables now** | day 25 (20 h), 22 to 27 | day 43 (34 h), 43 to 51 | day 58 (46 h), 58 to 65 | day 148 | day 112 | $173,536 | $93,816 |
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
- **Crew from 100 customers** is the director's choice. At 25 a player could hire around day 40, about 50 days before a runner earned their wage. The Steady player reaches 100 around day 135 and the Hustler around day 104. The Careful, Grower and Casual players never do, so they work alone.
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
| The door | day 14 (11 h) | 15 (12 h) | 14 (11 h) | 14 (11 h) | 15 (12 h) | 27 (21 h) | 14 (11 h) |
| On the road | day 35 (28 h) | 43 (34 h) | 51 (41 h) | 43 (34 h) | 43 (34 h) | 135 (108 h) | 49 (39 h) |
| Supplier | day 70 (56 h) | 57 (46 h) | 71 (57 h) | 71 (57 h) | 113 (90 h) | no | 169 (135 h) |
| Operator | day 130 (104 h) | no | 135 (108 h) | 104 (83 h) | no | no | no |
| Boss | day 220 (176 h) | no | 208 (166 h) | 228 (182 h) | no | no | no |
| The way out | day 300 (240 h) | 267 (214 h) | 292 (234 h) | no | no | no | no |
| First $1,000 earned | day 19 to 26 (15 to 21 h) | 27 (21 h) | 25 (20 h) | 22 (18 h) | 27 (21 h) | 43 (34 h) | 25 (20 h) |
<!-- end: rungs -->

**The first half fits the plan, or nearly.** The first $1,000 is in its band, On the road is a week or two behind, and Supplier is on time for the players who grow the business.

**Operator is on time for the players who grow,** and out of reach for those who stay small. It needs 100 customers for a runner.

**Boss is on time too.** It takes two things:

- **A block that's yours.** You make half its sales and somebody from your crew is posted there, as `Holding` in `DT_TurfLevels` says. The first report skipped this and counted anybody with 40 customers. By itself it would still come too soon, around day 148 for the Steady player and day 132 for the Hustler.
- **$45,000 saved,** cash and bank together. That's what `DT_Rungs` already planned for an Operator to save before moving up. You need to have it, not spend it.

Steady gets there in nearly every playthrough and the Hustler in more than four of five (69 in 80 over a longer run). The others never have a crew, so they never hold a block. The amount isn't touchy: anything from $35,000 to $60,000 keeps both players between about day 184 and day 232.

**The Steady Boss is a small one.** `DT_Rungs` plans $30,000 of sales a week for a new Boss. The Steady player sells about $9,000 by then, and the Hustler touches $30,000 only in their best weeks. That's a question for when blocks and factions are built.

## The first two months

The Steady player sells $780 in week 4 and $2,400 in week 10, where the old numbers gave $1,300. They still sit between $2,400 and $2,900 from week 8 to week 14, saving for the house and the second grow, and then climb to about $9,000 a week.

**Lever:** `ShopAroundPercentPerDay` in `DT_TurfRules` from 6 to 12 brings the Steady player's car from day 55 to day 49 and the first $1,000 from day 29 to day 22. It's the next number to try if the start still feels slow in play.

## Where everybody ends up

<!-- made by Tools/long-game.sh: ends -->
| Player | Sales | Kept after costs | Cash at the end | In the bank | Customers | Plants | Ever arrested | First arrest | Days inside |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Careful | $134,851 | $92,970 | $1,820 | $79,788 | 40 | 12 | 0% | not reached | 0 |
| Steady | $297,508 | $173,536 | $85,986 | $80,534 | 117 | 48 | 100% | day 59 | 5 |
| Hustler | $382,514 | $93,816 | $4,452 | $55,860 | 174 | 240 | 100% | day 44 | 15 |
| Grower | $279,371 | $101,743 | $82,269 | $3,276 | 30 | 240 | 0% | not reached | 0 |
| Careless | $9,277 | -$469 | $200 | $0 | 0 | 3 | 100% | day 20 | 137 |
| Casual | $93,765 | $49,286 | $1,137 | $18,178 | 26 | 6 | 100% | day 82 | 4 |
<!-- end: ends -->

*Kept after costs* is sales minus everything spent on the business. It leaves out clean money from a front.

Cash in hand at the end of each month:

<!-- made by Tools/long-game.sh: cash -->
| Player | Month 1 | 3 | 5 | 7 | 9 | 11 |
| --- | --- | --- | --- | --- | --- | --- |
| Careful | $398 | $1,858 | $4,216 | $2,038 | $1,709 | $1,696 |
| Steady | $412 | $1,040 | $1,882 | $28,006 | $53,558 | $78,572 |
| Hustler | $438 | $1,038 | $2,272 | $4,501 | $33,180 | $7,478 |
| Grower | $405 | $1,854 | $972 | $1,954 | $11,681 | $64,696 |
| Careless | $166 | $166 | $385 | $231 | $220 | $239 |
| Casual | $417 | $1,238 | $2,391 | $4,258 | $5,103 | $1,356 |
<!-- end: cash -->

Low cash in the Careful and Casual rows isn't trouble: their money is in the bank, washed.

**The Hustler does worse than the Steady player.** They sell a third as much again and keep less, mostly because of their own habits: they bank half as much again as they can explain, and push the shop's books past what's safe. The same player with honest books keeps $201,000 instead of $118,000 (80 and 160 games). The $94,000 in the table is partly bad luck: a Hustler's year depends on when they're caught, so 40 games move it by $25,000 either way. That's the game working: greed at the till is what the auditor is for.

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

1. **A pay cut hurts at once.** Cutting the whole wage costs 40 loyalty (`PayCut` in `DT_CrewLoyalty`) and a smaller cut costs its share. Any cut costs at least the 8 a raise earns, so cutting a wage and putting it back gains nothing. Since 23 December 2026 a cut that leaves someone paid under what they're worth costs another 8 at once, because the other order still worked: [a raise given and taken back](../bug-hunt/bugs/raise-given-and-taken-back.md) beat no raise at all. The table below was measured before that, so its rows that pay less than people ask are a little kinder than the rules now are.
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

- **Careless** is arrested on day 20 and four or five times in all, and spends 137 days inside. One in eight loses the room. The game does punish carelessness.
- **Steady, Hustler and Casual** are nearly always arrested in the end, first between day 44 and day 82, from selling to the undercover officer or from a stop on the road. They lose 3 to 15 days.
- **Careful and Grower**, who never sell to strangers who ask too much, are never arrested.
- **Searches hardly happen.** Careless is searched in 75% of playthroughs, the Hustler in 8%, Casual in 2%, and the Steady player and the Grower never, with 240 plants. A search warrant needs 50 points tied to one address, and power and smell never add up to that, however big the grow is: `PowerBillSpike` counts the same for a bill a little over normal as for one ten times over, and splitting plants between addresses splits the evidence.

**Lever:** make power and smell evidence grow with the size of the grow. A crude version (bigger `StrengthPerUnit` in `DT_CaseFeeds`, bigger `MaxStrength` in `DT_CaseEvidence`) got every Steady player searched and left them next to nothing, so the lever works and that setting is far too strong. Something near a third of it is my guess for a first try.

## Which systems matter

Each system switched off in turn: sales, and money kept after costs, over 16 playthroughs.

<!-- made by Tools/long-game.sh: off -->
| Switched off | Careful | Steady | Hustler | Grower | Careless | Casual |
| --- | --- | --- | --- | --- | --- | --- |
| Nothing: the tables as they stand | $134,428 / $92,566 | $298,329 / $175,521 | $388,313 / $92,157 | $276,659 / $99,177 | $9,154 / -$694 | $91,452 / $48,011 |
| Skills | $134,968 / $92,356 | $290,209 / $170,345 | $444,405 / $131,897 | $265,754 / $90,885 | $8,063 / -$873 | $86,409 / $46,628 |
| Referrals | $53,964 / $23,890 | $68,108 / $27,896 | $99,265 / $23,431 | $57,371 / $16,979 | $11,774 / $731 | $53,337 / $26,375 |
| Strangers shopping around | $138,726 / $96,739 | $177,077 / $110,918 | $223,767 / $61,177 | $288,230 / $115,975 | $5,905 / -$1,594 | $113,974 / $55,461 |
| Rival crews | $134,705 / $92,842 | $299,867 / $191,603 | $420,030 / $120,705 | $276,589 / $99,077 | $9,154 / -$694 | $90,956 / $47,639 |
| The case file | $134,193 / $92,152 | $332,180 / $212,100 | $721,071 / $363,942 | $278,397 / $97,336 | $61,942 / $8,575 | $99,267 / $54,122 |
| Heat | $132,475 / $90,753 | $304,194 / $186,593 | $559,988 / $231,188 | $280,902 / $99,449 | $9,783 / $406 | $89,405 / $48,279 |
| Fronts | $133,070 / $91,270 | $303,557 / $184,580 | $582,946 / $264,545 | $300,847 / $110,590 | $9,259 / -$721 | $92,221 / $48,689 |
| Crew | $134,428 / $92,566 | $251,967 / $161,738 | $312,623 / $99,553 | $276,659 / $99,177 | $9,154 / -$694 | $91,452 / $48,011 |
| Off-map buyers | $134,428 / $92,566 | $287,066 / $166,459 | $401,012 / $104,665 | $109,579 / $39,995 | $9,154 / -$694 | $91,452 / $48,011 |
| Grades | $109,471 / $64,805 | $218,692 / $103,738 | $247,780 / $49,061 | $112,556 / $25,298 | $8,169 / -$725 | $82,568 / $34,407 |
| Honest day work | $273 / -$60 | $308 / -$60 | $308 / -$60 | $273 / -$60 | $325 / -$60 | $308 / -$60 |
<!-- end: off -->

- **Referrals and grades carry the economy.** Without referrals sales drop by two fifths to four fifths for everyone but Careless. Without grades they drop by a tenth to three fifths. Keep both.
- **Strangers shopping around feed the big players.** Without them the Steady and Hustler players sell about three fifths as much.
- **Skills hardly show in the money.** Without them nobody's sales fall by more than an eighth. Only Charm changes a price, and the rest give information or comfort. A player may ask what level 8 Horticulture got them.
- **A front costs the big players some of what they keep,** because cash goes into the bank instead of the next grow. The Hustler pays most, for the reason above. What they get is money they can spend in the open.
- **The police are the Hustler's biggest cost.** Without the case file they'd keep around three times as much.
- **Rivals hardly show in the money,** about $16,000 for the Steady player and nothing clear for anyone else.
- **Off-map buyers matter to the Grower,** and a little to the Steady player.
- **Honest day work is what keeps the first month alive.** The debt to the Plumber, the rent and the next ounce all fall due before the first crop on day 27. The rules offer it from stage 2 on: `OddJob` in `DT_DefenseWork`, $70 a shift, two shifts a week for anybody with less than $260 (`DayWorkPerWeek` and `BrokeBelowUSD` in `DT_CustodyRules`).

**Lever for the first month:** a third shift a week, or the Plumber's due date after the first harvest.

## Every lever, for the Steady player

<!-- made by Tools/long-game.sh: levers -->
| Try | First $1,000 | On the road | Supplier | First front | Kept after costs | In the bank | Ever searched |
| --- | --- | --- | --- | --- | --- | --- | --- |
| The tables as they stand | 29 (23 h) | 55 (44 h) | 78 (62 h) | 65 (52 h) | $175,521 | $81,234 | 0% |
| The front for its whole price | 29 (23 h) | 55 (44 h) | 78 (62 h) | never | $184,580 | $8,135 | 0% |
| The front for $750 down | 29 (23 h) | 55 (44 h) | 78 (62 h) | 90 (72 h) | $180,825 | $77,386 | 0% |
| Cover of $2000 a month | 29 (23 h) | 55 (44 h) | 78 (62 h) | 65 (52 h) | $160,975 | $85,032 | 0% |
| A runner brings 30 orders a shift | 29 (23 h) | 55 (44 h) | 78 (62 h) | 65 (52 h) | $181,247 | $81,670 | 0% |
| Crew after 80 customers | 29 (23 h) | 55 (44 h) | 78 (62 h) | 65 (52 h) | $162,971 | $72,760 | 0% |
| Word travels twice as fast | 22 (17 h) | 49 (39 h) | 71 (57 h) | 65 (52 h) | $178,101 | $76,456 | 0% |
| The house for $1000 | 29 (23 h) | 55 (44 h) | 78 (62 h) | 72 (58 h) | $176,716 | $80,924 | 0% |
| Power bills and smell say more | 29 (23 h) | 63 (50 h) | 85 (68 h) | 86 (69 h) | $7,447 | $2,448 | 100% |
| Crew on $1 a shift | 29 (23 h) | 55 (44 h) | 78 (62 h) | 65 (52 h) | $68,905 | $48,990 | 0% |
| Prices 40% up | 95 (76 h) | never | never | never | -$2,968 | $0 | 0% |
| Off-map ceiling $5000 | 29 (23 h) | 55 (44 h) | 78 (62 h) | 65 (52 h) | $170,358 | $80,347 | 0% |
| Off-map ceiling $80000 | 29 (23 h) | 55 (44 h) | 78 (62 h) | 65 (52 h) | $180,444 | $83,270 | 0% |
| Prices 10% down | 32 (25 h) | 56 (45 h) | 85 (68 h) | 76 (60 h) | $142,893 | $67,212 | 0% |
| Prices 15% up | 46 (36 h) | 75 (60 h) | 120 (96 h) | 86 (69 h) | $102,762 | $58,310 | 12% |
| Plants take three times as long | 29 (23 h) | 55 (44 h) | 78 (62 h) | 65 (52 h) | $175,753 | $82,604 | 0% |
<!-- end: levers -->

- **$10 a gram is a good price.** 10% less and 15% more both leave less. 40% more ruins the player.
- **How much off-map buyers can take** hardly matters to this player.
- **A runner who brings 30 orders** makes little difference to this player. The Hustler would gain.

Try one yourself: add a line to `Tools/balance/long-game-tries.csv` and run `bash Tools/long-game.sh --only YourTry`. It works on a scratch copy.

## What I'd change next

In this order, one at a time, each with a new run:

1. Day work in the game from day 1. Its rules are written for stage 2, and these players use them: two shifts a week for anybody with less than $260. That's $140 of the $160 rent, so somebody who sells nothing still loses the room.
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

**What changed since the first tables.** Rent, moving in and rooms were stand-ins, and now they're the real rules for [places](../world/README.md#getting-a-place-and-keeping-it). Day work has its real limit: two shifts a week, and only with less than $260, as `DT_CustodyRules` says. And players take the rent out of the bank when a search has emptied the jar. None of it moved the car, the laundromat, the first hire or Boss by more than about a week.

- **Two shifts or three?** In 80 playthroughs each, both gave the same days to within a few for everybody who sells, so the first month isn't too hard. The careless player loses the room in 9 of 80 instead of 3, after three arrests or more.
- **Why the cash machine?** Without it, 7 in 80 Steady players and 33 in 80 Hustlers lost the room after an arrest, over $160, with thousands in the bank. With it, that's 0 and 2.

The tables under [Who is worth hiring](#who-is-worth-hiring) and [Two loopholes, closed](#two-loopholes-closed) and the days in the text for prices that aren't in a table are from 22 December, before these three changes.

Most guesses are rows in `Tools/balance/long-game.csv` marked *Stand-in*, and can be changed there. A few rules about how these players behave are in `Tools/balance/LongGame.cpp` itself: a day of honest work leaves 40% of the day, nobody buys a car before 8 customers and a full first tent, somebody is hired when they look likely to bring in a quarter more than their wage, a runner who brings in less than four fifths of it after three weeks is let go, nobody walks a delivery while they hear police are asking about them, people with more texts than evenings turn down the small bags, and a trip to the truck stop needs 112 g to spare.

**Left out:** the bike, cooked products, breeding your own strains, buying a house instead of the way out (`BuyHouse` switches it on), renting out property, friends playing together, and anything a player does for fun. The electricity bill is worked out by this tool, because the selling code can't charge by the unit yet.

**Checked:** every playthrough's money adds up to the cent, and the same seed gives the same answer twice. `bash Tools/long-game.sh --quick` checks both, and GitHub runs it.
