# Version one balance sweep

What each of version one's main numbers does to the first week, for each kind of simulated player. Made by `bash Tools/balance-sweep.sh`, which changes one number at a time on a scratch copy of the tables and plays 100 first weeks per player with the week playthrough test's own code. The real tables are never changed. Tuning is the designer's call: this only shows what a number does.

Tables as of commit `823a05e`. The interactive page, with every pair of numbers changed together, is at `Saved/Balance/week-one.html` after a run.

**How to read it.** "Rent" cells say in how many of the 100 weeks the rent got paid, and the money left in a typical week (or how short the jar was). "First sale" is the real minutes of play before the first sale in a typical week, and before the first sale from the player's own harvest when that comes later (the stash jar sells first); sleeping skips time, so a player who goes to bed early gets there in fewer minutes. The targets come from [the demo build order](../demo/one-room-demo.md): the first sale comes on day 1, the first sale from your own harvest lands within 45 real minutes of play, and a first rent that is tight but payable.

## The players

- **careful**: Checks the plant every hour, keeps the lamp at its best height, weighs every bag exactly and meets hagglers halfway.
- **casual**: Checks every 3 hours, moves the lamp only when it's clearly wrong and stops weighing within 0.2 g.
- **careless**: Checks every 8 hours, hangs the lamp once and forgets it, and rushes the weighing.
- **impatient**: Checks every 2 hours, cuts the plant before it's ripe and goes to bed as soon as there's nothing to do.
- **pushy**: Plays like the careful player but asks $11 a gram and holds the price when a regular haggles.
- **slow**: Does everything as the careful player does, but every chore takes three times as long.
- **misses-door**: Plays like the casual player but doesn't get to half the knocks; those customers wait, then go home.
- **expert**: The careful player's hands, $11 a gram held against haggling, and bed as soon as there's nothing to do.

## The week as the tables stand

| Player | Harvest | Ripe | First sale | Rent | Bad week / good week | Sales | Unsold | Idle | Chores left undone |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| careful | 23.4 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 44.4 min (day 5) | 100% · $171 left | $171 / $171 | 5 | 3.5 g | 76% | 0% |
| casual | 20.9 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 44.4 min (day 5) | 100% · $171 left | $171 / $171 | 5 | 2 g | 70% | 8% |
| careless | 11.1 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 44.4 min (day 5) | 100% · $69 left | $37 / $69 | 3 | 2.2 g | 28% | 58% |
| impatient | 22.2 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 15.4 min (day 5) | 100% · $171 left | $171 / $171 | 5 | 2.3 g | 53% | 3% |
| pushy | 23.4 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 44.4 min (day 5) | 99% · $209 left | $132 / $209 | 4.5 | 3.6 g | 75% | 0% |
| slow | 23.4 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 44.4 min (day 5) | 100% · $171 left | $171 / $171 | 5 | 3.5 g | 70% | 0% |
| misses-door | 20.9 g | day 4, 10 p.m. | 16.2 min (day 2); own harvest 45 min (day 5) | 98% · $104 left | $37 / $171 | 3.7 | 8.8 g | 57% | 8% |
| expert | 21.2 g | day 4, 10 p.m. | 7.5 min (day 1); own harvest 15.4 min (day 5) | 99% · $209 left | $132 / $209 | 4.5 | 1.4 g | 55% | 0% |

Rent day ends after about 65.6 real minutes of play for the careful player. The fun check stops at the first rent day or after an hour.

### Time with nothing to do

Real minutes, in a typical week. "Nothing to do" is waking time with no chore, no text to answer and no knock coming that night. "Knocks not answered" counts customers who came and found nobody, asleep or awake, on average.

| Player | Minutes played | Nothing to do | Of that, before the first cut | Longest stretch | Knocks not answered |
| --- | --- | --- | --- | --- | --- |
| careful | 65.6 min | 49.7 min | 31.5 min | 9.4 min | 0 |
| casual | 65.6 min | 46 min | 28.7 min | 9.3 min | 0 |
| careless | 65.6 min | 18.4 min | 8.2 min | 9.3 min | 0 |
| impatient | 32.1 min | 17.1 min | 2.6 min | 2.4 min | 6 |
| pushy | 65.6 min | 49.5 min | 31.5 min | 9.4 min | 0 |
| slow | 65.6 min | 46.1 min | 30.1 min | 9.3 min | 0 |
| misses-door | 65.6 min | 37.4 min | 27 min | 9.3 min | 3.9 |
| expert | 32.1 min | 17.7 min | 2.7 min | 1.8 min | 5.5 |

