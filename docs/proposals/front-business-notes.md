# Running a front business: working notes

**Status: paused on 22 December 2026, not finished.** The one-room demo comes first, so this waits until version one is playable. These are notes to pick the work up from, not the design. The finished design replaces this page. "I" is Claude.

**Done:** reading the rules, the money code and the town, crew and rival designs; checking the money numbers below against the real code; research.
**Not done:** everything else on this page is a proposal. No design page, data table or script exists yet, and the numbers under "The plan" haven't been simulated.

**Next step:** write the tables, then a script that plays twelve weeks of running the laundromat, tune the numbers with it, then write the design page around what it shows. Merge `main` first, and look at the money code again: it was under review when this stopped, so build on it and don't edit it.

All of this belongs to stage 3 or later. Nothing here is for the one-room demo.

## The idea in short

The front pays you in what crime can't: calm, news, and a true answer when Mom asks what you do. You drop by, you never clock in.

The line that teaches it: **a full shop can't hide anything, and neither can an empty one.** The better the laundromat does, the less it needs your dirty money.

## What the real money code does

Checked by running the laundering model with the laundromat's row in [Data/Money](../../Data/README.md): 24 machines, 98 hours a week. "Room" is how much cash the books can take without looking wrong. "Clean money" is what reaches the bank after costs and tax.

| How busy (of $3,300) | Real sales | Room | Clean money, no cash added | Clean money, room filled |
| --- | --- | --- | --- | --- |
| Empty | $0 | $0 | −$1,000 | −$1,000 |
| 40% | $1,320 | $462 | −$10 | $236 |
| 50% | $1,650 | $577 | $166 | $469 |
| 60% | $1,980 | $693 | $340 | $703 |
| 70% | $2,310 | $808 | $513 | $937 |
| 74%, the peak | $2,444 | $856 | $583 | $1,032 |
| 80% | $2,640 | $660 | $686 | $1,032 |
| 90% | $2,970 | $330 | $859 | $1,032 |
| 100% | $3,300 | $0 | $1,032 | $1,032 |

- From 74% to 100% full, honest and dishonest weeks end at the same $1,032. A full, honest laundromat earns exactly as much as a half-lying one and needs no dirty cash. The theme is already true in the code.
- At the peak, filling the room takes $214 of extra supplies and adds $449, so about half of the cash survives.
- The laundromat breaks even at about $1,333 of real sales a week.
- With 36 machines, the peak is $3,667 of real sales with $1,283 of room: $1,899 clean, against $1,225 with no cash added.
- Reporting 1.5 times the room sends the "doesn't add up" signal at size 0.13. Three times the room sends 0.52, about 10 evidence, which is enough to open a case.
- Audits together never count for more than 30 evidence, and probable cause is 50, so the front alone can't get you arrested. Two bad weeks in a row make two separate items, because the books close exactly seven days apart. (Read in the case model, not run.)

