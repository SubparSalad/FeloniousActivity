# M1. Bud by bud

**In one line:** the harvest is a tray of real buds of different sizes, so making an exact bag is a small puzzle. Whole buds look better, and torn ones are easier to get onto the weight.

| | |
| --- | --- |
| **Fits** | Version one, as a deeper take on feature 9 (the scale and the bags), if it fits in that feature's two weeks. Otherwise version 4, when quality grades arrive. |
| **Builds on** | #68 weigh and bag, #195 hand-level work, #16 harvest timing, G33 packaging, and the `LookWeight` and `LightBagToleranceGrams` columns already in `DT_Customers` |
| **New here** | Product as countable pieces, tearing a bud, bag appeal, and shake that comes from your own hands |
| **Size** | 3 to 5 days on top of feature 9 |

## How it plays

Kai wants an eighth. The tray holds one fat top bud, a handful of middle-sized ones and a scatter of small ones. You drop the top bud on the scale. The digits flicker and settle on 2.9. You add a middle bud and the scale reads 3.8, which is too heavy, so you take it off again. Two small ones bring it to 3.4, and one more small one makes 3.5. You seal it.

Nadia comes next. She notices how a bag looks, so you want to give her the big top bud whole, and you hunt for small buds to make up the rest. Lenny doesn't care how it looks, but he weighs every bag at home, so for him you grab whatever is left and tear one bud in half to land exactly on 3.5. A few crumbs fall into the corner of the tray as you tear.

By the end of the harvest you have a little pile of crumbs and a choice: top up a light bag with them, or keep them for later.

## The rules

**Buds.** At harvest the server splits the plant's dry weight into buds. Sizes follow a lopsided spread with many small buds and a few big ones, which is how real plants look: a few big tops and a lot of smaller buds lower down. The middle bud size depends on the plant's health and light, so good care pays off a second time at the scale.

**What a quick model says.** I split 2,000 simulated harvests and bagged them as a player would: biggest bud that still fits first, then small ones to top up, tearing one only when nothing else lands on 3.5. The harvest weights are the plant simulation's measured ones from [Data/README.md](../../Data/README.md).

| Plant | Buds | Biggest bud | Eighths | Bags that need a tear | Buds in a bag |
| --- | --- | --- | --- | --- | --- |
| Well kept, 19.5 g | about 19 | about 3.2 g | 5 | about 1 in 3 | 3 to 4 |
| Half kept, 12 g | about 20 | about 1.9 g | 3 | about 1 in 9 | about 5 |

That gives a trade-off from one number: big buds are prettier and harder to weigh, while small buds weigh easily and look worse. It also means a better grower meets a harder puzzle with a better prize, which is the right way round.

**Tearing.** Hold the use key on a bud over the tray. It splits in two, and 5% of its weight falls as crumbs (`TearCrumbPercent`). In the gray box it splits at a random point between 30% and 70%. Later the player can choose where.

**The scale.** It reads in steps (`ScaleStepGrams`: 0.1 g for the pocket scale, 0.01 g for the jeweler's scale) and takes a moment to settle (`SettleSeconds`, a new column). The server knows the true weight and the screen shows the rounded one, as version one already requires.

**Bag appeal.** This is the share of a bag's weight that is whole buds, plus a small bonus when its biggest piece is over 1.5 g. Torn pieces count half and crumbs count nothing. Each customer weighs appeal by their `LookWeight`: Nadia's is 0.4, and Lenny's and Kai's are 0.2.

- In version one there is only the Good grade, so appeal changes only what the customer says ("Nice. Big ones." or "Did you sweep this off the floor?").
- From version 4 it feeds the `BetterThanUsual` and `WorseThanUsual` trust events that `DT_TrustEvents` already has.

**Shake.** Crumbs pile up in the tray. In version one they can go into a bag to make weight, with low appeal. From version 4, Shake is its own grade (0.4 in `DT_GradePrices`), sold cheap in a bag or rolled into [pre-rolls](../../Plugins/FeloniousSim/README.md#how-pre-rolls-work-in-short), which have a small fixed price of their own.

**Nothing disappears.** Grams in the tray, plus grams in bags, plus crumbs, always equal the grams harvested. That is the automated test.

## How it connects

- **Growing:** healthy plants grow bigger buds. Harvest timing (#16) can later change how dense they are.
- **Economy:** bag appeal is a second thing to be good at besides exact weight. Nadia rewards it and Lenny ignores it, so serving each regular well means bagging differently for each.
- **Story:** two new bark situations, `BagLooksGreat` and `BagLooksRough`, give each regular a line about the look.
- **Hours in the day (M8):** a bag of 5 small buds takes longer than a bag of 3 big ones, which gives a hired trimmer or bagger a clear value later.
- **Nerve (M9):** shaky hands make the pinch wider.

## Data it needs

| Table | New columns | Meaning |
| --- | --- | --- |
| `DT_PlantRules` | `BudMedianGrams`, `BudSpread`, `HealthBudSizeEffect` | Typical bud size, how uneven buds are, and how much health changes size |
| `DT_PlantRules` | `TearCrumbPercent` | Share of a torn bud that falls as crumbs |
| `DT_Equipment` | `SettleSeconds` | How long a scale's reading takes to settle |
| `DT_Barks` | situations `BagLooksGreat`, `BagLooksRough` | One or two lines for each regular |

## Build it small

- **Plain C++ first.** A function takes a harvest weight, a health value and a seed, and returns a list of bud weights. The automated test runs it 1,000 times. The current `UProductBatchComponent` keeps a total in grams; the bud list can sit on top of it as the batch's pieces, so taking product becomes "take these pieces".
- **Server in charge.** The client asks "put bud 14 on the scale" or "tear bud 14"; the server moves the weight and says what the scale reads.
- **Gray box.** Each bud is a small sphere scaled by the cube root of its weight, so size on screen tracks weight. The tray shows at most 30 pieces, and crumbs under 0.2 g show as one pile.

## Done when

- The automated test splits 1,000 harvests, and every one adds up to the harvested weight within 0.01 g.
- In the editor you make one exact eighth from whole buds and finish a second by tearing a bud, and crumbs appear in the tray. The debug readout of tray, bags and crumbs adds up to the harvest weight. In the two-player test, player 2 sees the same buds move.

## Risks

- **Fiddly at scale.** Twenty buds is fun; two hundred is not. When plants get bigger, add a scoop for small buds, and let automation (M8) take bagging over in the late game, which is when the job should change anyway.
- **Version one scope.** If feature 9 runs long, keep the simple continuous pinch for the fun check and build this in version 4. Nothing else in version one depends on it.

**Content rules:** buds and weights are generic and teach nothing about growing (rule 1).
