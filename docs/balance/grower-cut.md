# The grower's cut over two weeks

Made by `bash Tools/cut-sweep.sh`, which plays the preset **GrowersCut** for 14 days, 100 times for each kind of simulated player, with the week playthrough test's own code (`Tools/balance/CutSweep.cpp`). Every player meets hagglers half way. They start with $60 and 3 seeds, so there are 3 harvests at most, and rent is $160 on day 7 and every 7 days after. To try other numbers without saving anything: `bash Tools/cut-sweep.sh --try Loud=70`.

Two scenarios, each on its own copy of `Data/`, so the real tables are never changed:

- **As the slice ships:** the grower's cut as the tables are today. Buds come off the plant wet.
- **All eight on:** the grower's cut with every rule that waits for its screen switched on: buds come off wet (`WetMoisture` 0.75) and the door turns away a bag that isn't safe (`RefuseBelowSafety` 70), the plant gets hungry (`FeedUseMultiplier` 4.5), each seed ripens at its own hour and goes amber past its peak (`RipeningSpreadGameHours` 15, `AmberPotencyLoss` 0.35), and the night rules are the `Demo` row's. [Week two's balance](week-two.md) has the same two weeks with the second seed packet planted.

## The two targets

From [the perfect weed simulator](../proposals/perfect-weed-simulator.md), "The price follows the bud". "Money" is what the sales brought in over both weeks, in the typical (middle) run.

| Target | As the slice ships | All eight on |
|---|---|---|
| The careful player takes at least 25% more money than the shortcut player | **met:** +74% ($662 against $380) | **met:** +64% ($614 against $374) |
| The same, if the shortcut player takes the buds down once dry | **met:** +59% ($662 against $414) | **met:** +50% ($614 against $407) |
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
| careful | 100 of 100 | $159 / $152 | $259 | $402 | $662 | 100 of 100 |
| casual | 100 of 100 | $105 / $98 | $205 | $237 | $442 | 100 of 100 |
| careless | 100 of 100 | $31 / $8 | $131 | $130 | $261 | 53 of 100 |
| slow | 100 of 100 | $159 / $152 | $259 | $402 | $662 | 100 of 100 |
| shortcut | 100 of 100 | $125 / $64 | $225 | $170 | $380 | 100 of 100 |
| careless, takes them down | 100 of 100 | $32 / $8 | $132 | $132 | $266 | 60 of 100 |
| shortcut, takes them down | 100 of 100 | $139 / $80 | $239 | $175 | $414 | 100 of 100 |

| Player | Harvests | Bud cut, dry (g) | Typical score of bud sold | Money per gram sold | Left over (g) |
|---|---|---|---|---|---|
| careful | 3 | 70.1 | 71.9 | $14.22 | 28.3 |
| casual | 3 | 62.8 | 65.0 | $11.17 | 27.1 |
| careless | 3 | 33.2 | 47.7 | $6.57 | 2.1 |
| slow | 3 | 70.1 | 71.9 | $14.22 | 28.3 |
| shortcut | 3 | 70.1 | 51.1 | $7.26 | 25.5 |
| careless, takes them down | 3 | 33.2 | 48.0 | $6.79 | 2.1 |
| shortcut, takes them down | 3 | 70.1 | 56.8 | $8.27 | 27.9 |

## All eight on

| Player | Rent 1 paid | In the jar after rent 1: typical / lowest | Money from sales: week 1 | week 2 | both | Rent 2 paid |
|---|---|---|---|---|---|---|
| careful | 100 of 100 | $136 / $59 | $236 | $377 | $614 | 100 of 100 |
| casual | 100 of 100 | $106 / $32 | $206 | $240 | $443 | 100 of 100 |
| careless | 100 of 100 | $18 / $2 | $118 | $101 | $222 | 1 of 100 |
| slow | 100 of 100 | $136 / $59 | $236 | $377 | $614 | 100 of 100 |
| shortcut | 100 of 100 | $73 / $19 | $173 | $198 | $374 | 100 of 100 |
| careless, takes them down | 100 of 100 | $22 / $2 | $122 | $105 | $230 | 2 of 100 |
| shortcut, takes them down | 100 of 100 | $83 / $27 | $183 | $224 | $407 | 100 of 100 |

| Player | Harvests | Bud cut, dry (g) | Typical score of bud sold | Money per gram sold | Left over (g) |
|---|---|---|---|---|---|
| careful | 3 | 58.8 | 69.9 | $13.10 | 17.4 |
| casual | 3 | 52.4 | 65.6 | $11.28 | 19.1 |
| careless | 3 | 32.6 | 44.4 | $5.98 | 4.8 |
| slow | 3 | 58.8 | 69.9 | $13.11 | 17.4 |
| shortcut | 3 | 58.8 | 50.6 | $7.19 | 12.9 |
| careless, takes them down | 3 | 32.6 | 45.5 | $6.22 | 4.8 |
| shortcut, takes them down | 3 | 58.8 | 56.3 | $8.07 | 17.1 |

## Haggling at the door

The same two weeks with one habit changed (docs/mechanics/16-the-price-at-the-door.md). An 11% short bag is weighed short on purpose and charged at the agreed price. A new price before every yes sets each regular's own limit. Haggles and walks are counted over every run, and shown for one.

**As the slice ships**

| Player | Rent 1 paid | Money from sales, both weeks | Sales | Haggles | Walked off | Rent 2 paid |
|---|---|---|---|---|---|---|
| careful, meets in the middle | 100 of 100 | $662 | 9.0 | 4.3 | 0.00 | 100 of 100 |
| careful, holds every push | 100 of 100 | $681 | 8.8 | 4.3 | 0.16 | 100 of 100 |
| careful, every bag 11% short | 100 of 100 | $509 | 7.0 | 4.3 | 0.00 | 100 of 100 |
| careful, a new price before every yes | 100 of 100 | $727 | 9.0 | 9.0 | 0.00 | 100 of 100 |
| short of bud, meets in the middle | 100 of 100 | $249 | 6.8 | 6.6 | 0.00 | 36 of 100 |
| short of bud, every bag 11% short | 100 of 100 | $248 | 6.7 | 6.4 | 0.00 | 25 of 100 |

**All eight on**

| Player | Rent 1 paid | Money from sales, both weeks | Sales | Haggles | Walked off | Rent 2 paid |
|---|---|---|---|---|---|---|
| careful, meets in the middle | 100 of 100 | $614 | 8.8 | 4.2 | 0.00 | 100 of 100 |
| careful, holds every push | 100 of 100 | $625 | 8.6 | 4.2 | 0.20 | 100 of 100 |
| careful, every bag 11% short | 100 of 100 | $473 | 7.0 | 4.3 | 0.00 | 100 of 100 |
| careful, a new price before every yes | 100 of 100 | $672 | 8.8 | 8.8 | 0.00 | 100 of 100 |
| short of bud, meets in the middle | 100 of 100 | $213 | 6.3 | 6.0 | 0.00 | 0 of 100 |
| short of bud, every bag 11% short | 100 of 100 | $221 | 6.4 | 6.1 | 0.00 | 0 of 100 |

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
