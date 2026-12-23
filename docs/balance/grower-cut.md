# The grower's cut over two weeks

Made by `bash Tools/cut-sweep.sh`, which plays the preset **GrowersCut** for 14 days, 100 times for each kind of simulated player, with the week playthrough test's own code (`Tools/balance/CutSweep.cpp`). Every player meets hagglers half way. They start with $60 and 3 seeds, so there are 3 harvests at most, and rent is $160 on day 7 and every 7 days after. To try other numbers without saving anything: `bash Tools/cut-sweep.sh --try Loud=70`.

Two scenarios, each on its own copy of `Data/`, so the real tables are never changed:

- **As the slice ships:** the grower's cut as the tables are today. Buds come off the plant already dry.
- **All eight on:** the grower's cut with its must-haves switched on, as far as the tables can: buds come off wet (`WetMoisture` 0.75), the plant needs feeding (`FeedUseMultiplier` 1.8), and the night rules are the `Demo` row's.

## The two targets

From [the perfect weed simulator](../proposals/perfect-weed-simulator.md), "The price follows the bud". "Money" is what the sales brought in over both weeks, in the typical (middle) run.

| Target | As the slice ships | All eight on |
|---|---|---|
| The careful player takes at least 25% more money than the shortcut player | **met:** +60% ($654 against $407) | **met:** +69% ($672 against $397) |
| The same, if the shortcut player takes the buds down once dry | **met:** +26% ($654 against $515) | **met:** +50% ($672 against $447) |
| A careless first week, at the phone's own price, pays the rent in at least 95 of 100 | **met:** 100 of 100 | **met:** 100 of 100 |

## The players

| Player | Checks the room | Dries | Jars | Feeds | Sells from | Asks |
|---|---|---|---|---|---|---|
| careful | every hour | on the line | once dry, airs when damp | yes | jars only | the phone's price, moved for the bud |
| casual | every 3 hours | on the line | once dry, airs at every look | yes | line or jar | the phone's price, moved for the bud |
| careless | every 8 hours | by the lamp | never | no | the line | the phone's price as it is |
| slow | every hour, chores take 3 times as long | on the line | once dry, airs when damp | yes | jars only | the phone's price, moved for the bud |
| shortcut | every hour | by the lamp | never | yes | the line | the phone's price, moved for the bud |

All of them plant the next seed on the same visit as the cut. Buds left on the line keep changing every hour (past dry, they lose smell) until they're jarred or sold. The "takes them down" rows show the other way it could go: the buds stop changing at the first look after they're dry.

## As the slice ships

| Player | Rent 1 paid | In the jar after rent 1: typical / lowest | Money from sales: week 1 | week 2 | both | Rent 2 paid |
|---|---|---|---|---|---|---|
| careful | 100 of 100 | $243 / $232 | $343 | $311 | $654 | 100 of 100 |
| casual | 100 of 100 | $210 / $195 | $310 | $283 | $589 | 100 of 100 |
| careless | 100 of 100 | $45 / $24 | $145 | $156 | $297 | 99 of 100 |
| slow | 100 of 100 | $240 / $228 | $340 | $311 | $651 | 100 of 100 |
| shortcut | 100 of 100 | $150 / $142 | $250 | $157 | $407 | 100 of 100 |
| careless, takes them down | 100 of 100 | $45 / $24 | $145 | $155 | $297 | 100 of 100 |
| shortcut, takes them down | 100 of 100 | $191 / $191 | $291 | $224 | $515 | 100 of 100 |

| Player | Harvests | Bud cut, dry (g) | Typical score of bud sold | Money per gram sold | Left over (g) |
|---|---|---|---|---|---|
| careful | 3 | 70.1 | 72.8 | $14.03 | 28.3 |
| casual | 3 | 62.8 | 70.0 | $12.89 | 21.8 |
| careless | 3 | 33.2 | 52.0 | $7.73 | 2.2 |
| slow | 3 | 70.1 | 72.8 | $13.95 | 28.3 |
| shortcut | 3 | 70.1 | 54.2 | $8.13 | 26.0 |
| careless, takes them down | 3 | 33.2 | 52.2 | $7.86 | 2.6 |
| shortcut, takes them down | 3 | 70.1 | 65.6 | $10.72 | 28.3 |

## All eight on

| Player | Rent 1 paid | In the jar after rent 1: typical / lowest | Money from sales: week 1 | week 2 | both | Rent 2 paid |
|---|---|---|---|---|---|---|
| careful | 100 of 100 | $163 / $158 | $263 | $409 | $672 | 100 of 100 |
| casual | 100 of 100 | $105 / $98 | $205 | $239 | $444 | 100 of 100 |
| careless | 100 of 100 | $39 / $18 | $139 | $148 | $284 | 89 of 100 |
| slow | 100 of 100 | $163 / $158 | $263 | $409 | $672 | 100 of 100 |
| shortcut | 100 of 100 | $140 / $81 | $240 | $158 | $397 | 100 of 100 |
| careless, takes them down | 100 of 100 | $39 / $24 | $139 | $152 | $291 | 98 of 100 |
| shortcut, takes them down | 100 of 100 | $157 / $95 | $257 | $190 | $447 | 100 of 100 |

| Player | Harvests | Bud cut, dry (g) | Typical score of bud sold | Money per gram sold | Left over (g) |
|---|---|---|---|---|---|
| careful | 3 | 70.1 | 72.6 | $14.48 | 28.1 |
| casual | 3 | 62.8 | 64.8 | $11.23 | 27.0 |
| careless | 3 | 33.2 | 51.4 | $7.27 | 1.8 |
| slow | 3 | 70.1 | 72.6 | $14.48 | 28.1 |
| shortcut | 3 | 70.1 | 54.2 | $7.90 | 25.8 |
| careless, takes them down | 3 | 33.2 | 51.8 | $7.58 | 2.1 |
| shortcut, takes them down | 3 | 70.1 | 60.8 | $9.10 | 28.2 |

## The price points

A regular pays their own price for bud at Good's point, the usual, and the stash jar's bud scores 64.0. For other bud the price moves in a straight line between these points (`AtScore` and `PriceMultiplier` in `Data/Economy/DT_GradePrices.csv`), and stays level past the ends. The grade is only the name: it comes from the cut-offs in the GrowersCut row of `Data/Growing/DT_PlantRules.csv`.

| Grade | Score where this price is paid | Times the usual price | Called this from score |
|---|---|---|---|
| Exotic | 90 | 2.2 | 82 |
| Loud | 72 | 1.5 | 68 |
| Good | 64 | 1 | 58 |
| Mids | 50 | 0.7 | 46 |
| Shake | 35 | 0.4 | 0 |

## What this leaves out

- These are simulated players. They say what the numbers allow, not what a person will find fun.
- Regulars only spend their weekly budgets, so bud can be left over however good it is.
- Jars and plant food have no lines in the session log yet, so these runs can't be replayed.
- The second strain, picking male flowers, self-seeding and the neighbor's branch of the full plan aren't played.
- Drying is the plain drying of one batch: no room air, and no stems to snap.
