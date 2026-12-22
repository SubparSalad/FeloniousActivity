# Version one balance sweep

What each of version one's main numbers does to the first week, for each kind of simulated player. Made by `bash Tools/balance-sweep.sh`, which changes one number at a time on a scratch copy of the tables and plays 100 first weeks per player with the week playthrough test's own code. The real tables are never changed. Tuning is the designer's call: this only shows what a number does.

Tables as of commit `93a0c1b`. The interactive page, with every pair of numbers changed together, is at `Saved/Balance/week-one.html` after a run.

**How to read it.** "Rent" cells say in how many of the 100 weeks the rent got paid, and the money left in a typical week (or how short the jar was). "First sale" is the real minutes of play before the first sale in a typical week, and before the first sale from the player's own harvest when that comes later (the stash jar sells first); sleeping skips time, so a player who goes to bed early gets there in fewer minutes. The targets come from [the demo build order](../one-room-demo.md): the first sale comes on day 1, the first sale from your own harvest lands within 45 real minutes of play, and a first rent that is tight but payable.

## The players

- **careful**: Checks the plant every hour, keeps the lamp at its best height, weighs every bag exactly and meets hagglers halfway.
- **casual**: Checks every 3 hours, moves the lamp only when it's clearly wrong and stops weighing within 0.2 g.
- **careless**: Checks every 8 hours, hangs the lamp once and forgets it, and rushes the weighing.
- **impatient**: Checks every 2 hours, cuts the plant before it's ripe and goes to bed as soon as there's nothing to do.
- **pushy**: Plays like the careful player but asks $11 a gram and holds the price when a regular haggles.

## The week as the tables stand

| Player | Harvest | Ripe | First sale | Rent | Bad week / good week | Sales | Unsold | Idle | Chores left undone |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| careful | 23.4 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 44.4 min (day 5) | 100% · $171 left | $171 / $171 | 5 | 3.5 g | 76% | 0% |
| casual | 20.9 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 44.4 min (day 5) | 100% · $171 left | $171 / $171 | 5 | 2 g | 70% | 8% |
| careless | 11.1 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 44.4 min (day 5) | 100% · $69 left | $37 / $69 | 3 | 2.2 g | 28% | 58% |
| impatient | 22.2 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 15.4 min (day 5) | 100% · $171 left | $171 / $171 | 5 | 2.3 g | 53% | 3% |
| pushy | 23.4 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 44.4 min (day 5) | 99% · $209 left | $132 / $209 | 4.5 | 3.6 g | 75% | 0% |

Rent day ends after about 65.6 real minutes of play for the careful player. The fun check stops at the first rent day or after an hour.

## One number at a time

### Cash in the jar on day 1

The money you start the week with. `Data/Core/DT_GameRules.csv`, `VersionOne`, `StartingCashUSD` (set to the value). Now: **$60**.

