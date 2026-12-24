# The long game: eleven months of play

Six kinds of simulated player each play 330 in-game days, 40 times over, to find where the whole game's economy breaks. Made by `bash Tools/long-game.sh`. The tables in this page are filled in by that script, and the words around them are written by hand, from the tables as of 23 December 2026.

**The first report found a stall, and five numbers were changed to fix it.** The last of them, when crew can join, was the director's choice. A sixth change brought the Boss rung to about its planned day. They're all in the whole game's own rows. The one-room demo, version one and the 14-day demo, plays exactly as it did, and version one has [its own sweep](week-one.md). The other findings end with a **lever**: which number to move, and what moving it did here. Those are still the director's call.

**Played again on 23 December 2026, after police numbers and the arrest rule changed today.** In stage 2 a detective now waits 8 days instead of 3 after a judge says no, evidence stays fresh for a search for 8 days instead of 7, and whispers that police are asking about you come more often. And nobody is arrested when there's nothing to charge them with. The Steady player and the Hustler are now first arrested two to four weeks later than before today, and keep more. The tables and the words around them are from after both changes. The exceptions are [two loopholes, closed](#two-loopholes-closed) and the soap odds under [the laundromat](#the-laundromat), which are from earlier runs.

**What it can and can't tell you.** It counts dollars, days and arrests. It can't tell you what's fun, and a clever person will find things these players don't. Trust the size and direction of a result, not its last digits. [What was real and what was a stand-in](#what-was-real-and-what-was-a-stand-in) is at the bottom.

## The short version

1. **The start moves now.** The car comes around day 48 instead of day 88. The plan says 35.
2. **The laundromat is in reach.** It arrives between day 58 and day 72, 46 to 58 real hours, around day 65 for the middle player, and the economy design hoped for 40 to 55. The police are what hold the Steady player back: without the case file they'd have it on day 58, not 72. At its whole price and the old numbers hardly anybody ever bought it.
3. **No crew pays for itself yet.** The first hire comes around day 121 for the Hustler and day 158 for the Steady player (the plan says 130), and over the eleven months the crew costs them about $14,000 and $19,000 against working alone. With the old numbers it cost the Steady player $65,000. Players who stay small never have a crew, and nobody hires a grower.
4. **Growing pays.** The Steady player, with 48 plants, keeps more than the Careful one with 12.
5. **Selling brings the search, growing doesn't.** About a third of the Hustlers and a fifth of the Steady and Casual players have their room searched. The Grower, with 240 plants and few customers, is never searched. Today's changes give the big sellers money back: the Hustler keeps $85,000 instead of $43,000 and ends with 240 plants instead of 4, and the Steady player keeps $136,000 instead of $124,000.
6. **Boss is about on time,** between day 218 and day 235 against the plan's 220. It takes a block that's yours and $45,000 saved. It took only 40 customers before, which the Hustler has by about day 56.
7. **Without honest day work, most are evicted around day 18:** 27 to 35 playthroughs in 40 for the five players other than Careless, and all 40 for Careless, about a week later. The rules offer it from stage 2 on, two shifts a week, and with that the five lose the room only after an arrest, if at all.
8. **No runaway money.** Weekly sales level off for everybody, or fall.

## What changed, one number at a time

Each row adds one change to the row above it. Days are for the middle one of five players (everyone but Careless), and then the earliest and latest of the five.

<!-- made by Tools/long-game.sh: steps -->
| Change | First $1,000 | Car | Laundromat | Steady hires | Hustler hires | Steady keeps | Hustler keeps |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Before any change | day 31 (25 h), 31 to 36 | day 88 (70 h), 71 to 97 | day 156 (125 h), 135 to 198 | day 105 | day 80 | $62,512 | $48,183 |
| The ounce at $120 | day 27 (22 h), 23 to 27 | day 67 (54 h), 57 to 76 | day 121 (97 h), 104 to 156 | day 102 | day 66 | $104,847 | $52,777 |
| And the car at $600 | day 27 (22 h), 23 to 27 | day 48 (38 h), 43 to 57 | day 107 (86 h), 93 to 121 | day 103 | day 95 | $117,205 | $56,800 |
| And a runner brings 20 orders a shift | day 27 (22 h), 23 to 27 | day 48 (38 h), 43 to 57 | day 107 (86 h), 93 to 128 | day 103 | day 95 | $131,618 | $80,816 |
| And the laundromat for $500 down | day 27 (22 h), 23 to 27 | day 48 (38 h), 43 to 57 | day 65 (52 h), 58 to 72 | day 102 | day 96 | $126,929 | $77,021 |
| And crew from 100 customers: **the tables now** | day 27 (22 h), 23 to 27 | day 48 (38 h), 43 to 57 | day 65 (52 h), 58 to 72 | day 161 | day 121 | $136,073 | $85,330 |
<!-- end: steps -->

The hiring days in this table come from 40 games. [The short version](#the-short-version)'s come from 100, so the Steady player's first hire is day 161 here and day 158 there.

| Number | Before | Now | Where |
| --- | --- | --- | --- |
| The Plumber's ounce | $170 | $120 | `ContactOuncePriceUSD`, in the new `FullGame` row of `DT_GameRules` |
| The first car | $1,500 | $600 | `Car_Private` in `DT_Unlocks` |
| Orders a runner brings in a shift | 10 | 20 | `Runner` in `DT_CrewRoles` |
| What Lorna wants first for the laundromat | $1,500 | $500 | `DownPaymentUSD` in `DT_FrontRules` |
| Customers before anybody joins your crew | 25 | 100 | `Runner_Hire` in `DT_Unlocks`, and the trimmer and lookout rows |
| What makes you a Boss | 40 customers | $45,000 saved, and a block that's yours | `Block_Hold` in `DT_Unlocks` |

- **The ounce** did the most. At $170, with each one in the same week 10% dearer, there was hardly anything left in the fifth. It can't go below $112: the Plumber buys back at $4 a gram, so a cheaper ounce could be sold straight back at a profit.
- **The car** at $600 is a rough one from a private seller. At $800 the middle player has it on day 53.
- **The runner's** wage stays at $120 a shift.
- **The laundromat** keeps its $9,000 price, its income, and half of each week to Lorna until she's paid. Only the first payment is smaller, so she's paid about two weeks later, after 17 weeks instead of 15. The [front design](../fronts.md) agrees. For the middle player, $750 down brings it about two weeks later than $500 does, and $1,000 about three.
- **Crew from 100 customers** is the director's choice. At 25 the Hustler could hire around day 42 and the Steady player around day 63. The Steady player reaches 100 around day 161 and the Hustler around day 112. The Careful, Grower and Casual players never do, so they work alone.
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
| The door | day 14 (11 h) | 15 (12 h) | 14 (11 h) | 14 (11 h) | 15 (12 h) | 32 (26 h) | 14 (11 h) |
| On the road | day 35 (28 h) | 43 (34 h) | 57 (46 h) | 48 (38 h) | 43 (34 h) | 170 (136 h) | 57 (46 h) |
| Supplier | day 70 (56 h) | 61 (48 h) | 85 (68 h) | 71 (57 h) | 113 (90 h) | no | 176 (141 h) |
| Operator | day 130 (104 h) | no | 158 (126 h) | 108 (86 h) | no | no | no |
| Boss | day 220 (176 h) | no | 218 (174 h) | 235 (188 h) | no | no | no |
| The way out | day 300 (240 h) | 268 (214 h) | no | no | no | no | no |
| First $1,000 earned | day 19 to 26 (15 to 21 h) | 27 (21 h) | 27 (22 h) | 23 (18 h) | 27 (21 h) | 41 (33 h) | 27 (22 h) |
<!-- end: rungs -->

**The first half is close to the plan.** The first $1,000 comes on day 27 for most, a day past its band, and on day 23 for the Hustler. On the road is one to three weeks behind. Supplier is on time for the Hustler and two weeks late for the Steady player.

**Operator is early for the Hustler and late for the Steady player,** on day 108 and day 158 against the plan's 130, and out of reach for those who stay small. It needs 100 customers for a runner.

**Boss is about on time,** day 218 for the Steady player and day 235 for the Hustler. It takes two things:

- **A block that's yours.** You make half its sales and somebody from your crew is posted there, as `Holding` in `DT_TurfLevels` says. The first report skipped this and counted anybody with 40 customers. By itself it would still come too soon, around day 165 for the Steady player and day 131 for the Hustler.
- **$45,000 saved,** cash and bank together. That's what `DT_Rungs` already planned for an Operator to save before moving up. You need to have it, not spend it.

The Steady player gets there in 38 playthroughs of 40 and the Hustler in 35. The others never have a crew, so they never hold a block. The amount isn't touchy: anything from $35,000 to $60,000 keeps both players between about day 195 and day 241.

**The Steady Boss is a small one.** `DT_Rungs` plans $30,000 of sales a week for a new Boss. The Steady player sells about $9,000 by then, and the Hustler touches $30,000 only in their best weeks. That's a question for when blocks and factions are built.

## The first two months

The Steady player sells $700 in week 4 and $2,200 in week 10, where the old numbers gave $950. They stay between $2,200 and $2,700 from week 9 to week 15, saving for the house and the second grow, and then climb to about $9,000 a week.

**Lever:** `ShopAroundPercentPerDay` in `DT_TurfRules` from 6 to 12 puts the Steady player On the road on day 55 instead of day 58, with the first $1,000 on day 23 instead of day 30. It's the next number to try if the start still feels slow in play.

## Where everybody ends up

<!-- made by Tools/long-game.sh: ends -->
| Player | Sales | Kept after costs | Cash at the end | In the bank | Customers | Plants | Ever arrested | First arrest | Days inside |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Careful | $132,489 | $90,709 | $1,783 | $77,784 | 40 | 12 | 0% | not reached | 0 |
| Steady | $263,437 | $136,073 | $60,766 | $59,407 | 116 | 48 | 100% | day 65 | 11 |
| Hustler | $380,457 | $85,330 | $5,466 | $44,154 | 149 | 240 | 100% | day 44 | 24 |
| Grower | $285,220 | $103,278 | $87,170 | $3,222 | 31 | 240 | 0% | not reached | 0 |
| Careless | $8,510 | -$317 | $301 | $0 | 0 | 3 | 100% | day 18 | 127 |
| Casual | $89,034 | $47,994 | $1,205 | $17,405 | 27 | 6 | 100% | day 74 | 3 |
<!-- end: ends -->

*Kept after costs* is sales minus everything spent on the business. It leaves out clean money from a front.

Cash in hand at the end of each month:

<!-- made by Tools/long-game.sh: cash -->
| Player | Month 1 | 3 | 5 | 7 | 9 | 11 |
| --- | --- | --- | --- | --- | --- | --- |
| Careful | $398 | $1,825 | $3,720 | $1,928 | $1,752 | $1,588 |
| Steady | $411 | $770 | $802 | $23,135 | $49,146 | $61,074 |
| Hustler | $410 | $1,064 | $1,918 | $4,732 | $39,661 | $3,085 |
| Grower | $405 | $1,924 | $902 | $1,968 | $13,838 | $69,910 |
| Careless | $148 | $152 | $288 | $256 | $344 | $225 |
| Casual | $406 | $1,225 | $1,605 | $3,779 | $5,346 | $1,490 |
<!-- end: cash -->

Low cash in the Careful and Casual rows isn't trouble: their money is in the bank, washed.

**The Hustler does worse than the Steady player.** They sell over two fifths as much again and keep less, mostly because of their own habits: they bank half as much again as they can explain, and push the shop's books past what's safe. The same player with honest books keeps $187,000 instead of $80,000 (160 games each). The $85,000 in the table is on the lucky side: a Hustler's year depends on when they're caught, and four batches of 40 games gave from $74,000 to $85,000. That's the game working: greed at the till is what the auditor is for.

## Who is worth hiring

Money kept over eleven months, 100 games each:

| Who they hire | Steady | Hustler | Grower |
| --- | --- | --- | --- |
| Nobody | $161,000 | $93,000 | $99,000 |
| Runners only | $143,000 | $82,000 | never hires |
| Trimmers only | never needs one | $86,000 | never hires |
| Growers only | never needs one | never needs one | never hires |
| Whoever looks worth it | $141,000 | $79,000 | never hires |
| *Whoever looks worth it, with the old numbers* | *$59,000, against $125,000 alone* | *$45,000, against $84,000 alone* | *$75,000, against $80,000 alone* |

- **No crew pays for itself.** Hiring whoever looks worth it leaves the Steady player about $19,000 and the Hustler about $14,000 behind working alone. With runners only they are $18,000 and $11,000 behind.
- **A runner sells more, but not enough.** With runners only, the Steady player sells about $19,000 more and pays $23,000 in wages. The Hustler sells $26,000 more and pays $42,000.
- **Trimmers don't pay either.** A Hustler who hires only trimmers keeps about $7,000 less than alone.
- **Nobody hires a grower** in any game in the table, with the old numbers or the new. A new one asks $1,120 a week to tend 12 plants a shift, which saves the player 3 hours a week.
- **This leans on a guess:** that looking after one plant takes 3 in-game minutes a day. At 9 or 20 minutes the Steady player's crew still doesn't pay ($20,000 and $23,000 behind). The Hustler's gap can't be told apart from nothing at 9 minutes, and is $6,000 at 20. At 20 minutes the Steady, Hustler and Grower players keep 60% to 91% less, while the Careful and Casual players lose 5% at most.

**Lever:** the Runner's `WorkPerShift` (orders a shift) and `WagePerShiftUSD` in `DT_CrewRoles`. Neither is enough by itself: with 30 orders instead of 20, or a wage of $80 instead of $120, both players still keep $12,000 to $20,000 less with a crew than alone. I haven't tried the two together.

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

- **Careless** is arrested on day 18 and about four times in all, and spends 127 days inside. One in five loses the room. The game does punish carelessness.
- **Steady, Hustler and Casual** are always arrested in the end, later than before today: first on day 65, day 44 and day 74, where it was day 41, day 31 and day 45. It's most often from selling to the undercover officer, and sometimes from a stop on the road. The Casual player is arrested once and loses 3 days. The Steady player is arrested two or three times and loses 11 days instead of 15, the Hustler three or four times and loses 24 instead of 33.
- **Careful and Grower**, who never sell to strangers who ask too much, are never arrested.
- **Searches follow sales, not plants.** Careless is searched in 90% of playthroughs, the Hustler in 35%, the Steady player in 22% and Casual in 20%. Before today those were 72%, 22%, 32% and 38%. The Careful player and the Grower are never searched, the Grower with 240 plants. A search warrant needs 50 points tied to one address, and power and smell never add up to that, however big the grow is: `PowerBillSpike` counts the same for a bill a little over normal as for one ten times over, and splitting plants between addresses splits the evidence.

**Lever:** make power and smell evidence grow with the size of the grow. A crude version (bigger `StrengthPerUnit` in `DT_CaseFeeds`, bigger `MaxStrength` in `DT_CaseEvidence`) got every Steady player searched and cut what they keep from $143,000 to $19,000, so the lever works and that setting is far too strong. Something near a third of it is my guess for a first try.

## Which systems matter

Each system switched off in turn: sales, and money kept after costs, over 16 playthroughs.

<!-- made by Tools/long-game.sh: off -->
| Switched off | Careful | Steady | Hustler | Grower | Careless | Casual |
| --- | --- | --- | --- | --- | --- | --- |
| Nothing: the tables as they stand | $132,922 / $91,124 | $272,483 / $143,096 | $363,849 / $81,325 | $277,070 / $99,894 | $8,409 / -$630 | $88,249 / $46,962 |
| Skills | $134,228 / $92,118 | $265,721 / $137,873 | $387,219 / $90,115 | $261,070 / $88,758 | $8,147 / -$785 | $84,827 / $45,131 |
| Referrals | $55,617 / $25,031 | $101,848 / $55,656 | $97,329 / $21,606 | $68,545 / $19,923 | $10,656 / $270 | $56,355 / $27,969 |
| Strangers shopping around | $132,905 / $91,166 | $169,949 / $106,589 | $236,675 / $74,916 | $285,909 / $114,438 | $6,038 / -$1,661 | $103,788 / $50,997 |
| Rival crews | $132,812 / $90,993 | $270,859 / $153,997 | $351,801 / $78,224 | $277,071 / $99,919 | $8,409 / -$630 | $88,249 / $46,962 |
| The case file | $134,930 / $92,728 | $331,980 / $210,563 | $726,787 / $373,641 | $262,220 / $89,733 | $60,410 / $10,722 | $96,972 / $53,047 |
| Heat | $132,657 / $91,454 | $300,859 / $187,467 | $611,367 / $288,863 | $290,793 / $106,208 | $11,690 / $1,237 | $87,702 / $47,100 |
| Fronts | $132,099 / $90,236 | $300,152 / $183,003 | $546,405 / $241,510 | $305,494 / $114,320 | $8,409 / -$625 | $88,504 / $46,983 |
| Crew | $132,922 / $91,124 | $249,418 / $162,802 | $298,584 / $86,291 | $277,070 / $99,894 | $8,409 / -$630 | $88,249 / $46,962 |
| Off-map buyers | $132,922 / $91,124 | $270,523 / $145,582 | $353,419 / $70,673 | $109,024 / $39,356 | $8,409 / -$630 | $88,249 / $46,962 |
| Grades | $110,789 / $65,876 | $197,608 / $78,000 | $269,478 / $45,431 | $112,581 / $25,336 | $8,430 / -$659 | $80,552 / $33,973 |
| Honest day work | $273 / -$60 | $308 / -$60 | $308 / -$60 | $273 / -$60 | $616 / -$60 | $308 / -$60 |
<!-- end: off -->

- **Referrals and grades carry the economy.** Without referrals sales drop by a third to three quarters for everyone but Careless. Without grades they drop by a tenth to three fifths. Keep both.
- **Strangers shopping around feed the big players.** Without them the Steady and Hustler players sell a little under two thirds as much.
- **Skills hardly show in the money.** Without them nobody's sales fall by more than an eighth. Only Charm changes a price, and the rest give information or comfort. A player may ask what level 8 Horticulture got them.
- **A front costs the big players some of what they keep,** because cash goes into the bank instead of the next grow. The Hustler pays most, for the reason above. What they get is money they can spend in the open.
- **The police are the Hustler's biggest cost.** Without the case file they'd keep about four and a half times as much.
- **Rivals hardly show in the money,** about $11,000 for the Steady player and nothing clear for anyone else.
- **Off-map buyers matter to the Grower,** and a little to the Hustler.
- **Honest day work is what keeps the first month alive.** The debt to the Plumber, the rent and the next ounce all fall due before the first crop on day 27. The rules offer it from stage 2 on: `OddJob` in `DT_DefenseWork`, $70 a shift, two shifts a week for anybody with less than $260 (`DayWorkPerWeek` and `BrokeBelowUSD` in `DT_CustodyRules`).

**Lever for the first month:** a third shift a week, or the Plumber's due date after the first harvest.

## Every lever, for the Steady player

<!-- made by Tools/long-game.sh: levers -->
| Try | First $1,000 | On the road | Supplier | First front | Kept after costs | In the bank | Ever searched |
| --- | --- | --- | --- | --- | --- | --- | --- |
| The tables as they stand | 30 (24 h) | 58 (46 h) | 85 (68 h) | 72 (58 h) | $143,096 | $58,728 | 31% |
| The front for its whole price | 30 (24 h) | 58 (46 h) | 85 (68 h) | never | $183,005 | $8,006 | 31% |
| The front for $750 down | 30 (24 h) | 58 (46 h) | 85 (68 h) | 97 (77 h) | $149,037 | $58,282 | 31% |
| Cover of $2000 a month | 30 (24 h) | 58 (46 h) | 85 (68 h) | 72 (58 h) | $139,602 | $61,444 | 31% |
| A runner brings 30 orders a shift | 30 (24 h) | 58 (46 h) | 85 (68 h) | 72 (58 h) | $146,061 | $57,554 | 31% |
| Crew after 80 customers | 30 (24 h) | 58 (46 h) | 85 (68 h) | 72 (58 h) | $137,678 | $53,154 | 31% |
| Word travels twice as fast | 23 (18 h) | 55 (44 h) | 78 (62 h) | 72 (58 h) | $143,615 | $58,742 | 19% |
| The house for $1000 | 30 (24 h) | 58 (46 h) | 85 (68 h) | 86 (69 h) | $140,155 | $56,766 | 31% |
| Power bills and smell say more | 30 (24 h) | 68 (54 h) | 92 (74 h) | 97 (77 h) | $19,339 | $3,662 | 100% |
| Crew on $1 a shift | 30 (24 h) | 58 (46 h) | 85 (68 h) | 72 (58 h) | $50,647 | $35,541 | 31% |
| Prices 40% up | 98 (78 h) | never | never | never | -$2,861 | $0 | 19% |
| Off-map ceiling $5000 | 30 (24 h) | 58 (46 h) | 85 (68 h) | 72 (58 h) | $137,000 | $58,728 | 31% |
| Off-map ceiling $80000 | 30 (24 h) | 58 (46 h) | 85 (68 h) | 72 (58 h) | $143,279 | $56,933 | 31% |
| Prices 10% down | 31 (25 h) | 58 (46 h) | 85 (68 h) | 86 (69 h) | $118,240 | $52,896 | 19% |
| Prices 15% up | 44 (35 h) | 91 (73 h) | 141 (113 h) | 111 (88 h) | $85,137 | $42,398 | 44% |
| Plants take three times as long | 30 (24 h) | 58 (46 h) | 85 (68 h) | 72 (58 h) | $146,928 | $58,716 | 31% |
<!-- end: levers -->

- **$10 a gram is a good price.** 10% less and 15% more both leave less. 40% more ruins the player.
- **How much off-map buyers can take** hardly matters to this player.
- **A runner who brings 30 orders** makes little difference to this player. In 100 games the Hustler gains about $1,800, too little to tell apart from luck.

Try one yourself: add a line to `Tools/balance/long-game-tries.csv` and run `bash Tools/long-game.sh --only YourTry`. It works on a scratch copy.

## What I'd change next

In this order, one at a time, each with a new run:

1. Day work in the game from day 1. Its rules are written for stage 2, and these players use them: two shifts a week for anybody with less than $260. That's $140 of the $160 rent, so somebody who sells nothing still loses the room.
2. Power and smell evidence that grows with the grow.
3. Leave the police against sellers alone until today's changes have been played. They raise what the Hustler keeps from $43,000 to $85,000 and what the Steady player keeps from $124,000 to $136,000, and the middle player has the laundromat on day 65, 52 real hours in, inside the 40 to 55 hoped for. If sellers still have it too hard, the levers are how often a new customer turns out to be the undercover officer, and `ProbableCauseAt` in `DT_CaseRules`. I haven't tried either.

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

- **Two shifts or three?** In 80 playthroughs each, both gave the same days to within a few for everybody who sells, so the first month isn't too hard. With two shifts the careless player loses the room in 16 of 80, always after an arrest, and with three in none.
- **Why the cash machine?** Without it, 4 in 80 Steady players and 43 in 80 Hustlers lose the room after an arrest, most of them with thousands in the bank. With it, that's 1 and 3.

The numbers under [Two loopholes, closed](#two-loopholes-closed) are from 22 December, before these three changes and today's police changes. They weren't played again, and neither were the soap odds under [the laundromat](#the-laundromat).

Most guesses are rows in `Tools/balance/long-game.csv` marked *Stand-in*, and can be changed there. A few rules about how these players behave are in `Tools/balance/LongGame.cpp` itself: a day of honest work leaves 40% of the day, nobody buys a car before 8 customers and a full first tent, somebody is hired when they look likely to bring in a quarter more than their wage, a runner who brings in less than four fifths of it after three weeks is let go, nobody walks a delivery while they hear police are asking about them, people with more texts than evenings turn down the small bags, and a trip to the truck stop needs 112 g to spare.

**Left out:** the bike, cooked products, breeding your own strains, buying a house instead of the way out (`BuyHouse` switches it on), renting out property, friends playing together, and anything a player does for fun. The electricity bill is worked out by this tool, because the selling code can't charge by the unit yet.

**Checked:** every playthrough's money adds up to the cent, and the same seed gives the same answer twice. `bash Tools/long-game.sh --quick` checks both, and GitHub runs it.