## Which single choices decide the week

The careful player with one habit changed, and nothing else. "Change" is the money left after rent against the careful player's $171; the biggest swings come first. A habit near the bottom is one the week doesn't punish or reward.

| One habit changed | Rent | Change | Harvest | Sales | Unsold | Nothing to do |
| --- | --- | --- | --- | --- | --- | --- |
| Doesn't get to any knock | 0% · $100 short | -$271 | 23.4 g | 0 | 31.4 g | 25.7 min |
| Asks $12 a gram | 0% · $20 short | -$191 | 23.4 g | 2 | 24.4 g | 46.9 min |
| Hangs the lamp once and forgets it | 100% · $104 left | -$67 | 14 g | 3.9 | 1.1 g | 25.9 min |
| Cuts the plant before it's ripe | 100% · $104 left | -$67 | 15 g | 4 | 16.7 g | 52 min |
| Doesn't get to half the knocks | 98% · $104 left | -$67 | 23.4 g | 3.7 | 10.5 g | 41 min |
| Asks $8 a gram | 100% · $124 left | -$47 | 23.4 g | 5 | 3.5 g | 49.7 min |
| Asks $11 a gram and holds it | 99% · $209 left | +$38 | 23.4 g | 4.5 | 3.6 g | 49.5 min |
| Asks $9 a gram | 100% · $153 left | -$18 | 23.4 g | 5 | 3.5 g | 49.7 min |
| Asks $11 a gram | 100% · $186 left | +$15 | 23.4 g | 5 | 3.5 g | 49.7 min |
| Holds the price when a regular haggles | 100% · $180 left | +$9 | 23.4 g | 4.9 | 3.5 g | 49.7 min |
| Checks the plant every 3 hours, not every hour | 100% · $171 left | none | 23.4 g | 5 | 3.5 g | 49.1 min |
| Checks the plant every 8 hours | 100% · $171 left | none | 21.6 g | 5 | 1.8 g | 47.6 min |
| Lets the pot get as dry as the careless player does | 100% · $171 left | none | 20.9 g | 4.5 | 1.1 g | 38.6 min |
| Moves the lamp only when it's clearly wrong | 100% · $171 left | none | 21.6 g | 5 | 1.7 g | 50.7 min |
| Trims roughly | 100% · $171 left | none | 23.4 g | 5 | 3.5 g | 49.7 min |
| Stops weighing within 0.2 g | 100% · $171 left | none | 23.4 g | 5 | 4.4 g | 49.7 min |
| Rushes the weighing | 100% · $171 left | none | 23.4 g | 5 | 4.3 g | 49.7 min |
| Goes to bed as soon as there's nothing to do | 100% · $171 left | none | 21.2 g | 5 | 1.3 g | 17.7 min |
| Takes three times as long over every chore | 100% · $171 left | none | 23.4 g | 5 | 3.5 g | 46.1 min |

- As the tables stand, every kind of player pays the rent in 98 to 100 of 100 weeks.
- Habits that lose the rent by themselves: asks $12 a gram; doesn't get to any knock.
- Habits that don't change the money at all: checks the plant every 3 hours, not every hour; checks the plant every 8 hours; lets the pot get as dry as the careless player does; moves the lamp only when it's clearly wrong; trims roughly; stops weighing within 0.2 g; rushes the weighing; goes to bed as soon as there's nothing to do; takes three times as long over every chore.
- These players never change their price in the middle of a week. One who lowers it after a regular walks away would do better than the rows for a price that's too high.

## One number at a time

### Cash in the jar on day 1

The money you start the week with. `Data/Core/DT_GameRules.csv`, `VersionOne`, `StartingCashUSD` (set to the value). Now: **$60**.