The program that printed this is [at the bottom](#the-program-behind-the-numbers).

## The plan

### Four things you can see

What makes takings believable is what a visitor can count: the hours on the door, the machines that work, the soap on the supply shelf, and the people in the chairs. Bags on the drop-off shelf are the customers an onlooker doesn't count. A framed "best week" on the wall shows the most the shop could ever make.

### The soap nobody used

The best idea so far, and the one to build the page around. A laundromat's supplies are 25% of its sales, so **one box of soap costs $25 and covers $100 of takings.** To write money that wasn't earned, you have to buy soap for customers who don't exist. About nine boxes a week cover the most this shop can hide.

The boxes are real. They come on Monday's truck, and the ones nobody used pile up in the back room, where the investigator can see them. The bigger the lie, the bigger the pile. You get rid of it by putting boxes on a "TAKE ONE" table by the door, about four at a visit, and the neighborhood likes you for it.

### Rules that keep it fun

- Drop by, never clock in. At most 5% of a week's play (17 of 336 real minutes), planned at about 11.
- Nothing is lost by staying away, and customers never wait for the player.
- No chore is worth doing twice in a day. Each has a hands-on version, a person who'll do it, and a point where the player stops doing it.
- One decision a week that matters, and something new on each visit.
- It visibly gets better, and what it pays for your time has a ceiling.
- Cut on purpose: a cashier minigame, stocking shelves, a price for every item, satisfaction bars, and rotas before Update 2.

### People

- **Lorna Bright**, about 71, the previous owner. She sells it to you and stays on as stage 3's attendant. She doesn't know what you do and never lies. On Monday she reads the book and says what she thinks of last week's number, which is the hint system until the Bookkeeping skill shows the line itself at level 4.
- **Customers** come by the hour, busiest in the evenings and at weekends, about $11 a visit, so about 300 visits in a full week. The count is worked out once per in-game hour, and the bodies in the chairs are only its picture. A visit holds two machines for two hours. Shares of a week: Monday 12%, Tuesday 11%, Wednesday 11%, Thursday 12%, Friday 14%, Saturday 19%, Sunday 21%, busiest from 5 to 9 pm on weekdays and 10 am to 2 pm at weekends.
- **Six regular faces** who come at the same day and hour every week, all adults, each with a line of news and a reason to know next week early: a night nurse, a bus driver, the Towers' caretaker, a market cook, a night student, and a choir's robes on Saturday (who take the spare soap).

### How a shop fills up

**Word** (what the town says about the place) starts at 40% and moves about a quarter of the way each week toward a target set by **Care** (how clean and working it is). Lorna alone holds Care near 50. Mopping adds about 25 and clearing lint about 10, and both fade by about 12 a day. Customers who find no working machine at a busy hour lower the target.

What to tune for: never coming settles near 50% full with a small profit and no debt; three visits a week reaches about 75% in five weeks. A first guess at the target is 50 plus 1.1 times whatever Care is above 50.

Nine of the 24 machines are broken when you buy, so what holds you back moves from care, to machines, to size. A quick test of the hourly customers above (400 weeks each) shows it working:

| People who want to come | With 15 machines working | With 24 | With 36 |
| --- | --- | --- | --- |
| 60% of a full week | 55% served, 7% find no machine | 59%, 0% | 60%, 0% |
| 75% | 66%, 13% | 74%, 1% | 75%, 0% |
| 100% | 79%, 22% | 95%, 5% | 100%, 0% |
| 130%, after upgrades | 90%, 31% | 116%, 10% | 128%, 2% |

Lorna gets new faults fixed within the week, out of the fixed costs. The nine old ones wait for you, one or two at a visit.

Weeks differ: the boiler is out at the Towers, it rains, there's a heatwave, it's payday, the street is dug up, a stomach bug goes round. You hear about next week if you drop by, which tells you how much to order.

### What your hands do

| Job | Time | Notes |
| --- | --- | --- |
| Mop | 25 s | The biggest help to Care |
| Clear the lint | 15 s | |
| Fix a machine | 30 to 40 s | A blocked drain, a jammed coin slot or a slipped belt. Or pay and wait. What you pull out is the surprise: a sock, a ring to give back, somebody's letter. Finds don't repeat until they run out. |
| The coin run | 20 s, once a week | Later it's also how you find an attendant's skimming |
| Fold a sheet with somebody | 25 s | Three folds, three lines of talk: calm and news. The investigator's scene uses the same fold, so the scariest scene here reuses the coziest one. Four sheet models, no cloth simulation. |
| Fill the "TAKE ONE" table | 15 s | Up to four boxes of soap |
| The Sunday page | about 2 min, once a week | Write last week's number, put that cash in the till, and choose how many boxes to order for next week. If you don't come, only real sales are written. |

On Monday Lorna's words say how far you went: "about what I counted" for an honest page, "must have been the evenings" at the very edge, "I was here, love. It wasn't that week" past it, and nothing at all, only the kettle, far past it.

Upgrades: a change machine, a drop-off shelf, a card reader (more customers, but fewer of them uncounted), and machines 25 to 36. Late opening waits for Update 2's shifts.

### The investigator's visit

Mr. Ledbetter comes by, from the **Office of Small Takings**, an invented office. (A web search found nothing by that name. The first idea, "State Receipts Office", was one word from [Victoria's real State Revenue Office](https://sro.vic.gov.au/about-us/our-organisation/about-state-revenue-office), so it's out.) They always bring a load of washing, so the visit lasts exactly one wash, about 3 real minutes.

1. They look round in an order you can learn: the door, the machines, the supply shelf, the chairs, last week's page. Anything illegal kept in the back is in plain view.
2. Then the sheet: three folds, and with each one they step closer and ask a question. One goes to Lorna, who answers honestly.
3. The outcome comes from the book's numbers, not from dice. The model's signal is held until then and passed on at its size × (1 − 0.2 for each good answer + 0.2 for each lie the room gives away). Staying silent or staying away changes nothing. Only a lie makes it worse. A true answer, from you or from Lorna, helps or does nothing.

The first visit is in week 2, is always routine, can't hurt you and teaches the order. Routine visits come about every 8 weeks. When the books don't add up, a letter comes first and the visit about 3 days later. There's never more than one visit in two weeks, and it covers every page since the last. A card is left behind: "In order" or "Noted". Off duty, the investigator becomes a regular if the place is good.

In co-op, the name on the licence answers and folds while a friend goes ahead and fixes things.

For every other front: the investigator always buys something, and the visit lasts as long as what they bought.

It stays at the model's four numbers (hours, machines, supplies, customers) and never shows how a real audit works, as the [content rules](../content-rules.md) ask.

## Gaps in the current rules

1. **The first front is out of reach.** It costs $9,000 clean while believable income is $1,200 a month, about 7.5 months of saving. Recommended: Lorna sells it over time, about $1,500 down and the rest as the front's debt, which the books already repay first. Needs a small change to how a front is bought. The economy design wants the first front at about five times the first $1,000, which is 40 to 55 real hours, or days 50 to 69. $1,500 is 37 days of believable income, so it fits, and $9,000 can't.
2. **Longer hours are free.** Keep the hours fixed until Update 2's shifts give them a wage.
3. **Broken machines don't count.** The model needs a number of machines out of order each week.
4. **Two prices for a second front.** `DT_Unlocks` says $15,000 whatever the type; it should come from the type's own row.
5. **Uncounted trade is one number for every laundromat.** The drop-off shelf and card reader need each front to keep its own.
6. **The weak spot's line** in `DT_WeakSpots` says the laundromat has six machines. The front has 24.

## Later parts

- **Update 2:** a rota of 7 days by 2 shifts, sick days, bills split out, a bookkeeper who does the page, and skimming you find on the coin run. From [the crew design](../crew.md): an attendant is $120 a shift and covers 8 hours, so 98 hours needs $1,470 a week of wages, more than the whole $1,000 of fixed costs. In stage 3 Lorna works about 5 shifts.
- **Nail salon:** an appointment book, tips nobody can count, steady hands, gossip.
- **Food truck:** it moves, has a low ceiling, stock anyone can count, and a lunch rush.
- **Car wash:** big takings, weather, a queue of witnesses, and the fake bills Tobes mentions in the demo.
- One line each for the corner store, bar, garage and car lot. Their numbers go in a table with the front types' columns plus a release, so rows can move over later. Weekly sales are the economy design's; the rest are first guesses nobody has run:

| Front | Sales a week | Supplies | Uncounted trade | Fixed costs a week | What that makes it |
| --- | --- | --- | --- | --- | --- |
| Food truck | $2,000 | 32% | 10% | $900 | Cheap and honest: little to hide behind |
| Nail salon | $3,000 | 10% | 45% | $1,500 | The best place to hide, and everyone talks |
| Corner store | $8,000 | 65% | 15% | $1,900 | Thin, steady, useful for other reasons |
| Custom garage | $8,000 | 35% | 30% | $3,600 | Few customers, big bills |
| Car wash | $17,000 | 15% | 20% | $13,900 | About 3% left in a full week. Rain ruins it. |
| Bar | $20,000 | 28% | 25% | $12,000 | Late nights and licenses |
| Used car lot | $30,000 | 80% | 5% | $5,000 | Big tickets somebody has to report |

## Smallest version

About 3 build weeks on top of the 1 week the roadmap already gives the room:

- About 2 weeks: customers by the hour, Lorna, the mop, one repair, the Sunday page with its order, the books that already exist, and the letter and visit as text.
- About 1 week: the visit as a scene.

Stage 3 has only 2 to 8 weeks left for the car, front, residents, co-op, saves and character creation, so this fits only if demo version 5 moves to stage 4, as [the town design](../world/README.md) suggests.

## Files still to make

- The design page, and a floor plan of the laundromat (12 × 15 m) with the investigator's route.
- A folder of tables for fronts: rules, hourly customers, chores, faults, week events, lines, upgrades, the visit, and the later fronts.
- A script that runs the books through the game's own money code, by way of a small C++ program, so its numbers can't drift from the game's. It plays twelve weeks for six owners (never comes, only Sundays, three visits, every day, greedy, honest) and checks: attention at most 5%; never coming never goes into debt; three visits pay at least 3 times never coming; every day pays under 1.25 times three visits; reporting at the line never brings a letter; the front alone can't reach probable cause; a visit lasts 2 to 4 minutes; the best week is 60 to 85% full.
- Links and changes in the roadmap, the town, progression and crew pages, the data docs, the repository checks and the changelog.

**Decisions to put to the developer,** each with my pick in place until they say otherwise (N is a free letter for numbering them): Lorna's terms for the first front (yes), whether Lorna ever finds out (yes, one scene late in stage 3), the visit as text before it's a scene (yes), one office for every visit in stage 3 (yes), and a second front priced by its own row (yes).

## Sources

- [PC Gamer on Schedule I's laundering](https://www.pcgamer.com/games/sim/schedule-1-money-laundering): a laundromat costs $4,000 and washes $2,000 a day from a desk in the back room. Ours should be a place, not a box.
- [American Coin-Op, April 2026 reader poll](https://americancoinop.com/node/132609): $3.00 is the most common top loader price; 3.8 to 5.1 loads a machine a day; utilities 19.5% of takings.
- [Freakonomics on laundromats](https://freakonomics.com/podcast/laundromats/): 30 to 40 washers, 3 to 3.5 loads a machine a day, lint daily, coins once or twice a week; people come at the same day and time, and many stay to talk.
- [Dojo Business](https://dojobusiness.com/blogs/news/laundromat-daily-customers), weakly sourced: busiest on Sundays, then Saturdays and evenings; $10 to $15 a visit.
- [Vaporlens on Supermarket Simulator's reviews](https://vaporlens.app/app/2670630/supermarket_simulator.md): "too grindy" after about 5 to 10 hours, and slow workers.

## The program behind the numbers

Save it as `room.cpp` outside the repository, then run this from the repository's top folder, with the real path to it:

```
c++ -std=c++20 -I Plugins/FeloniousSim/Source/FeloniousSim/Public -I Plugins/FeloniousSim/Tests /tmp/room.cpp Plugins/FeloniousSim/Source/FeloniousSim/Private/Laundering/LaunderingModel.cpp -o /tmp/room && /tmp/room
```

```cpp
#include "LaunderingData.h"
#include "Laundering/LaunderingModel.h"
#include <cstdio>
using namespace LaunderingSim;
int main(){
  auto D = SimTest::LoadMoneyRules("Data","Standard");
  for (auto& P : D.Problems) std::printf("PROBLEM %s\n", P.c_str());
  auto& S = D.Setup;
  const auto& T = S.FrontTypes[0];
  auto week=[&](FCents Real, FCents Extra, int Machines, int Hours, double Wash)->void{
    FMoney M = NewMoney(S, 7*60); M.Bank = T.Price; int F; BuyFront(M,S,0,F);
    FSignals Sg; FEvents Ev; AdvanceTo(M,S,M.NextBooksMinute,Sg,Ev);
    M.Bank=100000000; M.Salary.clear(); M.Fronts[0].Debt=0; Sg.clear();
    if(Machines>24) BuyMachines(M,S,0,Machines-24);
    if(Hours!=98) SetOpenHours(M,S,0,Hours);
    if(Real>0) RecordRealSales(M,S,0,Real);
    FCents Bank0=M.Bank;
    if(Extra<0){ double cap=double(T.TypicalWeeklySales)*Hours/98.0*Machines/24.0; double r=std::min(cap-Real, Real*0.35); Extra = r>0? (FCents)std::llround(r*0.25):0; }
    if(Extra>0) BuySupplies(M,S,0,Extra);
    auto L=FrontLimit(M,S,0);
    FCents W=(FCents)(L.Room*Wash); if(W>0) PutCashThroughTill(M,S,0,W);
    AdvanceTo(M,S,M.NextBooksMinute,Sg,Ev);
    const FBooks& B=M.Fronts[0].LastWeek;
    std::printf("real %7.0f (%3.0f%%) mach %d hrs %d | room %6.0f extra %5.0f washed %6.0f | profit %6.0f tax %5.0f | bank change %7.0f | signals %zu size %.2f\n",
      Real/100.0, 100.0*Real/T.TypicalWeeklySales, Machines, Hours, L.Room/100.0, Extra/100.0, W/100.0, B.Profit/100.0, B.Tax/100.0, (M.Bank-Bank0)/100.0, Sg.size(), Sg.empty()?0.0f:Sg[0].Size);
  };
  for (int p=0;p<=110;p+=10) week(T.TypicalWeeklySales*p/100,-1,24,98,1.0);
  std::puts("--- straight"); for (int p=30;p<=110;p+=10) week(T.TypicalWeeklySales*p/100,0,24,98,0.0);
  std::puts("--- peak at 24"); week((FCents)(330000/1.35),-1,24,98,1.0); week((FCents)(330000/1.35),0,24,98,0.0);
  std::puts("--- 36 machines"); week((FCents)(495000/1.35),-1,36,98,1.0); week((FCents)(495000/1.35),0,36,98,0.0);
  std::puts("--- 50% over the line"); week((FCents)(330000/1.35),-1,24,98,1.5); week((FCents)(330000/1.35),-1,24,98,3.0);
}
```
