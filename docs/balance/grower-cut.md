# The grower's cut over two weeks

Made by `bash Tools/cut-sweep.sh`, which plays the preset **GrowersCut** for 14 days, 100 times for each kind of simulated player, with the week playthrough test's own code (`Tools/balance/CutSweep.cpp`). Every player meets hagglers half way. They start with $60 and 3 seeds, so there are 3 harvests at most, and rent is $160 on day 7 and every 7 days after. To try other numbers without saving anything: `bash Tools/cut-sweep.sh --try Loud=70`.

Two scenarios, each on its own copy of `Data/`, so the real tables are never changed:

- **As the slice ships:** the grower's cut as the tables are today. Buds come off the plant already dry.
- **All eight on:** the grower's cut with every rule that waits for its screen switched on: buds come off wet (`WetMoisture` 0.75) and the door turns away a bag that isn't safe (`RefuseBelowSafety` 70), the plant gets hungry (`FeedUseMultiplier` 4.5), each seed ripens at its own hour and goes amber past its peak (`RipeningSpreadGameHours` 6, `AmberPotencyLoss` 0.35), and the night rules are the `Demo` row's. [Week two's balance](week-two.md) has the same two weeks with the second seed packet planted.

## The two targets

From [the perfect weed simulator](../proposals/perfect-weed-simulator.md), "The price follows the bud". "Money" is what the sales brought in over both weeks, in the typical (middle) run.

| Target | As the slice ships | All eight on |
|---|---|---|
| The careful player takes at least 25% more money than the shortcut player | **met:** +60% ($641 against $399) | **met:** +56% ($614 against $392) |
| The same, if the shortcut player takes the buds down once dry | **met:** +55% ($641 against $411) | **met:** +53% ($614 against $399) |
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
| careful | 100 of 100 | $238 / $229 | $338 | $303 | $641 | 100 of 100 |
| casual | 100 of 100 | $205 / $191 | $305 | $272 | $574 | 100 of 100 |
| careless | 100 of 100 | $32 / $8 | $132 | $133 | $265 | 65 of 100 |
| slow | 100 of 100 | $235 / $225 | $335 | $303 | $638 | 100 of 100 |
| shortcut | 100 of 100 | $129 / $127 | $229 | $171 | $399 | 100 of 100 |
| careless, takes them down | 100 of 100 | $32 / $8 | $132 | $134 | $268 | 67 of 100 |
| shortcut, takes them down | 100 of 100 | $139 / $139 | $239 | $172 | $411 | 100 of 100 |

| Player | Harvests | Bud cut, dry (g) | Typical score of bud sold | Money per gram sold | Left over (g) |
|---|---|---|---|---|---|
| careful | 3 | 70.1 | 71.8 | $13.74 | 28.3 |
| casual | 3 | 62.8 | 69.1 | $12.53 | 21.8 |
| careless | 3 | 33.2 | 48.0 | $6.68 | 2.3 |
| slow | 3 | 70.1 | 71.8 | $13.66 | 28.3 |
| shortcut | 3 | 70.1 | 51.3 | $7.38 | 22.6 |
| careless, takes them down | 3 | 33.2 | 48.1 | $6.80 | 2.3 |
| shortcut, takes them down | 3 | 70.1 | 57.0 | $8.23 | 28.3 |

## All eight on

| Player | Rent 1 paid | In the jar after rent 1: typical / lowest | Money from sales: week 1 | week 2 | both | Rent 2 paid |
|---|---|---|---|---|---|---|
| careful | 100 of 100 | $139 / $123 | $239 | $376 | $614 | 100 of 100 |
| casual | 100 of 100 | $114 / $97 | $214 | $238 | $452 | 100 of 100 |
| careless | 100 of 100 | $25 / $4 | $125 | $120 | $237 | 1 of 100 |
| slow | 100 of 100 | $139 / $123 | $239 | $376 | $614 | 100 of 100 |
| shortcut | 100 of 100 | $74 / $61 | $174 | $217 | $392 | 100 of 100 |
| careless, takes them down | 100 of 100 | $25 / $4 | $125 | $121 | $247 | 5 of 100 |
| shortcut, takes them down | 100 of 100 | $80 / $76 | $180 | $220 | $399 | 100 of 100 |

| Player | Harvests | Bud cut, dry (g) | Typical score of bud sold | Money per gram sold | Left over (g) |
|---|---|---|---|---|---|
| careful | 3 | 58.7 | 69.5 | $13.08 | 17.0 |
| casual | 3 | 53.3 | 66.0 | $11.38 | 18.0 |
| careless | 3 | 33.2 | 44.8 | $5.93 | 2.0 |
| slow | 3 | 58.7 | 69.5 | $13.08 | 17.0 |
| shortcut | 3 | 58.7 | 50.3 | $7.20 | 11.3 |
| careless, takes them down | 3 | 33.2 | 45.4 | $6.13 | 2.0 |
| shortcut, takes them down | 3 | 58.7 | 55.4 | $7.97 | 16.1 |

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
