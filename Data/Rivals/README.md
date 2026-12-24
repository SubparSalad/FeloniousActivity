# Rival data

The tables behind the rival crews and who holds which block. The design, with the reasons and a release for each part, is [docs/design/rivals.md](../../docs/design/rivals.md).

**The rows for stage 3 are built, and switched off until then.** [`RivalModel.h`](../../Plugins/FeloniousSim/Source/FeloniousSim/Public/Rivals/RivalModel.h) reads them ([how it works, in short](../../Plugins/FeloniousSim/README.md#how-the-first-rival-crew-works-in-short)); the rows of later releases are read only by the tools. The switch is the `RivalRules` column of `DT_GameRules`: a row of `DT_TurfRules`, or `None`, which both demo presets have and `python3 Tools/check-data.py` insists on. Version one doesn't import these tables, so they have no Unreal row structs, and this page is the column reference. `python3 Tools/check-data.py` checks the columns, links and design rules, and `python3 Tools/turf.py` plays twelve weeks beside each crew with them.

Every row has a `Release`, the roadmap stage or update that first uses it. A row can only point at rows from the same release or earlier. Money is in dollars, `Percent` columns run from 0 to 100 (a change can be below 0), chances run from 0 to 1, and grudge and respect run from 0 to 100.

## DT_RivalCrews: who they are

| Column | What it means |
| --- | --- |
| `DisplayName`, `BossName`, `BossAge`, `PlayerText` | What the player reads. A boss is 21 or older. |
| `Style` | What kind of problem they are: Quiet, Loud, Supply, Civic or Tax |
| `Place` | Their front, a row of [`DT_Places`](../World/README.md), or None |
| `SignatureMove` | The move they reach for most (`SignatureTimes` in `DT_TurfRules`), a row of `DT_RivalMoves` |
| `MaxStep` | The last step they'll ever take, a row of `DT_RivalSteps` |
| `bSellsProduct`, `Grade`, `PriceFactor` | Whether they sell, the grade, and their price against the usual one (0.80 is 20% cheaper) |
| `Reliability` | How often they turn up on time with the right bag. The player's is about 0.95 with care. |
| `Loudness` | How much noise each sale makes for police. An ordinary player is 0.8 and a careless one 1.6. |
| `StartingCashUSD`, `MarginPercent`, `FixedCostPerWeekUSD`, `TributePercent` | Their books: cash on day 1, what's left of a sale after supplies, people and rent, and what goes to someone above them |
| `TaxPercent` | What they ask for at the Terms step, as a share of your sales on their blocks |
| `Members` | How many people they have, for faces on the street and wages |
| `GrudgeScale` | Multiplies how fast you annoy them |
| `Boldness` | How likely they are to act when they could: half of this, each day |
| `Caution` | The share of their noise they cut while their own case is at reasonable suspicion. They lose half that share of new customers for it. |
| `KeepsWord` | How far a deal can be trusted. At 0.40 a deal lasts about six or seven weeks before they break it; at 0.95, well over a year. |
| `TalkRisk` | The chance a raid on them ends with your name in a statement, if you've had dealings |

## DT_RivalBlocks: where they start

| Column | What it means |
| --- | --- |
| `Crew`, `Block` | A row of `DT_RivalCrews`, and a row of [`DT_Blocks`](../World/README.md) |
| `StartSharePercent` | Their share of the block's customers before you arrive. For a crew that sells nothing, the share of the block's sellers who pay them. |
| `PostedPoints` | People standing there: a street seller counts 1 and a lookout half, the crew design's `TurfPresence` |
| `bHome` | Their home block. A crew with blocks has exactly one. |

## DT_RivalSteps: how trouble climbs

| Column | What it means |
| --- | --- |
| `Order` | 0, 1, 2 and up, with no gap. A crew climbs one at a time. |
| `MinGrudge`, `MinDaysOnStepBefore` | Both must be met to reach the step |
| `LowestRiskZone` | The step only happens in districts at least this risky |
| `PlayerSees`, `YouCan` | What the player gets, and what they can do about it |
| `bHostile` | Whether moves can happen here. The first two steps are only words. |

## DT_RivalMoves: what they do, and you can

| Column | What it means |
| --- | --- |
| `Who` | Rival, Player or Both |
| `MinStep` | The first step it can happen at |
| `Target` | What it goes after |
| `CostUSD`, `LastsDays`, `CooldownDays` | What it costs whoever makes it, how long the effect lasts, and days before the same move again |
| `PriceChangePercent`, `DemandChangePercent`, `ReliabilityChangePercent` | The effect while it lasts: on the price of whoever makes it, on the whole block's demand, and on how reliable the victim looks |
| `SharePointsTaken` | Points of the block's customers that change hands at once |
| `VictimLosesPercent` | Of the victim's unhidden stock and cash, for robberies |
| `VictimEvidence`, `VictimStrength` | Evidence it puts in the victim's case, a row of `DT_CaseEvidence` or `DT_RivalEvidence` |
| `OwnEvidence`, `OwnStrength` | Evidence it leaves against whoever did it. Robbery and violence always leave some. |
| `BlockHeat` | Added to the block's shared heat |
| `StandingIfTraced`, `TraceChance` | The row of `DT_RivalStanding` that applies if the victim works out who it was, and how likely that is |
| `bNeedsSecondKey` | In co-op, a second player has to agree when two or more are online |
| `Counter` | What stops it. Every move has one. |
| `Sign`, `PlayerSees` | What the player notices the day before, and what it looks like when it lands. Every move has both. |

## DT_RivalDeals: ways to make peace

| Column | What it means |
| --- | --- |
| `OfferedBy`, `FromStep` | Who can bring it up, and from which step |
| `MinRespect`, `MaxGrudge` | They only agree inside these |
| `bPaysCrewTax` | Whether you pay the crew's `TaxPercent`. Respect lowers it, to nothing at 80. |
| `ShareCapPercent` | The most of the neighborhood you may hold; 100 is no limit |
| `ShareCapSlackPercent`, `OverCapDays` | How many points over that they let pass, and how many days in a row beyond them break the deal. Sales from before you signed count as no more than the line. The first day brings a warning. |
| `UpfrontUSD`, `LastsDays` | The price of signing, and how long it runs before it's renewed |
| `GrudgeAtSigning`, `GrudgePerDay`, `RespectPerWeek` | How standing changes when it's signed and while it's kept |
| `MeetingsPerWeek` | Chances to be photographed together while the police watch them |
| `BreakGrudge`, `BreakRespect` | What breaking it does |

## DT_RivalStanding: what they remember

`GrudgeChange` and `RespectChange` apply once, when the thing happens. `EveryDays` is for the ones that come back or build up: how many days have to pass before it counts, or counts again. 0 for the rest. `WhoHears` is Crew (only them) or Everyone (every crew, and the street).

## DT_RivalEvidence: new kinds of evidence

The same columns as [DT_CaseEvidence](../Law/DT_CaseEvidence.csv), explained in [CaseModel.h](../../Plugins/FeloniousSim/Source/FeloniousSim/Public/Case/CaseModel.h). A new kind of evidence needs code, so these wait here. When the case file learns one, its row moves to `DT_CaseEvidence` and leaves this table; the data check refuses the same name in both.

## DT_TurfLevels: what a share gets you

| Column | What it means |
| --- | --- |
| `MinSharePercent`, `bNeedsPostedCrew` | The turf share it starts at, and whether somebody has to be posted there |
| `NewCustomersFirstPercent` | Of new customers on the block, how many come to you before they look around |
| `LookoutWarningMinutes` | In-game minutes of warning before a patrol arrives |
| `StreetTaxPercent` | What other sellers there pay you, of their sales |
| `PatrolSharePercent` | How much of the block's patrol attention lands on you |

## DT_TurfRules: one row per release

| Column | What it means |
| --- | --- |
| `SalesWindowDays`, `FadeClock` | Turf counts sales in this many days, in-game or real |
| `ShopAroundPercentPerDay`, `PricePower`, `ReliabilityPower` | Customers who look around each day, and how strongly they weigh price and reliability |
| `ReachStartPercent`, `ReachDays` | How much of the neighborhood has heard of you when you first sell, and the days of selling until everyone has |
| `StartingReliability`, `RememberedVisits` | How reliable people take you for before they know, and how many visits back they judge you by |
| `LoyalTrust` | A named regular who trusts you more than this is on your side: they don't leave, and they show you the crew's text |
| `StrikesToLeave`, `StrikeDays` | Bad days within so many days before a named regular buys elsewhere (never 1, so there's always a warning) |
| `AwayDays`, `SecondChanceDays` | How long they stay away at least, until you're the more reliable one again, and when they try you once more whatever they've heard |
| `PresenceSharePercent`, `PostedPointsForFull` | The most that posted people add to a share, and the points on one block that give all of it |
| `RespectSharePercent` | The most that respect adds to a share |
| `ToleratedSharePercent`, `ToleranceRisePointsPerWeek` | The share a crew puts up with, and how fast it gets used to you once it has noticed you |
| `GrudgePerPointPerDay`, `GrudgeFadePerDay`, `RespectFadePerWeek` | Grudge for each point above that, and how both numbers fade |
| `StepDownGrudge` | How far grudge has to fall below a step's `MinGrudge` before trouble goes back down one. At 0 grudge it always does. |
| `DecisionHour` | When crews decide what to do, in-game |
| `HostileMovesPerWeek`, `PlayersPerExtraMove` | The most a crew does to you in a week, plus one for every this many players online |
| `WarningSignDays`, `QuietMinutesAfterLoading` | Days between a sign and its move (never 0), and how many real minutes a move that is due waits after loading, once |
| `SignatureTimes` | How many times likelier a crew picks its `SignatureMove` than any other |
| `UpkeepPerBlockUSD`, `UpkeepPower` | Weekly cost of the blocks you lead: the price of one, times the count raised to this power |
| `bOneDetective` | Whether the whole town shares one detective, who works the strongest case |
| `CasePerDayAtFullShare` | Case strength a seller would gain a day with every customer in the neighborhood, times their `Loudness`. It goes by share and not by dollars, so a small neighborhood isn't a safe one. |
| `BlockHeatPerThousandSales`, `BlockHeatFadeDays` | Shared heat a block gains for each $1,000 sold there, times the seller's `Loudness`, and how long it takes to fade |
| `CrewRaidCashLossPercent`, `CrewRaidShareLossPercent`, `DroughtDays`, `DroughtPriceRisePercent` | What a raid costs a crew, and what it does to prices |
| `FoldAfterBrokeDays` | Days with no cash before a crew gives up |
