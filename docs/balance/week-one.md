# Version one balance sweep

What each of version one's main numbers does to the first week, for each kind of simulated player. Made by `bash Tools/balance-sweep.sh`, which changes one number at a time on a scratch copy of the tables and plays 100 first weeks per player with the week playthrough test's own code. The real tables are never changed. Tuning is the designer's call: this only shows what a number does.

Tables as of commit `442c5c0`, with uncommitted changes under `Data/`. The interactive page, with every pair of numbers changed together, is at `Saved/Balance/week-one.html` after a run.

**How to read it.** "Rent" cells say in how many of the 100 weeks the rent got paid, and the money left in a typical week (or how short the jar was). "First sale" is the real minutes of play before the first sale in a typical week; sleeping skips time, so a player who goes to bed early gets there in fewer minutes. The targets come from [the demo build order](../one-room-demo.md): the first sale lands 30 to 45 real minutes into play, and a first rent that is tight but payable.

## The players

- **careful**: Checks the plant every hour, keeps the lamp at its best height, weighs every bag exactly and meets hagglers halfway.
- **casual**: Checks every 3 hours, moves the lamp only when it's clearly wrong and stops weighing within 0.2 g.
- **careless**: Checks every 8 hours, hangs the lamp once and forgets it, and rushes the weighing.
- **impatient**: Checks every 2 hours, cuts the plant before it's ripe and goes to bed as soon as there's nothing to do.
- **pushy**: Plays like the careful player but asks $11 a gram and holds the price when a regular haggles.

## The week as the tables stand

| Player | Harvest | Ripe | First sale | Rent | Bad week / good week | Sales | Unsold | Idle | Chores left undone |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| careful | 23.4 g | day 4, 10 p.m. | 44.4 min (day 5) | 100% · $104 left | $104 / $104 | 4 | 2.5 g | 83% | 0% |
| casual | 21 g | day 4, 10 p.m. | 44.4 min (day 5) | 100% · $104 left | $104 / $104 | 4 | 0.8 g | 77% | 8% |
| careless | 9.3 g | day 4, 10 p.m. | 45 min (day 5) | 0% · short $30 | -$33 / -$30 | 1.7 | 2.7 g | 47% | 47% |
| impatient | 22 g | day 4, 10 p.m. | 7.3 min (day 5) | 100% · $104 left | $104 / $104 | 4 | 1.1 g | 60% | 3% |
| pushy | 23.4 g | day 4, 10 p.m. | 44.4 min (day 5) | 100% · $132 left | $55 / $132 | 3.7 | 2.5 g | 84% | 0% |

Rent day ends after about 65.6 real minutes of play for the careful player. The fun check stops at the first rent day or after an hour.

## One number at a time

### Cash in the jar on day 1

The money you start the week with. `Data/Core/DT_GameRules.csv`, `VersionOne`, `StartingCashUSD` (set to the value). Now: **$60**.

- The careful, casual and impatient players pay the rent every time at every value.
- The careless player pays the rent every time at $100 and $120 and never at $0 to $80.
- The pushy player pays the rent every time at $20 to $120 and only sometimes at $0.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| $0 | 100% · $44 left | 100% · $44 left | 0% · short $90 | 100% · $44 left | 79% · $72 left |
| $20 | 100% · $64 left | 100% · $64 left | 0% · short $70 | 100% · $64 left | 97% · $92 left |
| $40 | 100% · $84 left | 100% · $84 left | 0% · short $50 | 100% · $84 left | 97% · $112 left |
| **$60 (now)** | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| $80 | 100% · $124 left | 100% · $124 left | 0% · short $10 | 100% · $124 left | 100% · $152 left |
| $100 | 100% · $144 left | 100% · $144 left | 100% · $10 left | 100% · $144 left | 100% · $172 left |
| $120 | 100% · $164 left | 100% · $164 left | 100% · $30 left | 100% · $164 left | 100% · $192 left |

### Weekly rent