- The careful, casual, impatient and pushy players pay the rent every time at every value.
- The careless player pays the rent every time at $40 to $120 and only sometimes at $0 and $20.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| $0 | 100% · $111 left | 100% · $111 left | 74% · $9 left | 100% · $111 left | 97% · $149 left |
| $20 | 100% · $131 left | 100% · $131 left | 74% · $29 left | 100% · $131 left | 99% · $169 left |
| $40 | 100% · $151 left | 100% · $151 left | 100% · $49 left | 100% · $151 left | 99% · $189 left |
| **$60 (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| $80 | 100% · $191 left | 100% · $191 left | 100% · $89 left | 100% · $191 left | 99% · $229 left |
| $100 | 100% · $211 left | 100% · $211 left | 100% · $109 left | 100% · $211 left | 100% · $249 left |
| $120 | 100% · $231 left | 100% · $231 left | 100% · $129 left | 100% · $231 left | 100% · $269 left |

### Weekly rent

What the landlord takes from the jar at the end of rent day. `Data/Economy/DT_Bills.csv`, `Rent`, `FixedAmountUSD` (set to the value). Now: **$160**.

- The careful, casual, impatient and pushy players pay the rent every time at every value.
- The careless player pays the rent every time at $100 to $180 and only sometimes at $200 and $220.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| $100 | 100% · $231 left | 100% · $231 left | 100% · $129 left | 100% · $231 left | 100% · $269 left |
| $120 | 100% · $211 left | 100% · $211 left | 100% · $109 left | 100% · $211 left | 100% · $249 left |
| $140 | 100% · $191 left | 100% · $191 left | 100% · $89 left | 100% · $191 left | 99% · $229 left |
| **$160 (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| $180 | 100% · $151 left | 100% · $151 left | 100% · $49 left | 100% · $151 left | 99% · $189 left |
| $200 | 100% · $131 left | 100% · $131 left | 74% · $29 left | 100% · $131 left | 99% · $169 left |
| $220 | 100% · $111 left | 100% · $111 left | 74% · $9 left | 100% · $111 left | 97% · $149 left |

### Your price per gram

The price the phone starts on, until you change it there. `Data/Core/DT_GameRules.csv`, `VersionOne`, `StartingPricePerGramUSD` (set to the value). Now: **$10**.

- Changes nothing for the pushy player.
- The careful, casual and impatient players pay the rent every time at $7 to $11 and never at $12 and $13.
- The careless player pays the rent every time at $8 to $11, only sometimes at $7 and never at $12 and $13.
- The careful player's first sale comes on day 1 at $7 to $11.
- The careful player's first sale from their own harvest is within 45 real minutes at $7 to $13.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| $7 | 100% · $97 left | 100% · $97 left | 74% · $23 left | 100% · $97 left | 99% · $209 left |
| $8 | 100% · $124 left | 100% · $124 left | 100% · $40 left | 100% · $124 left | 99% · $209 left |
| $9 | 100% · $153 left | 100% · $153 left | 100% · $58 left | 100% · $153 left | 99% · $209 left |
| **$10 (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| $11 | 100% · $186 left | 100% · $186 left | 100% · $77 left | 100% · $186 left | 99% · $209 left |
| $12 | 0% · short $20 | 0% · short $20 | 0% · short $20 | 0% · short $20 | 99% · $209 left |
| $13 | 0% · short $57 | 0% · short $57 | 0% · short $57 | 0% · short $57 | 99% · $209 left |

First sale:

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| $7 | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| $8 | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| $9 | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| **$10** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| $11 | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| $12 | 44.7 min (day 5) | 44.7 min (day 5) | 44.7 min (day 5) | 29.5 min (day 4) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| $13 | 45 min (day 5) | 45 min (day 5) | 45 min (day 5) | 30.2 min (day 4) | 7.5 min (day 1); own harvest 44.4 min (day 5) |

### What the regulars will pay

Each regular's price without haggling and the most they'll go to, both scaled together. `Data/Economy/DT_Customers.csv`, every row, `PaysPerGramUSD`, `HaggleLimitPerGramUSD` (multiplied by the value). Now: **100%**.

- The careful, casual, careless, impatient and pushy players pay the rent every time at 100% to 130% and never at 70% to 90%.
- The careful player's first sale comes on day 1 at 100% to 130%.
- The careful player's first sale from their own harvest is within 45 real minutes at 70% to 130%.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 70% | 0% · short $68 | 0% · short $68 | 0% · short $68 | 0% · short $68 | 0% · short $100 |
| 80% | 0% · short $66 | 0% · short $66 | 0% · short $66 | 0% · short $66 | 0% · short $61 |
| 90% | 0% · short $31 | 0% · short $31 | 0% · short $31 | 0% · short $31 | 0% · short $61 |
| **100% (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 110% | 100% · $180 left | 100% · $180 left | 100% · $75 left | 100% · $180 left | 100% · $209 left |
| 120% | 100% · $180 left | 100% · $180 left | 100% · $75 left | 100% · $180 left | 100% · $209 left |
| 130% | 100% · $180 left | 100% · $180 left | 100% · $75 left | 100% · $180 left | 100% · $209 left |

First sale:

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 70% | 45 min (day 5) | 45 min (day 5) | 45 min (day 5) | 30.2 min (day 4) | no sale |
| 80% | 45 min (day 5) | 45 min (day 5) | 45 min (day 5) | 30.2 min (day 4) | 45 min (day 5), 24% none |
| 90% | 44.7 min (day 5) | 44.7 min (day 5) | 44.7 min (day 5) | 29.5 min (day 4) | 45 min (day 5), 6% none |
| **100%** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| 110% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| 120% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| 130% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |

### How often the regulars order

How many times a week each regular wants to buy, all scaled together. `Data/Economy/DT_Customers.csv`, every row, `OrdersPerWeek` (multiplied by the value). Now: **100%**.

- The careful, casual, careless, impatient and pushy players pay the rent every time at every value.
- The careful player's first sale from their own harvest is within 45 real minutes at 60% to 160%.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 60% | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 100% · $132 left |
| 80% | 100% · $104 left | 100% · $104 left | 100% · $69 left | 100% · $104 left | 100% · $132 left |
| **100% (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 120% | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 100% · $209 left |
| 140% | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 100% · $209 left |
| 160% | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 100% · $209 left |

First sale:

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 60% | 7.5 min (day 1); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 45 min (day 5) |
| 80% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| **100%** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| 120% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| 140% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| 160% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |

### First day anyone texts

No regular texts before this day. Now Lenny starts on day 1, Kai on day 2 and Nadia on day 3. `Data/Economy/DT_Customers.csv`, every row, `FirstDay` (raised to at least the value). Now: **day 1**.

- The careful, casual, careless and impatient players pay the rent every time at every value.
- The pushy player pays the rent every time at day 1 to day 4 and only sometimes at day 5.
- The careful player's first sale comes on day 1 at day 1.
- The careful player's first sale from their own harvest is within 45 real minutes at day 1 to day 5.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| **day 1 (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| day 2 | 100% · $139 left | 100% · $139 left | 100% · $72 left | 100% · $139 left | 100% · $171 left |
| day 3 | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 100% · $132 left |
| day 4 | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 99% · $132 left |
| day 5 | 100% · $37 left | 100% · $37 left | 100% · $37 left | 100% · $37 left | 88% · $55 left |

First sale:

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| **day 1** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| day 2 | 17.5 min (day 2); own harvest 45 min (day 5) | 17.5 min (day 2); own harvest 45 min (day 5) | 17.5 min (day 2); own harvest 45 min (day 5) | 15 min (day 2); own harvest 28.5 min (day 5) | 17.5 min (day 2); own harvest 45 min (day 5) |
| day 3 | 26.2 min (day 3); own harvest 45 min (day 5) | 26.2 min (day 3); own harvest 45 min (day 5) | 26.2 min (day 3); own harvest 45 min (day 5) | 21.2 min (day 3); own harvest 29.7 min (day 5) | 26.2 min (day 3); own harvest 45 min (day 5) |
| day 4 | 35.6 min (day 4); own harvest 45 min (day 5) | 35.6 min (day 4); own harvest 45 min (day 5) | 35.6 min (day 4); own harvest 45 min (day 5) | 28.1 min (day 4); own harvest 36.4 min (day 5) | 35.6 min (day 4); own harvest 45 min (day 5) |
| day 5 | 44.4 min (day 5); own harvest 45 min (day 5) | 44.4 min (day 5); own harvest 45 min (day 5) | 44.4 min (day 5); own harvest 45 min (day 5) | 34.4 min (day 5); own harvest 35 min (day 5) | 44.4 min (day 5); own harvest 45 min (day 5) |

### Latest hour for a first text

A regular's very first text comes before this hour. The later it is, the longer the phone can stay quiet on day 1. `Data/Core/DT_GameRules.csv`, `VersionOne`, `FirstTextBeforeHour` (set to the value). Now: **12 p.m.**

- The careful, casual, careless, impatient and pushy players pay the rent every time at every value.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 11 a.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| **12 p.m. (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 1 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 2 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 3 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 4 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 5 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 6 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |

### Most a plant can yield

The dry weight of a perfect Short Notice plant. The starter lamp gives about four fifths of it. `Data/Growing/DT_PlantStrains.csv`, `ShortNotice`, `MaxDryYieldGrams` (set to the value). Now: **28 g**.

- The careful, casual, careless, impatient and pushy players pay the rent every time at every value.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 16 g | 100% · $69 left | 100% · $69 left | 100% · $2 left | 100% · $69 left | 99% · $93 left |
| 20 g | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 99% · $132 left |
| 24 g | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 99% · $132 left |
| **28 g (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 32 g | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 36 g | 100% · $171 left | 100% · $171 left | 100% · $104 left | 100% · $171 left | 99% · $209 left |
| 40 g | 100% · $171 left | 100% · $171 left | 100% · $104 left | 100% · $171 left | 99% · $209 left |

### How fast plants grow

How many times faster than real life the plant grows. Higher means it ripens sooner. `Data/Growing/DT_PlantRules.csv`, `VersionOne`, `BiologySpeed` (set to the value). Now: **20**.

- The careful, casual, careless, impatient and pushy players pay the rent every time at every value.
- The careful player's first sale from their own harvest is within 45 real minutes at 18 to 28.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 14 | 100% · $104 left | 100% · $104 left | 100% · $69 left | 100% · $104 left | 100% · $132 left |
| 16 | 100% · $104 left | 100% · $104 left | 100% · $69 left | 100% · $104 left | 100% · $132 left |
| 18 | 100% · $104 left | 100% · $104 left | 100% · $69 left | 100% · $104 left | 99% · $132 left |
| **20 (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 22 | 100% · $104 left | 100% · $104 left | 100% · $69 left | 100% · $171 left | 99% · $132 left |
| 24 | 100% · $171 left | 100% · $104 left | 100% · $69 left | 100% · $171 left | 100% · $209 left |
| 26 | 100% · $171 left | 100% · $171 left | 100% · $104 left | 100% · $171 left | 100% · $209 left |
| 28 | 100% · $171 left | 100% · $171 left | 100% · $171 left | 100% · $171 left | 100% · $209 left |

First sale:

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 14 | 7.5 min (day 1); own harvest 53.8 min (day 6) | 7.5 min (day 1); own harvest 54.4 min (day 6) | 7.5 min (day 1); own harvest 55 min (day 6) | 7.5 min (day 1); own harvest 15.5 min (day 6) | 7.5 min (day 1); own harvest 53.8 min (day 6) |
| 16 | 7.5 min (day 1); own harvest 53.8 min (day 6) | 7.5 min (day 1); own harvest 53.8 min (day 6) | 7.5 min (day 1); own harvest 54.4 min (day 6) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 53.8 min (day 6) |
| 18 | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 45.6 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| **20** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| 22 | 7.5 min (day 1); own harvest 35.6 min (day 4) | 7.5 min (day 1); own harvest 36.9 min (day 4) | 7.5 min (day 1); own harvest 36.2 min (day 4) | 7.5 min (day 1); own harvest 15.3 min (day 4) | 7.5 min (day 1); own harvest 35.6 min (day 4) |
| 24 | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 36.2 min (day 4) | 7.5 min (day 1); own harvest 15.3 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) |
| 26 | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 15.3 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) |
| 28 | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 15.3 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) |

### Real minutes in a game day

How long one in-game day lasts in real minutes. It changes how long everything feels, not what happens. `Data/Core/DT_GameRules.csv`, `VersionOne`, `RealMinutesPerGameDay` (set to the value). Now: **15 min**.

- The careful, casual, careless, impatient and pushy players pay the rent every time at every value.
- The careful player's first sale from their own harvest is within 45 real minutes at 10 min to 15 min.

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 10 min | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 12 min | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| **15 min (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 18 min | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 20 min | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |
| 25 min | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left |

First sale:

| Value | careful | casual | careless | impatient | pushy |
| --- | --- | --- | --- | --- | --- |
| 10 min | 5 min (day 1); own harvest 29.6 min (day 5) | 5 min (day 1); own harvest 29.6 min (day 5) | 5 min (day 1); own harvest 29.6 min (day 5) | 5 min (day 1); own harvest 10.3 min (day 5) | 5 min (day 1); own harvest 29.6 min (day 5) |
| 12 min | 6 min (day 1); own harvest 35.5 min (day 5) | 6 min (day 1); own harvest 35.5 min (day 5) | 6 min (day 1); own harvest 35.5 min (day 5) | 6 min (day 1); own harvest 12.3 min (day 5) | 6 min (day 1); own harvest 35.5 min (day 5) |
| **15 min** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) |
| 18 min | 9 min (day 1); own harvest 53.2 min (day 5) | 9 min (day 1); own harvest 53.2 min (day 5) | 9 min (day 1); own harvest 53.2 min (day 5) | 9 min (day 1); own harvest 18.5 min (day 5) | 9 min (day 1); own harvest 53.2 min (day 5) |
| 20 min | 10 min (day 1); own harvest 59.2 min (day 5) | 10 min (day 1); own harvest 59.2 min (day 5) | 10 min (day 1); own harvest 59.2 min (day 5) | 10 min (day 1); own harvest 20.6 min (day 5) | 10 min (day 1); own harvest 59.2 min (day 5) |
| 25 min | 12.5 min (day 1); own harvest 74 min (day 5) | 12.5 min (day 1); own harvest 74 min (day 5) | 12.5 min (day 1); own harvest 74 min (day 5) | 12.5 min (day 1); own harvest 25.7 min (day 5) | 12.5 min (day 1); own harvest 74 min (day 5) |

## Checks

- 1569 settings played, 784,500 weeks in all.
- Disagreements between the systems: 0.
- Every value in `Tools/balance/levers.csv` loads cleanly.
