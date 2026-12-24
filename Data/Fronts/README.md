# Front business data

The tables behind running a front: the laundromat's customers, chores, page, soap and visits, and first numbers for the fronts that come after it. The design, with the reasons and the twelve weeks they were tested on, is [docs/design/fronts.md](../../docs/design/fronts.md).

**Switched off until stage 3,** when the laundromat opens. `DT_GameRules` names a row of `DT_FrontVisitRules` in its `FrontVisitRules` column. `None`, as both demo presets say, means there's no shop to run. The rules that read these tables are built and tested ([how they work](../../Plugins/FeloniousSim/README.md#how-running-a-front-works-in-short)), but version one doesn't import them and they have no Unreal row structs yet, so this page is the column reference. `python3 Tools/check-data.py` checks the columns, links and design rules, and `python3 Tools/fronts.py` plays twelve weeks of owning the shop with them.

What a front sells, costs and can hide is not in here. That is `DT_FrontTypes` in [`Data/Money/`](../README.md#money-stage-3-switched-off-in-the-demo), which the money model reads.

Every row has a `Release`, the roadmap stage or update that first uses it. Money is in dollars, `Percent` columns run from 0 to 100, `Share` columns from 0 to 1, and `Seconds` are real seconds. After changing a number, run `python3 Tools/fronts.py --write` so the tables on the design page follow.

## DT_FrontRules: how one kind of front runs

One row per front type, with the same name as its row in `DT_FrontTypes` or `DT_FrontPlans`.

| Column | What it means |
| --- | --- |
| `SpendPerVisitUSD`, `MachinesPerVisit`, `HoursPerVisit` | What one customer pays, and how many machines they hold for how many in-game hours |
| `StartWordPercent` | How many people want to come on the day you buy it, as a share of a full week |
| `WordMoveShare` | How much of the gap between that number and what the shop deserves closes each week |
| `WordUntendedPercent` | What the shop deserves with nobody but the attendant looking after it |
| `WordPerCare` | Points added for each point of care above `AttendantCare`, averaged over the week |
| `WordLostPerWalkout`, `WordPerTableBox` | Points lost for each percent of customers who found no machine, and won for each free box of soap taken |
| `AttendantCare`, `CareFadePerDay` | How well kept the attendant leaves the place alone, and how fast your work wears off, both out of 100 |
| `BrokenAtStart`, `NewFaultsPerWeek`, `AttendantFixDays` | Machines dead when you buy it, new faults in a week, and days until the attendant has a new one fixed without you |
| `BoxPriceUSD`, `MostBoxesAnOrder` | One box of supplies, and the most one delivery brings. What a box can support in takings follows from `SupplyCostPercent` in `DT_FrontTypes`. |
| `TableBoxes`, `TableTakenPerDay` | How many boxes the TAKE ONE table holds, and how many go in a day |
| `EdgeFromShare` | From this share of what the week can hide, the attendant's words change from easy to unsure |
| `FarOverFromShare` | From this many times the line, she stops talking about it |
| `DownPaymentUSD`, `SellerSharePercent`, `OffPerOldMachineUSD` | The seller's terms: what you pay first, their part of what each week leaves after tax, and what comes off for each old machine you bring back |
| `ExtraHourCostUSD` | What each opening hour past the front's standard hours costs. It's the attendant's wage with payroll tax, so change it when those change. |
| `WalkThereSeconds` | The walk from home, one way |

## DT_FrontHours: when people come

| Column | What it means |
| --- | --- |
| `FrontType`, `Hour` | One row for each hour of the day, 0 to 23 |
| `MondayPercent` to `SundayPercent` | The part of a full week's customers who come in that hour. The hours the door is open ([`DT_Places`](../World/README.md)) add up to 100. The hours it's shut hold what staying open would add. |

## DT_FrontChores: what your hands do

| Column | What it means |
| --- | --- |
| `Seconds` | How long the hands-on version takes |
| `TimesAWeek` | The most often it's worth doing: 1 or once a day at most |
| `CarePoints`, `FixesMachines`, `BoxesGivenAway`, `bCalms` | What it does: care points added, machines fixed, boxes moved to the table, and whether it calms the player down |
| `PartsUSD` | What doing it costs |
| `FindsIn`, `FindPercent` | Where something can turn up while you do it (`FoundIn` in `DT_FrontFinds`), and how often. `None` and 0 when nothing does. |
| `Does`, `PlayerText` | What it's for, in the design's words and in the player's |
| `WhoElseDoesIt`, `StopsWhen` | Who does it if you don't, and when you can stop. Never blank. |

## DT_FrontFaults: what breaks

| Column | What it means |
| --- | --- |
| `Weight` | How common it is beside the others |
| `Seconds`, `PartUSD` | Fixing it yourself |
| `RepairmanUSD`, `RepairmanDays` | Having it fixed. Always dearer than the part. |
| `bHoldsFind` | Whether something from `DT_FrontFinds` is inside |
| `WhatYouSee`, `WhatYouDo` | The clue and the fix |

## DT_FrontFinds: what's inside

| Column | What it means |
| --- | --- |
| `FoundIn` | Drain, Dryer, CoinSlot or Pocket |
| `Regular` | Whose it is, a row of `DT_FrontRegulars`, or None |
| `WordIfReturned`, `CashIfKeptUSD` | What giving it back does for the shop's name, in points, and what keeping it is worth |
| `FindText`, `ReturnText` | What the player reads. `ReturnText` is blank when there's nobody to give it to. |
| `bRepeats` | It can turn up again once everything else in the same place has. Everything else turns up once. |
| `Needs` | `Pressers`: only once the rival crew knows your name. `None`: from the start. |

## DT_FrontRegulars: who you get to know

| Column | What it means |
| --- | --- |
| `Age` | 21 or older |
| `DayOfWeek`, `Hour` | When they come, every week. No two at the same hour. |
| `Basket` | What's in the bag |
| `HearsAbout` | The week they hear about first, a row of `DT_FrontWeeks` that names them back |
| `FoldOne`, `FoldTwo`, `FoldThree` | What they say on each fold of a sheet. The last one is the news. |

## DT_FrontWeeks: what a week brings

| Column | What it means |
| --- | --- |
| `Weight` | How often it comes up. The rows add up to 100, so it reads as a percentage. |
| `VisitsPercent` | Customers that week, where 100 is as usual. The average over all rows stays between 95 and 105. |
| `HeardFrom`, `HeardLine` | Who tells you the week before, or None for the radio, and the words. `Ordinary` has none. |
| `RoomLooks` | What you see when you walk in |

## DT_FrontLines: what they say

| Column | What it means |
| --- | --- |
| `Speaker` | Lorna, Letter or Ledbetter. Each `Moment` belongs to one of them. |
| `Moment` | When it's said. Lorna's Monday words are `HonestQuiet`, `HonestBusy`, `Under`, `Edge`, `Over`, `FarOver` and `NoPage`. |
| `Line` | The words |

## DT_FrontVisitRules: when the investigator comes

| Column | What it means |
| --- | --- |
| `OfficeName`, `VisitorName` | Both invented |
| `FirstVisitWeek`, `RoutineEveryWeeks` | The visit that teaches you the round, and how often he looks in after that |
| `LetterAfterDays`, `VisitAfterLetterDays`, `LeastWeeksBetween` | After a page that didn't add up: days to the letter, days from letter to visit (never 0), and the least time between two visits |
| `VisitHour` | When he comes in, on the day the letter says. The shop has to be open. |
| `QuestionsToYou`, `QuestionsToAttendant` | How many he asks each of you |
| `GoodAnswerShare`, `CaughtLieShare` | How much smaller each good answer makes what he writes down, and how much bigger each story the room gives away does |
| `SparePileBoxes`, `ChairsBusyFrom`, `BusyWeekPercent` | What counts as a small pile, as people in the chairs, and as a busy week |

## DT_FrontVisit: his way round

| Column | What it means |
| --- | --- |
| `Order` | 1, 2, 3 and up, with no gap. It never changes, so it can be learned. |
| `Reads` | What he's comparing with your page |
| `WhatHeDoes`, `WhatYouCanDo` | The stop, and the player's side of it. Never blank. |

## DT_FrontQuestions: what he asks

| Column | What it means |
| --- | --- |
| `AsksAbout` | He asks about the weakest of these first |
| `AskedOf` | You or Attendant. She never lies, so her rows have no story. |
| `TrueAnswer`, `TrueHelpsWhen` | The truth, and the condition that makes it a good answer. Otherwise it does nothing. |
| `Story`, `StoryHoldsWhen`, `GivenAwayLine` | The other answer, the condition that backs it up, and what gives you away if it doesn't |

### Conditions

What he can see when he asks. A new one needs code, so it's a job for Claude.

| Condition | True when |
| --- | --- |
| `Always`, `Never` | As they say |
| `LateCard` | The card on the door says you open past the standard hours |
| `AllMachinesWork` | Nothing is broken today |
| `NoOldFaults` | Every machine that was dead when you bought it runs |
| `NoSparePile` | No more than `SparePileBoxes` in the back room |
| `TableHasSoap` | There's a box on the TAKE ONE table |
| `ChairsBusy` | At least `ChairsBusyFrom` people are in the shop |
| `BagsOnShelf`, `WeekWasBusy` | Last week was at least `BusyWeekPercent` full. The bags are how it shows in the room. |
| `WeekHadNews` | Last week wasn't `Ordinary` |

## DT_FrontUpgrades: what you can buy for it

| Column | What it means |
| --- | --- |
| `PriceUSD`, `WeeklyCostUSD` | Once, and every week after |
| `VisitsPercentAdded` | More people who want to come |
| `UncountedPointsAdded` | Added to the front's `UncountedTradePercent`. Below 0 for anything that counts sales for somebody else. |
| `Saves`, `AlsoCosts`, `FailsAs` | What it saves, what it costs besides money, and how it fails |

## DT_FrontPlans: the fronts still to come

The columns of `DT_FrontTypes`, with a `Release`. These are first numbers for Update 2, run through the money model but never played. When a front is built, move its row into `Data/Money/DT_FrontTypes.csv` and delete it here. The check refuses a front that's in both.