- The careful, casual, impatient, pushy, slow and expert players pay the rent every time at every value.
- The careless and misses-door players pay the rent every time at $40 to $120 and only sometimes at $0 and $20.

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| $0 | 100% · $111 left | 100% · $111 left | 74% · $9 left | 100% · $111 left | 97% · $149 left | 100% · $111 left | 79% · $44 left | 97% · $149 left |
| $20 | 100% · $131 left | 100% · $131 left | 74% · $29 left | 100% · $131 left | 99% · $169 left | 100% · $131 left | 79% · $64 left | 99% · $169 left |
| $40 | 100% · $151 left | 100% · $151 left | 100% · $49 left | 100% · $151 left | 99% · $189 left | 100% · $151 left | 96% · $84 left | 99% · $189 left |
| **$60 (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| $80 | 100% · $191 left | 100% · $191 left | 100% · $89 left | 100% · $191 left | 99% · $229 left | 100% · $191 left | 98% · $124 left | 99% · $229 left |
| $100 | 100% · $211 left | 100% · $211 left | 100% · $109 left | 100% · $211 left | 100% · $249 left | 100% · $211 left | 100% · $144 left | 100% · $249 left |
| $120 | 100% · $231 left | 100% · $231 left | 100% · $129 left | 100% · $231 left | 100% · $269 left | 100% · $231 left | 100% · $164 left | 100% · $269 left |

### Weekly rent

What the landlord takes from the jar at the end of rent day. `Data/Economy/DT_Bills.csv`, `Rent`, `FixedAmountUSD` (set to the value). Now: **$160**.

- The careful, casual, impatient, pushy, slow and expert players pay the rent every time at every value.
- The careless and misses-door players pay the rent every time at $100 to $180 and only sometimes at $200 and $220.

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| $100 | 100% · $231 left | 100% · $231 left | 100% · $129 left | 100% · $231 left | 100% · $269 left | 100% · $231 left | 100% · $164 left | 100% · $269 left |
| $120 | 100% · $211 left | 100% · $211 left | 100% · $109 left | 100% · $211 left | 100% · $249 left | 100% · $211 left | 100% · $144 left | 100% · $249 left |
| $140 | 100% · $191 left | 100% · $191 left | 100% · $89 left | 100% · $191 left | 99% · $229 left | 100% · $191 left | 98% · $124 left | 99% · $229 left |
| **$160 (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| $180 | 100% · $151 left | 100% · $151 left | 100% · $49 left | 100% · $151 left | 99% · $189 left | 100% · $151 left | 96% · $84 left | 99% · $189 left |
| $200 | 100% · $131 left | 100% · $131 left | 74% · $29 left | 100% · $131 left | 99% · $169 left | 100% · $131 left | 79% · $64 left | 99% · $169 left |
| $220 | 100% · $111 left | 100% · $111 left | 74% · $9 left | 100% · $111 left | 97% · $149 left | 100% · $111 left | 79% · $44 left | 97% · $149 left |

### Your price per gram

The price the phone starts on, until you change it there. `Data/Core/DT_GameRules.csv`, `VersionOne`, `StartingPricePerGramUSD` (set to the value). Now: **$10**.

- Changes nothing for the pushy, expert players.
- The careful, casual, impatient and slow players pay the rent every time at $7 to $11 and never at $12 and $13.
- The careless and misses-door players pay the rent every time at $8 to $11, only sometimes at $7 and never at $12 and $13.
- The careful player's first sale comes on day 1 at $7 to $11.
- The careful player's first sale from their own harvest is within 45 real minutes at $7 to $13.

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| $7 | 100% · $97 left | 100% · $97 left | 74% · $23 left | 100% · $97 left | 99% · $209 left | 100% · $97 left | 79% · $48 left | 99% · $209 left |
| $8 | 100% · $124 left | 100% · $124 left | 100% · $40 left | 100% · $124 left | 99% · $209 left | 100% · $124 left | 96% · $68 left | 99% · $209 left |
| $9 | 100% · $153 left | 100% · $153 left | 100% · $58 left | 100% · $153 left | 99% · $209 left | 100% · $153 left | 96% · $90 left | 99% · $209 left |
| **$10 (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| $11 | 100% · $186 left | 100% · $186 left | 100% · $77 left | 100% · $186 left | 99% · $209 left | 100% · $186 left | 98% · $116 left | 99% · $209 left |
| $12 | 0% · short $20 | 0% · short $20 | 0% · short $20 | 0% · short $20 | 99% · $209 left | 0% · short $20 | 0% · short $20 | 99% · $209 left |
| $13 | 0% · short $57 | 0% · short $57 | 0% · short $57 | 0% · short $57 | 99% · $209 left | 0% · short $57 | 0% · short $57 | 99% · $209 left |

First sale:

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| $7 | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| $8 | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| $9 | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| **$10** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| $11 | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| $12 | 44.7 min (day 5) | 44.7 min (day 5) | 44.7 min (day 5) | 29.5 min (day 4) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 44.7 min (day 5) | 45.6 min (day 5), 1% none | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| $13 | 45 min (day 5) | 45 min (day 5) | 45 min (day 5) | 30.2 min (day 4) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 45 min (day 5) | 46.2 min (day 5), 10% none | 7.5 min (day 1); own harvest 15.4 min (day 5) |

### What the regulars will pay

Each regular's price without haggling and the most they'll go to, both scaled together. `Data/Economy/DT_Customers.csv`, every row, `PaysPerGramUSD`, `HaggleLimitPerGramUSD` (multiplied by the value). Now: **100%**.

- The careful, casual, careless, impatient, pushy, slow, misses-door and expert players pay the rent every time at 100% to 130% and never at 70% to 90%.
- The careful player's first sale comes on day 1 at 100% to 130%.
- The careful player's first sale from their own harvest is within 45 real minutes at 70% to 130%.

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 70% | 0% · short $68 | 0% · short $68 | 0% · short $68 | 0% · short $68 | 0% · short $100 | 0% · short $68 | 0% · short $68 | 0% · short $100 |
| 80% | 0% · short $66 | 0% · short $66 | 0% · short $66 | 0% · short $66 | 0% · short $61 | 0% · short $66 | 0% · short $66 | 0% · short $61 |
| 90% | 0% · short $31 | 0% · short $31 | 0% · short $31 | 0% · short $31 | 0% · short $61 | 0% · short $31 | 0% · short $31 | 0% · short $61 |
| **100% (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 110% | 100% · $180 left | 100% · $180 left | 100% · $75 left | 100% · $180 left | 100% · $209 left | 100% · $180 left | 98% · $110 left | 100% · $209 left |
| 120% | 100% · $180 left | 100% · $180 left | 100% · $75 left | 100% · $180 left | 100% · $209 left | 100% · $180 left | 98% · $110 left | 100% · $209 left |
| 130% | 100% · $180 left | 100% · $180 left | 100% · $75 left | 100% · $180 left | 100% · $209 left | 100% · $180 left | 98% · $110 left | 100% · $209 left |

First sale:

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 70% | 45 min (day 5) | 45 min (day 5) | 45 min (day 5) | 30.2 min (day 4) | no sale | 45 min (day 5) | 46.2 min (day 5), 10% none | no sale |
| 80% | 45 min (day 5) | 45 min (day 5) | 45 min (day 5) | 30.2 min (day 4) | 45 min (day 5), 24% none | 45 min (day 5) | 46.2 min (day 5), 10% none | 37.3 min (day 5), 24% none |
| 90% | 44.7 min (day 5) | 44.7 min (day 5) | 44.7 min (day 5) | 29.5 min (day 4) | 45 min (day 5), 6% none | 44.7 min (day 5) | 45.6 min (day 5), 1% none | 37.3 min (day 5), 6% none |
| **100%** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| 110% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| 120% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| 130% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |

### How often the regulars order

How many times a week each regular wants to buy, all scaled together. `Data/Economy/DT_Customers.csv`, every row, `OrdersPerWeek` (multiplied by the value). Now: **100%**.

- The careful, casual, careless, impatient, pushy, slow, misses-door and expert players pay the rent every time at every value.
- The careful player's first sale from their own harvest is within 45 real minutes at 60% to 160%.

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 60% | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 100% · $132 left | 100% · $104 left | 98% · $69 left | 100% · $132 left |
| 80% | 100% · $104 left | 100% · $104 left | 100% · $69 left | 100% · $104 left | 100% · $132 left | 100% · $104 left | 98% · $104 left | 100% · $132 left |
| **100% (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 120% | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 100% · $209 left | 100% · $171 left | 98% · $104 left | 100% · $209 left |
| 140% | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 100% · $209 left | 100% · $171 left | 98% · $104 left | 100% · $209 left |
| 160% | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 100% · $209 left | 100% · $171 left | 98% · $104 left | 100% · $209 left |

First sale:

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 60% | 7.5 min (day 1); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 45 min (day 5) | 16.2 min (day 2); own harvest 45.6 min (day 5) | 7.5 min (day 1); own harvest 15.5 min (day 5) |
| 80% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| **100%** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| 120% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| 140% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| 160% | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |

### First day anyone texts

No regular texts before this day. Now Lenny starts on day 1, Kai on day 2 and Nadia on day 3. `Data/Economy/DT_Customers.csv`, every row, `FirstDay` (raised to at least the value). Now: **day 1**.

- The careful, casual, careless, impatient and slow players pay the rent every time at every value.
- The pushy and expert players pay the rent every time at day 1 to day 4 and only sometimes at day 5.
- The misses-door player pays the rent every time at day 1 to day 3 and only sometimes at day 4 and day 5.
- The careful player's first sale comes on day 1 at day 1.
- The careful player's first sale from their own harvest is within 45 real minutes at day 1 to day 5.

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **day 1 (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| day 2 | 100% · $139 left | 100% · $139 left | 100% · $72 left | 100% · $139 left | 100% · $171 left | 100% · $139 left | 96% · $70 left | 100% · $171 left |
| day 3 | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 100% · $132 left | 100% · $104 left | 95% · $37 left | 100% · $132 left |
| day 4 | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 99% · $132 left | 100% · $104 left | 88% · $37 left | 99% · $132 left |
| day 5 | 100% · $37 left | 100% · $37 left | 100% · $37 left | 100% · $37 left | 88% · $55 left | 100% · $37 left | 84% · $37 left | 88% · $55 left |

First sale:

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| **day 1** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| day 2 | 17.5 min (day 2); own harvest 45 min (day 5) | 17.5 min (day 2); own harvest 45 min (day 5) | 17.5 min (day 2); own harvest 45 min (day 5) | 15 min (day 2); own harvest 28.5 min (day 5) | 17.5 min (day 2); own harvest 45 min (day 5) | 17.5 min (day 2); own harvest 45 min (day 5) | 25.6 min (day 3); own harvest 45.6 min (day 5) | 15 min (day 2); own harvest 29.9 min (day 5) |
| day 3 | 26.2 min (day 3); own harvest 45 min (day 5) | 26.2 min (day 3); own harvest 45 min (day 5) | 26.2 min (day 3); own harvest 45 min (day 5) | 21.2 min (day 3); own harvest 29.7 min (day 5) | 26.2 min (day 3); own harvest 45 min (day 5) | 26.2 min (day 3); own harvest 45 min (day 5) | 26.9 min (day 3); own harvest 45.6 min (day 5) | 21.4 min (day 3); own harvest 30.3 min (day 5) |
| day 4 | 35.6 min (day 4); own harvest 45 min (day 5) | 35.6 min (day 4); own harvest 45 min (day 5) | 35.6 min (day 4); own harvest 45 min (day 5) | 28.1 min (day 4); own harvest 36.4 min (day 5) | 35.6 min (day 4); own harvest 45 min (day 5) | 35.6 min (day 4); own harvest 45 min (day 5) | 36.2 min (day 4); own harvest 46.2 min (day 5) | 28.3 min (day 4); own harvest 36.6 min (day 5) |
| day 5 | 44.4 min (day 5); own harvest 45 min (day 5) | 44.4 min (day 5); own harvest 45 min (day 5) | 44.4 min (day 5); own harvest 45 min (day 5) | 34.4 min (day 5); own harvest 35 min (day 5) | 44.4 min (day 5); own harvest 45 min (day 5) | 44.4 min (day 5); own harvest 45 min (day 5) | 45 min (day 5); own harvest 45.6 min (day 5) | 34.6 min (day 5); own harvest 35.2 min (day 5) |

### Latest hour for a first text

A regular's very first text comes before this hour. The later it is, the longer the phone can stay quiet on day 1. `Data/Core/DT_GameRules.csv`, `VersionOne`, `FirstTextBeforeHour` (set to the value). Now: **12 p.m.**

- The careful, casual, careless, impatient, pushy, slow, misses-door and expert players pay the rent every time at every value.

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 11 a.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| **12 p.m. (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 1 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 2 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 3 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 4 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 5 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 6 p.m. | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |

### Most a plant can yield

The dry weight of a perfect Northern Lights Auto plant. The starter lamp gives about four fifths of it. `Data/Growing/DT_PlantStrains.csv`, `ShortNotice`, `MaxDryYieldGrams` (set to the value). Now: **28 g**.

- The careful, casual, careless, impatient, pushy, slow, misses-door and expert players pay the rent every time at every value.

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 16 g | 100% · $69 left | 100% · $69 left | 100% · $2 left | 100% · $69 left | 99% · $93 left | 100% · $69 left | 98% · $53 left | 99% · $93 left |
| 20 g | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 99% · $132 left | 100% · $104 left | 98% · $104 left | 99% · $132 left |
| 24 g | 100% · $104 left | 100% · $104 left | 100% · $37 left | 100% · $104 left | 99% · $132 left | 100% · $104 left | 98% · $104 left | 99% · $132 left |
| **28 g (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 32 g | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 36 g | 100% · $171 left | 100% · $171 left | 100% · $104 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 40 g | 100% · $171 left | 100% · $171 left | 100% · $104 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |

### How fast plants grow

How many times faster than real life the plant grows. Higher means it ripens sooner. `Data/Growing/DT_PlantRules.csv`, `VersionOne`, `BiologySpeed` (set to the value). Now: **20**.

- The careful, casual, careless, impatient, pushy, slow, misses-door and expert players pay the rent every time at every value.
- The careful player's first sale from their own harvest is within 45 real minutes at 18 to 28.

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 14 | 100% · $104 left | 100% · $104 left | 100% · $69 left | 100% · $104 left | 100% · $132 left | 100% · $104 left | 96% · $69 left | 100% · $132 left |
| 16 | 100% · $104 left | 100% · $104 left | 100% · $69 left | 100% · $104 left | 100% · $132 left | 100% · $104 left | 97% · $69 left | 100% · $132 left |
| 18 | 100% · $104 left | 100% · $104 left | 100% · $69 left | 100% · $104 left | 99% · $132 left | 100% · $104 left | 98% · $104 left | 99% · $132 left |
| **20 (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 22 | 100% · $104 left | 100% · $104 left | 100% · $69 left | 100% · $171 left | 99% · $132 left | 100% · $104 left | 100% · $104 left | 99% · $132 left |
| 24 | 100% · $171 left | 100% · $104 left | 100% · $69 left | 100% · $171 left | 100% · $209 left | 100% · $171 left | 99% · $104 left | 100% · $132 left |
| 26 | 100% · $171 left | 100% · $171 left | 100% · $104 left | 100% · $171 left | 100% · $209 left | 100% · $171 left | 99% · $104 left | 100% · $209 left |
| 28 | 100% · $171 left | 100% · $171 left | 100% · $171 left | 100% · $171 left | 100% · $209 left | 100% · $171 left | 99% · $104 left | 100% · $209 left |

First sale:

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 14 | 7.5 min (day 1); own harvest 53.8 min (day 6) | 7.5 min (day 1); own harvest 54.4 min (day 6) | 7.5 min (day 1); own harvest 55 min (day 6) | 7.5 min (day 1); own harvest 15.5 min (day 6) | 7.5 min (day 1); own harvest 53.8 min (day 6) | 7.5 min (day 1); own harvest 53.8 min (day 6) | 16.2 min (day 2); own harvest 55 min (day 6) | 7.5 min (day 1); own harvest 15.6 min (day 7) |
| 16 | 7.5 min (day 1); own harvest 53.8 min (day 6) | 7.5 min (day 1); own harvest 53.8 min (day 6) | 7.5 min (day 1); own harvest 54.4 min (day 6) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 53.8 min (day 6) | 7.5 min (day 1); own harvest 53.8 min (day 6) | 16.2 min (day 2); own harvest 54.4 min (day 6) | 7.5 min (day 1); own harvest 15.5 min (day 6) |
| 18 | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 45.6 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.5 min (day 6) |
| **20** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| 22 | 7.5 min (day 1); own harvest 35.6 min (day 4) | 7.5 min (day 1); own harvest 36.9 min (day 4) | 7.5 min (day 1); own harvest 36.2 min (day 4) | 7.5 min (day 1); own harvest 15.3 min (day 4) | 7.5 min (day 1); own harvest 35.6 min (day 4) | 7.5 min (day 1); own harvest 35.6 min (day 4) | 16.2 min (day 2); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| 24 | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 36.2 min (day 4) | 7.5 min (day 1); own harvest 15.3 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 16.2 min (day 2); own harvest 35.6 min (day 4) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| 26 | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 15.3 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 16.2 min (day 2); own harvest 35.6 min (day 4) | 7.5 min (day 1); own harvest 15.4 min (day 4) |
| 28 | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 15.3 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 7.5 min (day 1); own harvest 35 min (day 4) | 16.2 min (day 2); own harvest 35.6 min (day 4) | 7.5 min (day 1); own harvest 15.4 min (day 4) |

### Real minutes in a game day

How long one in-game day lasts in real minutes. It changes how long everything feels, not what happens. `Data/Core/DT_GameRules.csv`, `VersionOne`, `RealMinutesPerGameDay` (set to the value). Now: **15 min**.

- The careful, casual, careless, impatient, pushy, slow, misses-door and expert players pay the rent every time at every value.
- The careful player's first sale from their own harvest is within 45 real minutes at 10 min to 15 min.

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 10 min | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 12 min | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| **15 min (now)** | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 18 min | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 20 min | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |
| 25 min | 100% · $171 left | 100% · $171 left | 100% · $69 left | 100% · $171 left | 99% · $209 left | 100% · $171 left | 98% · $104 left | 99% · $209 left |

First sale:

| Value | careful | casual | careless | impatient | pushy | slow | misses-door | expert |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 10 min | 5 min (day 1); own harvest 29.6 min (day 5) | 5 min (day 1); own harvest 29.6 min (day 5) | 5 min (day 1); own harvest 29.6 min (day 5) | 5 min (day 1); own harvest 10.3 min (day 5) | 5 min (day 1); own harvest 29.6 min (day 5) | 5 min (day 1); own harvest 29.6 min (day 5) | 10.8 min (day 2); own harvest 30 min (day 5) | 5 min (day 1); own harvest 10.3 min (day 5) |
| 12 min | 6 min (day 1); own harvest 35.5 min (day 5) | 6 min (day 1); own harvest 35.5 min (day 5) | 6 min (day 1); own harvest 35.5 min (day 5) | 6 min (day 1); own harvest 12.3 min (day 5) | 6 min (day 1); own harvest 35.5 min (day 5) | 6 min (day 1); own harvest 35.5 min (day 5) | 13 min (day 2); own harvest 36 min (day 5) | 6 min (day 1); own harvest 12.3 min (day 5) |
| **15 min** | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 7.5 min (day 1); own harvest 44.4 min (day 5) | 16.2 min (day 2); own harvest 45 min (day 5) | 7.5 min (day 1); own harvest 15.4 min (day 5) |
| 18 min | 9 min (day 1); own harvest 53.2 min (day 5) | 9 min (day 1); own harvest 53.2 min (day 5) | 9 min (day 1); own harvest 53.2 min (day 5) | 9 min (day 1); own harvest 18.5 min (day 5) | 9 min (day 1); own harvest 53.2 min (day 5) | 9 min (day 1); own harvest 53.2 min (day 5) | 19.5 min (day 2); own harvest 54 min (day 5) | 9 min (day 1); own harvest 18.5 min (day 5) |
| 20 min | 10 min (day 1); own harvest 59.2 min (day 5) | 10 min (day 1); own harvest 59.2 min (day 5) | 10 min (day 1); own harvest 59.2 min (day 5) | 10 min (day 1); own harvest 20.6 min (day 5) | 10 min (day 1); own harvest 59.2 min (day 5) | 10 min (day 1); own harvest 59.2 min (day 5) | 21.7 min (day 2); own harvest 60 min (day 5) | 10 min (day 1); own harvest 20.6 min (day 5) |
| 25 min | 12.5 min (day 1); own harvest 74 min (day 5) | 12.5 min (day 1); own harvest 74 min (day 5) | 12.5 min (day 1); own harvest 74 min (day 5) | 12.5 min (day 1); own harvest 25.7 min (day 5) | 12.5 min (day 1); own harvest 74 min (day 5) | 12.5 min (day 1); own harvest 74 min (day 5) | 27.1 min (day 2); own harvest 75 min (day 5) | 12.5 min (day 1); own harvest 25.7 min (day 5) |

## Checks

- 59 settings played, 47,200 weeks in all.
- Disagreements between the systems: 0.
- Every value in `Tools/balance/levers.csv` loads cleanly.
