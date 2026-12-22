# The long game: eleven months of play

Six kinds of simulated player each play 330 in-game days, 40 times over, to find where the whole game's economy breaks. Made by `bash Tools/long-game.sh`. The tables in this page are filled in by that script, and the words around them are written by hand, from the tables as of 22 December 2026 (commit `f799acd`).

**No table was changed.** Tuning is the director's call, so each finding ends with a **lever**: which number to move, and what moving it did here. Version one isn't touched by any of this. Its first week has [its own sweep](week-one.md).

**What it can and can't tell you.** It counts dollars, days and arrests. It can't tell you what's fun, and a clever person will find things these players don't. Trust the size and direction of a result, not its last digits. [What was real and what was a stand-in](#what-was-real-and-what-was-a-stand-in) is at the bottom.

## The short version

1. **The first three months are flat.** Weekly sales sit around $1,000 from week 4 to week 10, and the car comes around day 70 to 85 instead of day 35. A cheaper ounce, a cheaper car and faster word of mouth bring it to day 58.
2. **Nobody can afford the laundromat.** Not one player buys it in eleven months at $9,000. With $1,500 down and more Cover it comes around day 90 to 142.
3. **A crew costs more than it brings in.** Everyone who hires ends up with less than the same player working alone.
4. **Staying small pays best.** The Careful player, with 12 plants, keeps more than the Hustler does with 126.
5. **Big grows are safe from searches.** Four of six players never get searched. What gets people caught is selling to the undercover officer and traffic stops.
6. **The ladder's rungs come out of order.** Operator and Boss, which count customers, arrive before On the road and Supplier, which take money and sales.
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
| On the road | day 35 (28 h) | 78 (62 h) | 84 (67 h) | 70 (56 h) | 71 (57 h) | no | 85 (68 h) |
| Supplier | day 70 (56 h) | 120 (96 h) | 99 (79 h) | 85 (68 h) | 113 (90 h) | no | 176 (141 h) |
| Operator | day 130 (104 h) | 45 (36 h) | 49 (39 h) | 42 (34 h) | 44 (35 h) | no | 50 (40 h) |
| Boss | day 220 (176 h) | 74 (59 h) | 69 (55 h) | 61 (48 h) | 102 (81 h) | no | no |
| The way out | day 300 (240 h) | no | no | no | no | no | no |
| First $1,000 earned | day 19 to 26 (15 to 21 h) | 30 (24 h) | 34 (27 h) | 29 (23 h) | 30 (24 h) | 64 (51 h) | 34 (27 h) |
<!-- end: rungs -->

**Early rungs are late and late rungs are early.** On the road needs a $1,500 car, and that takes 10 to 12 weeks. Operator needs 25 customers for a runner, and that takes 6 to 7. So a player can hire a runner a month before they own a car.

**Lever:** give Operator and Boss a money gate as well as a customer gate in `DT_Unlocks` (or raise 25 and 40 customers to about 60 and 110, which the Steady player passes around days 91 and 161). To speed up the start, see the next finding.

## The flat months

The Steady player sells $730 in week 4 and $1,170 in week 10. After the car and the house it climbs to about $8,700 a week.

What holds the start down is the Plumber. An ounce costs $170 of the $280 it sells for, and each one bought in the same week costs 10% more, so after four there's hardly anything left in it. Four ounces is $1,120 of sales, which is where most players sit. The rent, the electric bill and the first tent take what's left. Customers aren't the problem: by week 6 more of them text than there is product for.

**Lever:** `ContactOuncePriceUSD` in `DT_GameRules` (FullDemo) from $170 to $120 moves the car from day 83 to day 70 and the first $1,000 from day 36 to day 29. It was the strongest single change. All three nudges together (ounce $120, `Car_Private` in `DT_Unlocks` $800, `ShopAroundPercentPerDay` in `DT_TurfRules` doubled to 12) give the first $1,000 on day 22, inside the plan, and the car on day 58.

The money kept at the end barely moves, so this makes the start quicker without making anybody rich.

## Where everybody ends up

<!-- made by Tools/long-game.sh: ends -->
| Player | Sales | Kept after costs | Cash at the end | In the bank | Customers | Plants | Ever arrested | First arrest | Days inside |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Careful | $115,364 | $49,083 | $42,401 | $7,621 | 40 | 12 | 2% | not reached | 0 |
| Steady | $210,869 | $21,246 | $16,888 | $5,804 | 116 | 48 | 100% | day 74 | 6 |
| Hustler | $307,282 | $20,801 | $7,070 | $3,892 | 229 | 126 | 100% | day 54 | 14 |
| Grower | $172,956 | $8,572 | $3,118 | $5,007 | 31 | 51 | 0% | not reached | 0 |
| Careless | $10,472 | -$578 | $323 | $186 | 0 | 3 | 100% | day 20 | 133 |
| Casual | $82,249 | $19,625 | $10,426 | $6,963 | 27 | 6 | 100% | day 103 | 3 |
<!-- end: ends -->

*Kept after costs* is sales minus everything spent on the business. It leaves out clean money from a front.

Cash in hand at the end of each month:

<!-- made by Tools/long-game.sh: cash -->
| Player | Month 1 | 3 | 5 | 7 | 9 | 11 |
| --- | --- | --- | --- | --- | --- | --- |
| Careful | $402 | $1,856 | $2,789 | $12,346 | $24,540 | $38,546 |
| Steady | $390 | $1,200 | $1,056 | $1,826 | $11,812 | $13,332 |
| Hustler | $396 | $1,398 | $759 | $4,827 | $4,203 | $5,769 |
| Grower | $439 | $2,494 | $1,298 | $2,616 | $8,362 | $3,002 |
| Careless | $207 | $200 | $276 | $297 | $351 | $322 |
| Casual | $395 | $1,362 | $1,318 | $4,082 | $6,486 | $8,996 |
<!-- end: cash -->

**Growing eats itself.** The Steady player sells $95,000 more than the Careful one and keeps less than half as much. The difference goes to wages ($88,000), then rent and block upkeep (about $18,000 each) and gear ($13,000). The Hustler reaches about $14,500 a week, the bottom of the $10,000 to $30,000 that `DT_Rungs` plans for an Operator, and never sees a Boss's $30,000.

**Lever:** crew first (below), then `DT_TurfRules` upkeep.

## Crew aren't worth their wages

Without a crew the Steady player keeps about six times as much. The six people they hire save them about half an in-game hour a day, because one person can look after 48 plants and still bring most of the orders. Growers are the worst: one costs $1,000 a week and tends 12 plants a shift, which grow about 230 g a week, worth about $2,300 on the street if there's somebody to buy it.

Each kind of worker on its own, money kept over eleven months:

| Who they hire | Steady | Hustler | Grower |
| --- | --- | --- | --- |
| Nobody | $149,000 | $218,000 | $77,000 |
| Trimmers only | $149,000 (never needs one) | $163,000 | $70,000 |
| Runners only | $65,000 | $81,000 | $38,000 |
| Growers only | $60,000 | $26,000 | $7,000 |
| All three | $24,000 | $25,000 | $9,000 |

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

**On its own it isn't enough.** Hiring is free, so a player on $1 wages simply replaces whoever leaves: in the long game the Steady player went through 54 people and kept $114,000, more than with today's rules. So hiring has to cost something. A week's wage in advance, at the wage they ask, brings that down to $70,000, about what hiring runners at full pay leaves. Making people wait two weeks for somebody new did almost nothing. **I'd do both: the three rules, and the first week up front.**

The issue's other three points don't move money much, and I agree with its own suggestions: no practice and no mistakes without work, nobody left standing after a new name at 0%, and a new shift hour that starts tomorrow.

## The laundromat comes too late

`DT_FrontTypes` asks $9,000 of clean money. A new player's clean money is the cash they can bank without questions, $1,200 a month of Cover (`DT_MoneyRules`). At that pace the $9,000 alone takes seven and a half months. They don't even bank that much, because there's little spare cash in the first five: the Careful player has only about $1,600 banked by day 154. So none of them gets there in eleven months. Meanwhile the Careful player's jar holds $42,000 they can't explain.

| First front on day (real hours) | Careful | Steady | Hustler | Grower | Casual |
| --- | --- | --- | --- | --- | --- |
| As it stands | never | never | never | never | never |
| $1,500 down, [the front design's](../fronts.md) terms | 142 (114 h) | 184 (147 h) | 163 (130 h) | 156 (125 h) | 160 (128 h) |
| Those terms and $3,000 of Cover a month | 100 (80 h) | 121 (97 h) | 142 (114 h) | 90 (72 h) | 111 (88 h) |
| And the quicker start above | 79 (63 h) | 104 (83 h) | 83 (66 h) | 72 (58 h) | 83 (66 h) |

The economy design hopes for 40 to 55 real hours. Even all of it together lands at 58 to 83. These days lean on a guess: that a player still saving for a car or a bigger room banks at most a quarter of the week's sales. With $3,000 of Cover, somebody who puts every spare dollar in the bank gets the front two to eight weeks sooner, and pays for it in sales: the Careful player sells less than half as much, the Steady player a quarter less. On the terms alone it saves two or three weeks, and the Hustler nothing. The $9,000 price stays out of reach either way.

**Once it's open it fits.** A laundromat leaves about $880 a week clean with three visits, though on terms half of it goes to Lorna for about the first 15 weeks. That's a quarter of the Careful player's $3,300 week, inside the 20 to 30% the economy design aims at. It's a tenth of the Steady player's week, so later rungs need bigger fronts.

**Lever:** the terms first, then `BaseCoverPerMonthUSD` from $1,200 to $3,000.

**Two things to fix in the money code when stage 3 is built.** Clean pay from a front goes into the bank and also raises Cover, so each clean dollar lets one more street dollar be banked without questions. And if the seller takes half, her half shouldn't count as the player's income.

## Who gets caught, and how

- **Careless** is arrested on day 20 and four or five times in all, and spends 133 days inside. The game does punish carelessness.
- **Steady, Hustler and Casual** are nearly always arrested in the end, first between day 54 and day 103, from selling to the undercover officer or from a stop on the road. They lose 3 to 14 days.
- **Careful and Grower**, who never sell to strangers who ask too much, are hardly ever arrested, in 2% of playthroughs at most.
- **Searches hardly happen.** Careless is searched, and the Hustler in 8% of playthroughs. Nobody else. The case against a 48-plant grow passes 100 points and sits there, because a search warrant needs 50 points tied to one address. Power and smell never add up to that, however big the grow is: `PowerBillSpike` counts the same for a bill a little over normal as for one ten times over, and splitting plants between addresses splits the evidence.

**Lever:** make power and smell evidence grow with the size of the grow. A crude version (bigger `StrengthPerUnit` in `DT_CaseFeeds`, bigger `MaxStrength` in `DT_CaseEvidence`) got every Steady player searched and left them nothing, so the lever works and that setting is far too strong. Something near a third of it is my guess for a first try.

## Which systems matter

Each system switched off in turn: sales, and money kept after costs, over 16 playthroughs.

<!-- made by Tools/long-game.sh: off -->
| Switched off | Careful | Steady | Hustler | Grower | Careless | Casual |
| --- | --- | --- | --- | --- | --- | --- |
| Nothing: the tables as they stand | $117,688 / $53,619 | $209,834 / $23,983 | $336,122 / $25,409 | $163,751 / $9,192 | $10,786 / -$581 | $81,515 / $19,641 |
| Skills | $118,615 / $52,868 | $220,100 / $26,482 | $299,560 / $15,741 | $163,258 / $7,679 | $9,924 / -$821 | $82,908 / $17,982 |
| Referrals | $57,466 / $21,031 | $82,004 / $12,577 | $92,874 / $7,077 | $60,994 / $5,107 | $11,539 / -$547 | $53,279 / $20,074 |
| Strangers shopping around | $133,113 / $50,467 | $163,458 / $31,960 | $181,099 / $9,078 | $194,672 / $7,939 | $7,221 / -$3,926 | $89,208 / $7,498 |
| Rival crews | $116,257 / $54,538 | $223,679 / $48,280 | $379,195 / $68,411 | $171,481 / $9,575 | $10,786 / -$581 | $82,621 / $24,163 |
| The case file | $116,553 / $46,530 | $273,227 / $34,916 | $431,259 / $45,692 | $172,623 / $8,331 | $52,911 / $2,304 | $92,227 / $21,172 |
| Heat | $122,780 / $50,397 | $217,096 / $33,053 | $389,514 / $31,289 | $181,741 / $6,708 | $13,446 / $455 | $85,691 / $24,910 |
| Fronts | $117,688 / $53,619 | $209,834 / $23,983 | $336,122 / $25,409 | $163,751 / $9,192 | $10,786 / -$581 | $81,515 / $19,641 |
| Crew | $119,714 / $77,966 | $229,177 / $149,179 | $415,000 / $218,273 | $260,899 / $77,031 | $10,786 / -$581 | $84,614 / $37,926 |
| Off-map buyers | $117,688 / $53,619 | $200,267 / $16,863 | $321,326 / $9,700 | $100,977 / $4,966 | $10,786 / -$581 | $81,515 / $19,641 |
| Grades | $80,903 / $14,501 | $109,909 / $4,651 | $157,176 / $5,447 | $77,129 / $3,916 | $9,675 / -$904 | $68,185 / $5,499 |
| Honest day work | $273 / -$60 | $274 / -$60 | $274 / -$60 | $273 / -$60 | $325 / -$60 | $274 / -$60 |
<!-- end: off -->

- **Referrals and grades carry the economy.** Without referrals sales drop by a third to nearly three quarters for everyone but Careless. Without grades they drop by a tenth to a half. Keep both.
- **Skills hardly show in the money.** Only the Hustler sells noticeably less without them (11%). Only Charm changes a price, and the rest give information or comfort. A player may ask what level 8 Horticulture got them.
- **Fronts do nothing yet,** because nobody reaches one.
- **Rivals cost the Steady and Hustler players money** ($24,000 to $43,000) and leave small players alone. That's as designed.
- **Off-map buyers matter to the Grower,** and to nobody else.
- **Honest day work is what keeps the first month alive.** The debt to the Plumber, the rent and the next ounce all fall due before the first crop on day 27. The design only has day work for the week before court.

**Lever for the first month:** let day work (`OddJob` in `DT_DefenseWork`, $70 a day) be there from the start, or push the Plumber's due date past the first harvest.

## Every lever, for the Steady player

<!-- made by Tools/long-game.sh: levers -->
| Try | First $1,000 | On the road | Supplier | First front | Kept after costs | In the bank | Ever searched |
| --- | --- | --- | --- | --- | --- | --- | --- |
| The tables as they stand | 36 (29 h) | 83 (66 h) | 92 (74 h) | never | $23,983 | $6,056 | 0% |
| The first front for $1500 down | 36 (29 h) | 83 (66 h) | 92 (74 h) | 184 (147 h) | $25,302 | $10,066 | 0% |
| Cover of $3000 a month | 36 (29 h) | 83 (66 h) | 92 (74 h) | 282 (226 h) | $21,715 | $6,653 | 0% |
| Both of those together | 36 (29 h) | 83 (66 h) | 92 (74 h) | 121 (97 h) | $24,756 | $12,944 | 0% |
| Word travels twice as fast | 29 (23 h) | 85 (68 h) | 113 (90 h) | never | $25,005 | $6,320 | 6% |
| The house for $1000 | 36 (29 h) | 83 (66 h) | 92 (74 h) | never | $30,561 | $6,670 | 0% |
| Power bills and smell say more | 37 (29 h) | 116 (93 h) | 197 (158 h) | never | -$574 | $344 | 100% |
| The Plumber's ounce for $120 | 29 (23 h) | 70 (56 h) | 82 (65 h) | never | $29,610 | $6,879 | 0% |
| The car for $800 | 36 (29 h) | 77 (62 h) | 96 (76 h) | never | $23,097 | $6,091 | 6% |
| Ounce $120 and car $800 and faster word | 22 (18 h) | 58 (46 h) | 64 (51 h) | never | $25,024 | $7,026 | 0% |
| That start with the front on terms and $3000 of Cover | 22 (18 h) | 58 (46 h) | 64 (51 h) | 104 (83 h) | $24,507 | $15,096 | 0% |
| Runners but no growers or trimmers | 36 (29 h) | 83 (66 h) | 92 (74 h) | never | $64,977 | $6,039 | 0% |
| Crew on $1 a shift | 36 (29 h) | 83 (66 h) | 92 (74 h) | never | $86,395 | $5,211 | 0% |
| Prices 40% up | 83 (66 h) | never | never | never | -$2,736 | $0 | 0% |
| Off-map ceiling $5000 | 36 (29 h) | 83 (66 h) | 92 (74 h) | never | $21,059 | $6,056 | 0% |
| Off-map ceiling $80000 | 36 (29 h) | 83 (66 h) | 92 (74 h) | never | $25,195 | $6,056 | 0% |
| Prices 10% down | 43 (34 h) | 97 (78 h) | 127 (102 h) | never | $16,071 | $5,149 | 6% |
| Prices 15% up | 51 (41 h) | 103 (82 h) | 148 (118 h) | never | $8,302 | $4,188 | 6% |
| Plants take three times as long | 36 (29 h) | 83 (66 h) | 92 (74 h) | never | $18,257 | $5,390 | 0% |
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

Most guesses are rows in `Tools/balance/long-game.csv` marked *Stand-in*, and can be changed there. A few rules about how these players behave are in `Tools/balance/LongGame.cpp` itself: a day of honest work leaves 40% of the day, nobody buys a car before 8 customers and a full first tent, nobody walks a delivery while they hear police are asking about them, and a trip to the truck stop needs 112 g to spare.

**Left out:** the bike, cooked products, breeding your own strains, renting out property, friends playing together, and anything a player does for fun. The electricity bill is worked out by this tool, because the selling code can't charge by the unit yet.

**Checked:** every playthrough's money adds up to the cent, and the same seed gives the same answer twice. `bash Tools/long-game.sh --quick` checks both, and GitHub runs it.