What the landlord takes from the jar at the end of rent day. `Data/Economy/DT_Bills.csv`, `Rent`, `FixedAmountUSD` (set to the value). Now: **$160**.

- The careful, casual and impatient players pay the rent every time at every value.
- The careless player pays the rent every time at $100 and $120 and never at $140 to $220.
- The pushy player pays the rent every time at $100 to $200 and only sometimes at $220.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| $100 | 100% · $164 left | 100% · $164 left | 100% · $30 left | 100% · $164 left | 100% · $192 left |
| $120 | 100% · $144 left | 100% · $144 left | 100% · $10 left | 100% · $144 left | 100% · $172 left |
| $140 | 100% · $124 left | 100% · $124 left | 0% · short $10 | 100% · $124 left | 100% · $152 left |
| **$160 (now)** | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| $180 | 100% · $84 left | 100% · $84 left | 0% · short $50 | 100% · $84 left | 97% · $112 left |
| $200 | 100% · $64 left | 100% · $64 left | 0% · short $70 | 100% · $64 left | 97% · $92 left |
| $220 | 100% · $44 left | 100% · $44 left | 0% · short $90 | 100% · $44 left | 79% · $72 left |

### Your price per gram

The price the phone starts on. Every player but the pushy one keeps it all week. `Data/Core/DT_GameRules.csv`, `VersionOne`, `StartingPricePerGramUSD` (set to the value). Now: **$10**.

- Changes nothing for the pushy player.
- The careful, casual and impatient players pay the rent every time at $7 to $11 and never at $12 and $13.
- The careless player never pays the rent at any value.
- The careful player's first sale is inside the 30 to 45 minute target at $7 to $12.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| $7 | 100% · $48 left | 100% · $48 left | 0% · short $50 | 100% · $48 left | 100% · $132 left |
| $8 | 100% · $68 left | 100% · $68 left | 0% · short $44 | 100% · $68 left | 100% · $132 left |
| $9 | 100% · $90 left | 100% · $90 left | 0% · short $36 | 100% · $90 left | 100% · $132 left |
| **$10 (now)** | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| $11 | 100% · $116 left | 100% · $116 left | 0% · short $24 | 100% · $116 left | 100% · $132 left |
| $12 | 0% · short $20 | 0% · short $20 | 0% · short $20 | 0% · short $20 | 100% · $132 left |
| $13 | 0% · short $57 | 0% · short $57 | 0% · short $57 | 0% · short $57 | 100% · $132 left |

First sale:

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| $7 | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| $8 | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| $9 | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| **$10** | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| $11 | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| $12 | 45 min (day 5) | 45 min (day 5) | 45 min (day 5), 33% none | 7.9 min (day 5) | 44.4 min (day 5) |
| $13 | 45.6 min (day 5) | 45.6 min (day 5) | 45.6 min (day 5), 33% none | 8.5 min (day 5) | 44.4 min (day 5) |

### What the regulars will pay

Each regular's price without haggling and the most they'll go to, both scaled together. `Data/Economy/DT_Customers.csv`, every row, `PaysPerGramUSD`, `HaggleLimitPerGramUSD` (multiplied by the value). Now: **100%**.

- The careful, casual, impatient and pushy players pay the rent every time at 100% to 130% and never at 70% to 90%.
- The careless player never pays the rent at any value.
- The careful player's first sale is inside the 30 to 45 minute target at 90% to 130%.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 70% | 0% · short $68 | 0% · short $68 | 0% · short $68 | 0% · short $68 | 0% · short $100 |
| 80% | 0% · short $66 | 0% · short $66 | 0% · short $66 | 0% · short $66 | 0% · short $61 |
| 90% | 0% · short $31 | 0% · short $31 | 0% · short $31 | 0% · short $31 | 0% · short $61 |
| **100% (now)** | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| 110% | 100% · $110 left | 100% · $110 left | 0% · short $30 | 100% · $110 left | 99% · $132 left |
| 120% | 100% · $110 left | 100% · $110 left | 0% · short $30 | 100% · $110 left | 100% · $132 left |
| 130% | 100% · $110 left | 100% · $110 left | 0% · short $30 | 100% · $110 left | 100% · $132 left |

