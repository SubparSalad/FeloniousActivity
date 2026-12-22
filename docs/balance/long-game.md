# The long game: eleven months of play

Six kinds of simulated player each play 330 in-game days, 40 times over, to find where the whole game's economy breaks. Made by `bash Tools/long-game.sh`. The tables in this page are filled in by that script, and the words around them are written by hand, from the tables as of 22 December 2026 (commit `f799acd`).

**No table was changed.** Tuning is the director's call, so each finding ends with a **lever**: which number to move, and what moving it did here. Version one isn't touched by any of this. Its first week has [its own sweep](week-one.md).

**What it can and can't tell you.** It counts dollars, days and arrests. It can't tell you what's fun, and a clever person will find things these players don't. Trust the size and direction of a result, not its last digits. [What was real and what was a stand-in](#what-was-real-and-what-was-a-stand-in) is at the bottom.

## The short version

1. **The first three months are flat.** Weekly sales sit near $700 from week 4 to week 10, and the car comes around day 90 instead of day 35. A cheaper ounce, a cheaper car and faster word of mouth bring it to day 58.
2. **Nobody can afford the laundromat.** Not one player buys it in eleven months at $9,000. With $1,500 down and more Cover it comes around day 104 to 118.
3. **A crew costs more than it brings in.** Everyone who hires ends up with less than the same player working alone.
4. **Staying small pays best.** The Careful player, with 12 plants, keeps more than the Hustler does with 147.
5. **Big grows are safe from searches.** Four of six players never get searched. What gets people caught is selling to the undercover officer and traffic stops.
6. **The ladder's rungs come out of order.** Operator and Boss, which count customers, arrive before On the road and Supplier, which cost money.
7. **Without honest day work, everybody is evicted around day 18.** The first month needs it, or a softer debt.
8. **No runaway money.** Nobody's income explodes. The game is too tight in the middle, never too loose.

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
| The door | day 14 (11 h) | 14 (11 h) | 14 (11 h) | 14 (11 h) | 14 (11 h) | 30 (24 h) | 14 (11 h) |
| On the road | day 35 (28 h) | 92 (73 h) | 91 (72 h) | 65 (52 h) | 86 (69 h) | no | 91 (73 h) |
| Supplier | day 70 (56 h) | 113 (90 h) | 113 (90 h) | 113 (90 h) | 127 (102 h) | no | 155 (124 h) |
| Operator | day 130 (104 h) | 52 (41 h) | 52 (41 h) | 41 (33 h) | 48 (38 h) | no | 56 (44 h) |
| Boss | day 220 (176 h) | 86 (69 h) | 82 (66 h) | 58 (46 h) | no | no | no |
| The way out | day 300 (240 h) | no | no | no | no | no | no |
| First $1,000 earned | day 19 to 26 (15 to 21 h) | 35 (28 h) | 35 (28 h) | 28 (22 h) | 34 (27 h) | 68 (54 h) | 35 (28 h) |
<!-- end: rungs -->

**Early rungs are late and late rungs are early.** On the road needs a $1,500 car, and that takes 13 weeks. Operator needs 25 customers for a runner, and that takes 6 to 8 weeks. So a player can hire a runner a month before they own a car.

**Lever:** give Operator and Boss a money gate as well as a customer gate in `DT_Unlocks` (or raise 25 and 40 customers to about 60 and 110, which the Steady player passes around days 112 and 175). To speed up the start, see the next finding.

## The flat months

The Steady player sells $660 in week 4 and $730 in week 10. After the car and the house it climbs to about $9,000 a week. Three things hold the start down: the Plumber's ounce costs $170 of the $280 it sells for, only a few new customers turn up each week, and nothing can be delivered without a car.

**Lever:** `ContactOuncePriceUSD` in `DT_GameRules` (FullDemo) from $170 to $120 moves the car from day 93 to day 69 and the first $1,000 from day 37 to day 28. It was the strongest single change. All three nudges together (ounce $120, `Car_Private` in `DT_Unlocks` $800, `ShopAroundPercentPerDay` in `DT_TurfRules` doubled to 12) give the first $1,000 on day 24, inside the plan, and the car on day 58.

The money kept at the end barely moves, so this makes the start quicker without making anybody rich.

## Where everybody ends up

<!-- made by Tools/long-game.sh: ends -->
| Player | Sales | Kept after costs | Cash at the end | In the bank | Customers | Plants | Ever arrested | First arrest | Days inside |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Careful | $113,291 | $48,539 | $40,020 | $7,249 | 40 | 12 | 8% | not reached | 0 |
| Steady | $193,574 | $21,119 | $17,418 | $5,356 | 115 | 48 | 100% | day 113 | 6 |
| Hustler | $308,288 | $20,456 | $7,838 | $4,290 | 238 | 147 | 100% | day 84 | 12 |
| Grower | $150,008 | $9,428 | $3,626 | $4,976 | 31 | 51 | 5% | not reached | 1 |
| Careless | $14,479 | -$636 | $191 | $276 | 0 | 1 | 100% | day 15 | 102 |
| Casual | $79,192 | $14,087 | $7,286 | $6,532 | 27 | 6 | 98% | day 125 | 3 |
<!-- end: ends -->

*Kept after costs* is sales minus everything spent on the business. It leaves out clean money from a front.

Cash in hand at the end of each month:

<!-- made by Tools/long-game.sh: cash -->
| Player | Month 1 | 3 | 5 | 7 | 9 | 11 |
| --- | --- | --- | --- | --- | --- | --- |
| Careful | $376 | $1,093 | $2,070 | $10,754 | $23,869 | $35,630 |
| Steady | $384 | $1,195 | $1,174 | $1,694 | $9,878 | $16,718 |
| Hustler | $374 | $1,145 | $1,186 | $4,070 | $5,380 | $5,966 |
| Grower | $400 | $1,679 | $1,215 | $1,565 | $4,848 | $4,948 |
| Careless | $176 | $200 | $332 | $202 | $130 | $224 |
| Casual | $360 | $1,180 | $712 | $2,594 | $4,474 | $6,056 |
<!-- end: cash -->

**Growing eats itself.** The Steady player sells $80,000 more than the Careful one and keeps less than half as much. The difference goes to wages ($75,000), then block upkeep ($16,000), gear ($13,000) and rent. The Hustler reaches about $14,500 a week, the bottom of the $10,000 to $30,000 that `DT_Rungs` plans for an Operator, and never sees a Boss's $30,000.

**Lever:** crew first (below), then `DT_TurfRules` upkeep.

## Crew aren't worth their wages

Without a crew the Steady player keeps more than five times as much. The six people they hire save them about half an in-game hour a day, because one person can look after 48 plants and still bring most of the orders. Growers are the worst: one costs $1,000 a week and tends 12 plants a shift, which grow about 230 g a week, worth about $2,300 on the street if there's somebody to buy it.

Each kind of worker on its own, money kept over eleven months:

| Who they hire | Steady | Hustler | Grower |
| --- | --- | --- | --- |
| Nobody | $135,000 | $214,000 | $62,000 |
| Trimmers only | $135,000 (never needs one) | $161,000 | $55,000 |
| Runners only | $61,000 | $108,000 | $22,000 |
| Growers only | $56,000 | $25,000 | $8,000 |
| All three | $22,000 | $18,000 | $10,000 |

**This leans on a guess:** that looking after one plant takes 3 in-game minutes a day. At 9 minutes and at 20, the Steady player still keeps far more without a crew and the Hustler more, but the Grower is better off with one. So crew are a bad deal for most players in every version I tried, and how bad depends on that number. These players also hire by a simple rule, and a person would let somebody go who didn't pay for themselves.

**Lever:** `WorkPerShift` in `DT_CrewRoles`, more than the wage. A runner who brings 10 orders and a grower who tends 12 plants each replace about an hour of the player's day. Cheaper growers ($120) didn't help: players just hired more of them. The other way round is a reason to need hands, such as addresses that can't be visited in one day.

## Crew on $1 a shift ([issue 95](https://github.com/SubparSalad/FeloniousActivity/issues/95))

**A proposal, not a change.** I tried pay rules on a scratch copy of the crew code: four people, 200 playthroughs each, paid on time every Friday. The numbers are how many are still there after 2, 8 and 26 weeks.

| Pay | Today | Proposed |
| --- | --- | --- |
| Raises given when asked | 100 / 99 / 99% | 100 / 99 / 99% |
| Raises ignored | 100 / 99 / 77% | 100 / 99 / 77% |
| 10% less than they ask | 100 / 98 / 49% | 100 / 98 / 47% |
| A quarter less | 100 / 98 / 49% | 100 / 96 / 35% |
| Half | 100 / 98 / 49% | 88 / 6 / 0% |
| **$1 a shift** | **100 / 98 / 49%** | **35 / 0 / 0%** |
| Cut to $1 every Friday, put back an hour later | 100 / 100 / 100% | 42 / 0 / 0% |

The proposal is three small rules:

1. **A pay cut hurts at once.** Cutting the whole wage costs 30 loyalty, cutting half costs 15.
2. **Being underpaid costs more the further under it is.** Today's 4 a week, once for every full 20% they're short, and never less than once.
3. **A raise only counts if it's the most you've ever paid them.** That ends the trick of cutting a wage and putting it back. It needs one more number per person in the save.

Honest employers notice nothing, and all 51 of today's crew tests still pass with it.

**On its own it isn't enough.** Hiring is free, so a player on $1 wages simply replaces whoever leaves: in the long game the Steady player went through 49 people and kept $114,000, more than with today's rules. So hiring has to cost something. A week's wage in advance, at the wage they ask, brings that down to $61,000, about what hiring runners at full pay leaves. Making people wait two weeks for somebody new did almost nothing. **I'd do both: the three rules, and the first week up front.**

The issue's other three points don't move money much, and I agree with its own suggestions: no practice and no mistakes without work, nobody left standing after a new name at 0%, and a new shift hour that starts tomorrow.

## The laundromat comes too late

`DT_FrontTypes` asks $9,000 of clean money. A new player's clean money is the cash they can bank without questions, $1,200 a month of Cover (`DT_MoneyRules`). Rent and everything else is paid in street cash, which alone would take seven and a half months. They don't even bank that much, because there's little spare cash in the first five: the Careful player has only about $1,250 banked by day 154. So none of them gets there in eleven months. Meanwhile the Careful player's jar holds $40,000 they can't explain.

| First front on day (real hours) | Careful | Steady | Hustler | Grower | Casual |
| --- | --- | --- | --- | --- | --- |
| As it stands | never | never | never | never | never |
| $1,500 down, [the front design's](../fronts.md) terms | 153 (122 h) | 181 (144 h) | 170 (136 h) | 160 (128 h) | 156 (125 h) |
| Those terms and $3,000 of Cover a month | 107 (86 h) | 114 (91 h) | 118 (94 h) | 104 (83 h) | 114 (91 h) |
| And the quicker start above | 83 (66 h) | 100 (80 h) | 104 (83 h) | 79 (63 h) | 86 (69 h) |

The economy design hopes for 40 to 55 real hours. Even all of it together lands at 63 to 83. These days lean on a guess: that a player still saving for a car or a bigger room banks at most a quarter of the week's sales. With $3,000 of Cover, somebody who puts every spare dollar in the bank gets the front two to four weeks sooner, and the Careful and Steady players pay for it with less than half the sales. On the terms alone it saves the Careful, Grower and Casual players about a week, the Steady player five and the Hustler ten. The $9,000 price stays out of reach either way.

**Once it's open it fits.** A laundromat leaves about $880 a week clean with three visits, though on terms half of it goes to Lorna for about the first 15 weeks. That's a quarter of the Careful player's $3,300 week, inside the 20 to 30% the economy design aims at. It's a tenth of the Steady player's week, so later rungs need bigger fronts.

**Lever:** the terms first, then `BaseCoverPerMonthUSD` from $1,200 to $3,000.

**Two things to fix in the money code when stage 3 is built.** Clean pay from a front goes into the bank and also raises Cover, so each clean dollar lets one more street dollar be banked without questions. And if the seller takes half, her half shouldn't count as the player's income.

## Who gets caught, and how

- **Careless** is arrested on day 15 and four times in all, and spends 102 days inside. The game does punish carelessness.
- **Steady, Hustler and Casual** are nearly always arrested in the end, first between day 84 and day 125, from selling to the undercover officer or from a traffic stop. They lose 3 to 12 days.
- **Careful and Grower**, who never sell to strangers who ask too much, are arrested in 5 to 8% of playthroughs.
- **Searches hardly happen.** Only Careless is searched. The case against a 48-plant grow passes 100 points and sits there, because a search warrant needs 50 points tied to one address. Power and smell never add up to that, however big the grow is: `PowerBillSpike` counts the same for a bill a little over normal as for one ten times over, and splitting plants between addresses splits the evidence.

**Lever:** make power and smell evidence grow with the size of the grow. A crude version (bigger `StrengthPerUnit` in `DT_CaseFeeds`, bigger `MaxStrength` in `DT_CaseEvidence`) got 88% of Steady players searched and left them almost nothing, so the lever works and that setting is far too strong. Something near a third of it is my guess for a first try.

## Which systems matter

Each system switched off in turn: sales, and money kept after costs, over 16 playthroughs.

<!-- made by Tools/long-game.sh: off -->
| Switched off | Careful | Steady | Hustler | Grower | Careless | Casual |
| --- | --- | --- | --- | --- | --- | --- |
| Nothing: the tables as they stand | $114,066 / $50,338 | $193,391 / $23,942 | $288,401 / $13,893 | $149,038 / $8,720 | $14,443 / -$589 | $79,250 / $15,313 |
| Skills | $112,152 / $47,398 | $195,680 / $24,241 | $236,816 / $9,035 | $160,011 / $11,839 | $14,279 / -$1,007 | $76,968 / $16,278 |
| Referrals | $55,620 / $21,920 | $77,503 / $10,507 | $94,007 / $9,853 | $66,060 / $4,317 | $15,493 / $55 | $56,210 / $21,317 |
| Strangers shopping around | $122,817 / $51,275 | $134,792 / $26,049 | $163,449 / $8,047 | $183,627 / $9,601 | $8,943 / -$4,066 | $87,515 / $6,286 |
| Rival crews | $114,672 / $55,222 | $191,451 / $40,832 | $349,079 / $47,413 | $158,461 / $10,541 | $14,443 / -$589 | $79,327 / $18,495 |
| The case file | $110,745 / $45,260 | $242,993 / $27,770 | $444,612 / $42,719 | $164,742 / $9,741 | $38,911 / -$3,352 | $83,707 / $19,780 |
| Heat | $118,892 / $53,607 | $216,997 / $27,946 | $303,008 / $18,653 | $158,129 / $8,666 | $20,083 / $958 | $81,315 / $18,175 |
| Fronts | $114,066 / $50,338 | $193,391 / $23,942 | $288,401 / $13,893 | $149,038 / $8,720 | $14,443 / -$589 | $79,250 / $15,313 |
| Crew | $114,644 / $73,710 | $214,868 / $136,414 | $401,728 / $209,330 | $231,205 / $58,761 | $14,443 / -$589 | $81,563 / $35,075 |
| Off-map buyers | $114,066 / $50,338 | $186,853 / $19,687 | $290,020 / $10,437 | $96,480 / $4,791 | $14,443 / -$589 | $79,250 / $15,313 |
| Grades | $78,599 / $14,134 | $102,834 / $4,697 | $139,389 / $4,970 | $72,245 / $3,447 | $13,043 / -$951 | $64,382 / $5,024 |
| Honest day work | $273 / -$60 | $273 / -$60 | $273 / -$60 | $273 / -$60 | $326 / -$60 | $273 / -$60 |
<!-- end: off -->

- **Referrals and grades carry the economy.** Without referrals sales drop by a third to two thirds. Without grades they drop by a fifth to a half for everyone but Careless. Keep both.
- **Skills hardly show in the money.** Only the Hustler sells noticeably less without them (18%). Only Charm changes a price, and the rest give information or comfort. A player may ask what level 8 Horticulture got them.
- **Fronts do nothing yet,** because nobody reaches one.
- **Rivals cost the Steady and Hustler players money** ($17,000 to $34,000) and leave small players alone. That's as designed.
- **Off-map buyers matter to the Grower,** and to nobody else.
- **Honest day work is what keeps the first month alive.** The debt to the Plumber, the rent and the next ounce all fall due before the first crop on day 27. The design only has day work for the week before court.

**Lever for the first month:** let day work (`OddJob` in `DT_DefenseWork`, $70 a day) be there from the start, or push the Plumber's due date past the first harvest.

## Every lever, for the Steady player

<!-- made by Tools/long-game.sh: levers -->
| Try | First $1,000 | On the road | Supplier | First front | Kept after costs | In the bank | Ever searched |
| --- | --- | --- | --- | --- | --- | --- | --- |
| The tables as they stand | 37 (29 h) | 93 (74 h) | 99 (79 h) | never | $23,942 | $5,473 | 0% |
| The first front for $1500 down | 37 (29 h) | 93 (74 h) | 99 (79 h) | 181 (144 h) | $24,556 | $10,106 | 0% |
| Cover of $3000 a month | 37 (29 h) | 93 (74 h) | 99 (79 h) | 296 (237 h) | $23,694 | $5,830 | 0% |
| Both of those together | 37 (29 h) | 93 (74 h) | 99 (79 h) | 114 (91 h) | $27,137 | $11,488 | 0% |
| Word travels twice as fast | 31 (25 h) | 92 (73 h) | 113 (90 h) | never | $23,336 | $6,077 | 0% |
| The house for $1000 | 37 (29 h) | 93 (74 h) | 124 (99 h) | never | $26,945 | $6,332 | 6% |
| Power bills and smell say more | 37 (30 h) | 101 (81 h) | 131 (104 h) | never | $286 | $596 | 88% |
| The Plumber's ounce for $120 | 28 (22 h) | 69 (55 h) | 78 (62 h) | never | $23,007 | $6,009 | 6% |
| The car for $800 | 37 (29 h) | 86 (68 h) | 92 (74 h) | never | $25,082 | $5,910 | 6% |
| Ounce $120 and car $800 and faster word | 25 (20 h) | 58 (46 h) | 64 (51 h) | never | $23,861 | $7,300 | 0% |
| That start with the front on terms and $3000 of Cover | 25 (20 h) | 58 (46 h) | 64 (51 h) | 100 (80 h) | $27,856 | $11,231 | 6% |
| Runners but no growers or trimmers | 37 (29 h) | 93 (74 h) | 99 (79 h) | never | $61,810 | $5,708 | 0% |
| Crew on $1 a shift | 37 (29 h) | 93 (74 h) | 99 (79 h) | never | $77,721 | $5,212 | 6% |
| Prices 40% up | 81 (65 h) | never | never | never | -$2,127 | $154 | 25% |
| Off-map ceiling $5000 | 37 (29 h) | 93 (74 h) | 99 (79 h) | never | $22,675 | $5,626 | 0% |
| Off-map ceiling $80000 | 37 (29 h) | 93 (74 h) | 99 (79 h) | never | $26,174 | $5,626 | 0% |
| Prices 10% down | 42 (34 h) | 101 (81 h) | 148 (118 h) | never | $12,187 | $4,386 | 12% |
| Prices 15% up | 51 (40 h) | 113 (90 h) | 152 (121 h) | never | $9,258 | $3,862 | 6% |
| Plants take three times as long | 37 (29 h) | 93 (74 h) | 99 (79 h) | never | $21,441 | $5,634 | 0% |
<!-- end: levers -->

- **$10 a gram is a good price.** 10% less and 15% more both leave less. 40% more ruins the player.
- **How much off-map buyers can take** hardly matters to this player.

Try one yourself: add a line to `Tools/balance/long-game-tries.csv` and run `bash Tools/long-game.sh --only YourTry`. It works on a scratch copy.

## What I'd change first

In this order, one at a time, each with a new run:

1. The Plumber's ounce to $120.
2. Day work available from day 1.
3. The laundromat on terms, and $3,000 of Cover.
4. Crew who get more done in a shift.
5. The three pay rules and the first week up front.
6. Power and smell evidence that grows with the grow.
7. A money gate on Operator and Boss.

None of these matter before stage 2. The first two are for the full demo, and version one doesn't use either.

## What was real and what was a stand-in

| Played by the game's own code and tables | By rules from a design page | Guesses |
| --- | --- | --- |
| Growing, strains, trimming and bagging | New customers shopping around, rivals and blocks ([rivals](../rivals.md)) | Minutes a plant, a visit or an address takes |
| Orders, prices, regulars and their memory | Court, jail and what an arrest keeps ([after the arrest](../after-the-arrest.md)) | Plants each address has room for |
| Heat, neighbors, knocks | Rungs and unlocks ([progression](../progression.md)) | What off-map buyers pay and how much they take |
| The case file, warrants, traffic stops | Rent and rooms in [the town](../world/README.md) | How much cash each stash hides |
| Crew, skills, money washing | How busy a laundromat gets, and its terms ([running a front](../fronts.md)) | How much people save before they wash |

Most guesses are rows in `Tools/balance/long-game.csv` marked *Stand-in*, and can be changed there. A few rules about how these players behave are in `Tools/balance/LongGame.cpp` itself: a day of honest work leaves 40% of the day, nobody buys a car before 8 customers, and a trip to the truck stop needs 112 g to spare.

**Left out:** cooked products, breeding your own strains, renting out property, friends playing together, and anything a player does for fun. The electricity bill is worked out by this tool, because the selling code can't charge by the unit yet.

**Checked:** every playthrough's money adds up to the cent, and the same seed gives the same answer twice. `bash Tools/long-game.sh --quick` checks both, and GitHub runs it.
