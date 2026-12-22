# The long game: eleven months of play

Six kinds of simulated player each play 330 in-game days, 40 times over, to find where the whole game's economy breaks. Made by `bash Tools/long-game.sh`. The tables in this page are filled in by that script, and the words around them are written by hand, from the tables as of 22 December 2026 (commit `f799acd`).

**No table was changed.** Tuning is the director's call, so each finding ends with a **lever**: which number to move, and what moving it did here. Version one isn't touched by any of this. Its first week has [its own sweep](week-one.md).

**What it can and can't tell you.** It counts dollars, days and arrests. It can't tell you what's fun, and a clever person will find things these players don't. Trust the size and direction of a result, not its last digits. [What was real and what was a stand-in](#what-was-real-and-what-was-a-stand-in) is at the bottom.

## The short version

1. **The first two months are flat.** Weekly sales sit around $1,000 from week 4 to week 8, and the car comes around day 57 to 78 instead of day 35. A cheaper ounce, a cheaper car and faster word of mouth bring the Steady player's from day 77 to day 57.
2. **Nobody can afford the laundromat.** Not one player buys it in eleven months at $9,000. With $1,500 down and more Cover it comes around day 107 to 125.
3. **A crew costs more than it brings in.** Everyone who hires ends up with less than the same player working alone.
4. **Staying small pays best.** The Careful player, with 12 plants, keeps more than the Hustler does with 51.
5. **Big grows are safe from searches.** Four of six players never get searched. What gets people caught is selling to the undercover officer and traffic stops.
6. **The ladder's rungs come out of order.** Operator, which counts customers, arrives before On the road, which takes money, and Boss arrives before Supplier.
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
| The door | day 14 (11 h) | 14 (11 h) | 14 (11 h) | 14 (11 h) | 14 (11 h) | 22 (18 h) | 14 (11 h) |
| On the road | day 35 (28 h) | 57 (46 h) | 77 (62 h) | 69 (55 h) | 57 (46 h) | no | 78 (62 h) |
| Supplier | day 70 (56 h) | 85 (68 h) | 96 (76 h) | 85 (68 h) | 110 (88 h) | no | 120 (96 h) |
| Operator | day 130 (104 h) | 45 (36 h) | 58 (46 h) | 43 (34 h) | 45 (36 h) | no | 54 (43 h) |
| Boss | day 220 (176 h) | 66 (53 h) | 74 (59 h) | 66 (52 h) | no | no | no |
| The way out | day 300 (240 h) | no | no | no | no | no | no |
| First $1,000 earned | day 19 to 26 (15 to 21 h) | 30 (24 h) | 31 (25 h) | 29 (23 h) | 30 (24 h) | 64 (51 h) | 31 (25 h) |
<!-- end: rungs -->

**Early rungs are late and late rungs are early.** On the road needs a $1,500 car, and that takes 8 to 11 weeks. Operator needs 25 customers for a runner, and that takes 6 to 8. So a player can hire a runner two to four weeks before they own a car.

**Lever:** give Operator and Boss a money gate as well as a customer gate in `DT_Unlocks` (or raise 25 and 40 customers to about 60 and 110, which the Steady player passes around days 112 and 196). To speed up the start, see the next finding.

## The flat months

The Steady player sells $760 in week 4 and $1,300 in week 10. After the car and the house it climbs to about $8,600 a week.

What holds the start down is the Plumber. An ounce costs $170 of the $280 it sells for, and each one bought in the same week costs 10% more, so after four there's hardly anything left in it. Four ounces is $1,120 of sales, which is where most players sit. The rent, the electric bill and the first tent take what's left. Customers aren't the problem: by week 6 more of them text than there is product for.

**Lever:** `ContactOuncePriceUSD` in `DT_GameRules` (FullDemo) from $170 to $120 moves the car from day 77 to day 70 and the first $1,000 from day 35 to day 29. No other single change moves both that far. All three nudges together (ounce $120, `Car_Private` in `DT_Unlocks` $800, `ShopAroundPercentPerDay` in `DT_TurfRules` doubled to 12) give the first $1,000 on day 22, inside the plan, and the car on day 57.

The money kept at the end barely moves, so this makes the start quicker without making anybody rich.

## Where everybody ends up

<!-- made by Tools/long-game.sh: ends -->
| Player | Sales | Kept after costs | Cash at the end | In the bank | Customers | Plants | Ever arrested | First arrest | Days inside |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Careful | $117,591 | $43,406 | $38,824 | $7,550 | 40 | 12 | 2% | not reached | 0 |
| Steady | $204,608 | $20,275 | $16,814 | $5,416 | 116 | 48 | 100% | day 63 | 7 |
| Hustler | $254,349 | $13,446 | $1,750 | $3,324 | 171 | 51 | 100% | day 55 | 17 |
| Grower | $158,584 | $8,344 | $2,904 | $5,240 | 31 | 51 | 2% | not reached | 0 |
| Careless | $10,472 | -$578 | $323 | $186 | 0 | 3 | 100% | day 20 | 133 |
| Casual | $85,321 | $18,627 | $9,352 | $6,969 | 27 | 6 | 100% | day 73 | 3 |
<!-- end: ends -->

*Kept after costs* is sales minus everything spent on the business. It leaves out clean money from a front.

Cash in hand at the end of each month:

<!-- made by Tools/long-game.sh: cash -->
| Player | Month 1 | 3 | 5 | 7 | 9 | 11 |
| --- | --- | --- | --- | --- | --- | --- |
| Careful | $402 | $2,280 | $2,182 | $10,808 | $21,696 | $34,056 |
| Steady | $393 | $1,552 | $1,097 | $3,406 | $12,297 | $16,282 |
| Hustler | $396 | $1,727 | $938 | $3,844 | $4,561 | $2,028 |
| Grower | $434 | $2,118 | $1,310 | $2,510 | $3,092 | $2,711 |
| Careless | $207 | $200 | $276 | $297 | $351 | $322 |
| Casual | $393 | $1,618 | $1,837 | $3,976 | $5,864 | $7,797 |
<!-- end: cash -->

**Growing eats itself.** The Steady player sells $87,000 more than the Careful one and keeps less than half as much. The difference goes to wages ($84,000), then rent and block upkeep (about $18,000 each) and gear ($13,000). The Steady player's $8,600 a week is the most anybody settles at, short of the $10,000 to $30,000 that `DT_Rungs` plans for an Operator.

**Lever:** crew first (below), then `DT_TurfRules` upkeep.

## Crew aren't worth their wages

Without a crew the Steady player keeps about six times as much. The six people they hire save them about half an in-game hour a day, because one person can look after 48 plants and still bring most of the orders. Growers are the worst: one costs $1,000 a week and tends 12 plants a shift, which grow about 230 g a week, worth about $2,300 on the street if there's somebody to buy it.

Each kind of worker on its own, money kept over eleven months:

| Who they hire | Steady | Hustler | Grower |
| --- | --- | --- | --- |
| Nobody | $147,000 | $165,000 | $81,000 |
| Trimmers only | $147,000 (never needs one) | $125,000 | $73,000 |
| Runners only | $69,000 | $95,000 | $40,000 |
| Growers only | $63,000 | $17,000 | $9,000 |
| All three | $24,000 | $16,000 | $8,000 |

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

**On its own it isn't enough.** Hiring is free, so a player on $1 wages simply replaces whoever leaves: in the long game the Steady player went through 56 people and kept $128,000, more than with today's rules. So hiring has to cost something. A week's wage in advance, at the wage they ask, brings that down to $72,000, about what hiring runners at full pay leaves. Making people wait two weeks for somebody new did almost nothing. **I'd do both: the three rules, and the first week up front.**

The issue's other three points don't move money much, and I agree with its own suggestions: no practice and no mistakes without work, nobody left standing after a new name at 0%, and a new shift hour that starts tomorrow.

## The laundromat comes too late

`DT_FrontTypes` asks $9,000 of clean money. A new player's clean money is the cash they can bank without questions, $1,200 a month of Cover (`DT_MoneyRules`). At that pace the $9,000 alone takes seven and a half months. They don't even bank that much, because there's little spare cash in the first five: the Careful player has only about $1,600 banked by day 154. So none of them gets there in eleven months. Meanwhile the Careful player's jar holds $39,000 they can't explain.

| First front on day (real hours) | Careful | Steady | Hustler | Grower | Casual |
| --- | --- | --- | --- | --- | --- |
| As it stands | never | never | never | never | never |
| $1,500 down, [the front design's](../fronts.md) terms | 149 (119 h) | 198 (158 h) | 181 (144 h) | 128 (102 h) | 153 (122 h) |
| Those terms and $3,000 of Cover a month | 107 (86 h) | 114 (91 h) | 125 (100 h) | 107 (86 h) | 107 (86 h) |
| And the quicker start above | 86 (69 h) | 100 (80 h) | 86 (69 h) | 100 (80 h) | 79 (63 h) |

The economy design hopes for 40 to 55 real hours. Even all of it together lands at 63 to 80. These days lean on a guess: that a player still saving for a car or a bigger room banks at most a quarter of the week's sales. With $3,000 of Cover, somebody who puts every spare dollar in the bank gets the front one to five weeks sooner, and the bigger players pay for it in sales: the Steady player sells a fifth less, the Hustler nearly half. On the terms alone it saves one to five weeks too, and the Grower nothing. The $9,000 price stays out of reach either way.

**Once it's open it fits.** A laundromat leaves about $880 a week clean with three visits, though on terms half of it goes to Lorna for about the first 15 weeks. That's a bit over a quarter of the Careful player's $3,100 week, inside the 20 to 30% the economy design aims at. It's a tenth of the Steady player's week, so later rungs need bigger fronts.

**Lever:** the terms first, then `BaseCoverPerMonthUSD` from $1,200 to $3,000.

**Two things to fix in the money code when stage 3 is built.** Clean pay from a front goes into the bank and also raises Cover, so each clean dollar lets one more street dollar be banked without questions. And if the seller takes half, her half shouldn't count as the player's income.

## Who gets caught, and how

- **Careless** is arrested on day 20 and four or five times in all, and spends 133 days inside. The game does punish carelessness.
- **Steady, Hustler and Casual** are nearly always arrested in the end, first between day 55 and day 73, from selling to the undercover officer or from a stop on the road. They lose 3 to 17 days.
- **Careful and Grower**, who never sell to strangers who ask too much, are hardly ever arrested, in 2% of playthroughs at most.
- **Searches hardly happen.** Careless is searched, and the Hustler in 5% of playthroughs. Nobody else. The case against a 48-plant grow passes 100 points and sits there, because a search warrant needs 50 points tied to one address. Power and smell never add up to that, however big the grow is: `PowerBillSpike` counts the same for a bill a little over normal as for one ten times over, and splitting plants between addresses splits the evidence.

**Lever:** make power and smell evidence grow with the size of the grow. A crude version (bigger `StrengthPerUnit` in `DT_CaseFeeds`, bigger `MaxStrength` in `DT_CaseEvidence`) got 88% of Steady players searched and left them nothing, so the lever works and that setting is far too strong. Something near a third of it is my guess for a first try.

## Which systems matter

Each system switched off in turn: sales, and money kept after costs, over 16 playthroughs.

<!-- made by Tools/long-game.sh: off -->
| Switched off | Careful | Steady | Hustler | Grower | Careless | Casual |
| --- | --- | --- | --- | --- | --- | --- |
| Nothing: the tables as they stand | $118,862 / $44,707 | $219,010 / $24,245 | $229,070 / $15,541 | $158,199 / $8,247 | $10,786 / -$581 | $84,396 / $19,816 |
| Skills | $119,702 / $48,541 | $197,996 / $24,548 | $252,839 / $9,519 | $165,457 / $8,954 | $9,911 / -$828 | $79,946 / $18,745 |
| Referrals | $64,493 / $25,804 | $49,132 / $4,111 | $94,775 / $7,691 | $58,856 / $5,151 | $11,539 / -$547 | $50,796 / $20,975 |
| Strangers shopping around | $131,981 / $62,490 | $152,334 / $31,400 | $188,366 / $9,587 | $203,662 / $7,523 | $7,221 / -$3,926 | $87,765 / $7,431 |
| Rival crews | $121,426 / $55,045 | $222,071 / $46,135 | $327,736 / $48,068 | $175,488 / $7,986 | $10,786 / -$581 | $84,956 / $23,680 |
| The case file | $116,720 / $45,146 | $226,633 / $23,538 | $421,364 / $49,213 | $185,968 / $6,816 | $52,037 / $1,983 | $92,752 / $26,243 |
| Heat | $122,356 / $51,326 | $219,665 / $27,463 | $340,065 / $28,095 | $159,105 / $6,977 | $13,446 / $455 | $83,420 / $24,208 |
| Fronts | $118,862 / $44,707 | $219,010 / $24,245 | $229,070 / $15,541 | $158,199 / $8,247 | $10,786 / -$581 | $84,396 / $19,816 |
| Crew | $125,378 / $81,300 | $224,874 / $146,899 | $358,188 / $165,372 | $262,750 / $80,643 | $10,786 / -$581 | $86,075 / $39,373 |
| Off-map buyers | $118,862 / $44,707 | $205,450 / $15,593 | $220,876 / $8,400 | $101,211 / $5,541 | $10,786 / -$581 | $84,396 / $19,816 |
| Grades | $90,200 / $18,394 | $109,088 / $3,967 | $143,375 / $5,364 | $88,255 / $3,855 | $9,675 / -$904 | $72,032 / $8,238 |
| Honest day work | $273 / -$60 | $274 / -$60 | $274 / -$60 | $273 / -$60 | $325 / -$60 | $274 / -$60 |
<!-- end: off -->

- **Referrals and grades carry the economy.** Without referrals sales drop by two fifths to three quarters for everyone but Careless. Without grades they drop by a tenth to a half. Keep both.
- **Skills hardly show in the money.** Without them nobody's sales move by more than about a tenth, up or down. Only Charm changes a price, and the rest give information or comfort. A player may ask what level 8 Horticulture got them.
- **Fronts do nothing yet,** because nobody reaches one.
- **Rivals cost the Steady and Hustler players money** ($22,000 to $33,000) and leave small players alone. That's as designed.
- **Off-map buyers matter to the Grower,** and a little to the Steady and Hustler players once they grow more than the town takes.
- **Honest day work is what keeps the first month alive.** The debt to the Plumber, the rent and the next ounce all fall due before the first crop on day 27. The design only has day work for the week before court.

**Lever for the first month:** let day work (`OddJob` in `DT_DefenseWork`, $70 a day) be there from the start, or push the Plumber's due date past the first harvest.

## Every lever, for the Steady player

<!-- made by Tools/long-game.sh: levers -->
| Try | First $1,000 | On the road | Supplier | First front | Kept after costs | In the bank | Ever searched |
| --- | --- | --- | --- | --- | --- | --- | --- |
| The tables as they stand | 35 (28 h) | 77 (62 h) | 110 (88 h) | never | $24,245 | $5,296 | 0% |
| The first front for $1500 down | 35 (28 h) | 77 (62 h) | 106 (85 h) | 198 (158 h) | $27,422 | $7,018 | 0% |
| Cover of $3000 a month | 35 (28 h) | 77 (62 h) | 110 (88 h) | 275 (220 h) | $22,468 | $6,747 | 0% |
| Both of those together | 35 (28 h) | 77 (62 h) | 110 (88 h) | 114 (91 h) | $24,622 | $10,864 | 0% |
| Word travels twice as fast | 28 (22 h) | 77 (62 h) | 106 (85 h) | never | $23,283 | $6,596 | 0% |
| The house for $1000 | 35 (28 h) | 77 (62 h) | 113 (90 h) | never | $20,758 | $6,648 | 0% |
| Power bills and smell say more | 35 (28 h) | 94 (75 h) | 134 (107 h) | never | -$85 | $720 | 88% |
| The Plumber's ounce for $120 | 29 (23 h) | 70 (56 h) | 89 (71 h) | never | $29,800 | $7,136 | 0% |
| The car for $800 | 35 (28 h) | 70 (56 h) | 99 (79 h) | never | $22,996 | $6,492 | 0% |
| Ounce $120 and car $800 and faster word | 22 (17 h) | 57 (45 h) | 71 (57 h) | never | $28,138 | $6,724 | 0% |
| That start with the front on terms and $3000 of Cover | 22 (17 h) | 57 (45 h) | 71 (57 h) | 100 (80 h) | $26,343 | $13,900 | 0% |
| Runners but no growers or trimmers | 35 (28 h) | 77 (62 h) | 110 (88 h) | never | $68,672 | $5,926 | 0% |
| Crew on $1 a shift | 35 (28 h) | 77 (62 h) | 110 (88 h) | never | $89,141 | $5,384 | 0% |
| Prices 40% up | 101 (80 h) | never | never | never | -$3,226 | $0 | 6% |
| Off-map ceiling $5000 | 35 (28 h) | 77 (62 h) | 110 (88 h) | never | $20,532 | $5,296 | 0% |
| Off-map ceiling $80000 | 35 (28 h) | 77 (62 h) | 110 (88 h) | never | $25,132 | $5,446 | 0% |
| Prices 10% down | 41 (32 h) | 93 (74 h) | 127 (102 h) | never | $10,901 | $4,806 | 6% |
| Prices 15% up | 51 (41 h) | 100 (80 h) | 138 (110 h) | never | $6,689 | $3,043 | 6% |
| Plants take three times as long | 35 (28 h) | 77 (62 h) | 106 (85 h) | never | $19,707 | $5,108 | 0% |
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

Most guesses are rows in `Tools/balance/long-game.csv` marked *Stand-in*, and can be changed there. A few rules about how these players behave are in `Tools/balance/LongGame.cpp` itself: a day of honest work leaves 40% of the day, nobody buys a car before 8 customers and a full first tent, nobody walks a delivery while they hear police are asking about them, people with more texts than evenings turn down the small bags, and a trip to the truck stop needs 112 g to spare.

**Left out:** the bike, cooked products, breeding your own strains, renting out property, friends playing together, and anything a player does for fun. The electricity bill is worked out by this tool, because the selling code can't charge by the unit yet.

**Checked:** every playthrough's money adds up to the cent, and the same seed gives the same answer twice. `bash Tools/long-game.sh --quick` checks both, and GitHub runs it.