First sale:

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 70% | 45.6 min (day 5) | 45.6 min (day 5) | 45.6 min (day 5), 33% none | 8.5 min (day 5) | no sale |
| 80% | 45.6 min (day 5) | 45.6 min (day 5) | 45.6 min (day 5), 33% none | 8.5 min (day 5) | 45 min (day 5), 25% none |
| 90% | 45 min (day 5) | 45 min (day 5) | 45 min (day 5), 33% none | 7.9 min (day 5) | 45 min (day 5), 8% none |
| **100%** | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| 110% | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| 120% | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| 130% | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |

### How often the regulars order

How many times a week each regular wants to buy, all scaled together. `Data/Economy/DT_Customers.csv`, every row, `OrdersPerWeek` (multiplied by the value). Now: **100%**.

- The careful, casual and impatient players pay the rent every time at every value.
- The careless player never pays the rent at any value.
- The pushy player pays the rent every time at 100% to 160% and only sometimes at 60% and 80%.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 60% | 100% · $37 left | 100% · $37 left | 0% · short $30 | 100% · $37 left | 91% · $55 left |
| 80% | 100% · $37 left | 100% · $37 left | 0% · short $30 | 100% · $37 left | 91% · $55 left |
| **100% (now)** | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| 120% | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| 140% | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| 160% | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |

### First day anyone texts

No regular texts before this day. Now Lenny starts on day 1, Kai on day 2 and Nadia on day 3. `Data/Economy/DT_Customers.csv`, every row, `FirstDay` (raised to at least the value). Now: **day 1**.

- The careful, casual and impatient players pay the rent every time at every value.
- The careless player never pays the rent at any value.
- The pushy player pays the rent every time at day 1 to day 4 and only sometimes at day 5.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| **day 1 (now)** | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| day 2 | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 97% · $132 left |
| day 3 | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 98% · $132 left |
| day 4 | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| day 5 | 100% · $37 left | 100% · $37 left | 0% · short $30 | 100% · $37 left | 88% · $55 left |

### Most a plant can yield

The dry weight of a perfect Short Notice plant. The starter lamp gives about four fifths of it. `Data/Growing/DT_PlantStrains.csv`, `ShortNotice`, `MaxDryYieldGrams` (set to the value). Now: **28 g**.

- The careful, casual, impatient and pushy players pay the rent every time at 20 g to 40 g and only sometimes at 16 g.
- The careless player pays the rent only sometimes at 32 g to 40 g and never at 16 g to 28 g.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 16 g | 66% · $2 left | 66% · $2 left | 0% · short $65 | 66% · $2 left | 66% · $16 left |
| 20 g | 100% · $37 left | 100% · $37 left | 0% · short $65 | 100% · $37 left | 100% · $55 left |
| 24 g | 100% · $37 left | 100% · $37 left | 0% · short $30 | 100% · $37 left | 100% · $55 left |
| **28 g (now)** | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| 32 g | 100% · $104 left | 100% · $104 left | 66% · $2 left | 100% · $104 left | 100% · $132 left |
| 36 g | 100% · $104 left | 100% · $104 left | 66% · $2 left | 100% · $104 left | 100% · $132 left |
| 40 g | 100% · $104 left | 100% · $104 left | 67% · $2 left | 100% · $104 left | 100% · $132 left |

### How fast plants grow

How many times faster than real life the plant grows. Higher means it ripens sooner. `Data/Growing/DT_PlantRules.csv`, `VersionOne`, `BiologySpeed` (set to the value). Now: **20**.

- The careful and casual players pay the rent every time at every value.
- The careless player pays the rent every time at 28, only sometimes at 14, 22, 24 and 26 and never at 16 to 20.
- The impatient player pays the rent every time at 18 to 28, only sometimes at 14 and never at 16.
- The pushy player pays the rent every time at 18 to 28 and only sometimes at 14 and 16.
- The careful player's first sale is inside the 30 to 45 minute target at 18 to 28.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 14 | 100% · $37 left | 100% · $37 left | 70% · $2 left | 70% · $2 left | 86% · $55 left |
| 16 | 100% · $37 left | 100% · $37 left | 0% · short $30 | 0% · short $30 | 87% · $55 left |
| 18 | 100% · $37 left | 100% · $37 left | 0% · short $30 | 100% · $37 left | 100% · $55 left |
| **20 (now)** | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| 22 | 100% · $37 left | 100% · $37 left | 56% · $2 left | 100% · $104 left | 100% · $55 left |
| 24 | 100% · $104 left | 100% · $37 left | 56% · $2 left | 100% · $104 left | 98% · $132 left |
| 26 | 100% · $104 left | 100% · $104 left | 79% · $37 left | 100% · $104 left | 98% · $132 left |
| 28 | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 98% · $132 left |

First sale:

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 14 | 53.8 min (day 6) | 54.4 min (day 6) | 55 min (day 6) | 7.4 min (day 6) | 53.8 min (day 6) |
| 16 | 53.8 min (day 6) | 53.8 min (day 6) | 54.4 min (day 6) | 7.9 min (day 5) | 53.8 min (day 6) |
| 18 | 44.4 min (day 5) | 44.4 min (day 5) | 45.6 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| **20** | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| 22 | 35.6 min (day 4) | 36.9 min (day 4) | 36.2 min (day 4) | 7.2 min (day 4) | 35.6 min (day 4) |
| 24 | 35 min (day 4) | 35 min (day 4) | 36.2 min (day 4) | 7.2 min (day 4) | 35 min (day 4) |
| 26 | 35 min (day 4) | 35 min (day 4) | 35.6 min (day 4) | 7.2 min (day 4) | 35 min (day 4) |
| 28 | 35 min (day 4) | 35 min (day 4) | 35.6 min (day 4) | 7.2 min (day 4) | 35 min (day 4) |

### Real minutes in a game day

How long one in-game day lasts in real minutes. It changes how long everything feels, not what happens. `Data/Core/DT_GameRules.csv`, `VersionOne`, `RealMinutesPerGameDay` (set to the value). Now: **15 min**.

- The careful, casual, impatient and pushy players pay the rent every time at every value.
- The careless player never pays the rent at any value.
- The careful player's first sale is inside the 30 to 45 minute target at 12 min and 15 min.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 10 min | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| 12 min | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| **15 min (now)** | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| 18 min | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| 20 min | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |
| 25 min | 100% · $104 left | 100% · $104 left | 0% · short $30 | 100% · $104 left | 100% · $132 left |

First sale:

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 10 min | 29.6 min (day 5) | 29.6 min (day 5) | 30 min (day 5) | 4.9 min (day 5) | 29.6 min (day 5) |
| 12 min | 35.5 min (day 5) | 35.5 min (day 5) | 36 min (day 5) | 5.8 min (day 5) | 35.5 min (day 5) |
| **15 min** | 44.4 min (day 5) | 44.4 min (day 5) | 45 min (day 5) | 7.3 min (day 5) | 44.4 min (day 5) |
| 18 min | 53.2 min (day 5) | 53.2 min (day 5) | 54 min (day 5) | 8.8 min (day 5) | 53.2 min (day 5) |
| 20 min | 59.2 min (day 5) | 59.2 min (day 5) | 60 min (day 5) | 9.7 min (day 5) | 59.2 min (day 5) |
| 25 min | 74 min (day 5) | 74 min (day 5) | 75 min (day 5) | 12.2 min (day 5) | 74 min (day 5) |

## Checks

- 1205 settings played, 602,500 weeks in all.
- Disagreements between the systems: 0.
- Every value in `Tools/balance/levers.csv` loads cleanly.
