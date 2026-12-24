# Product data

The tables behind the invented product line: what each product is, who buys it, what it does to them, how it's made and what it leaves for the police. The design, with the reasons and a release for each part, is [docs/design/products.md](../../docs/design/products.md).

**Nothing reads these yet except the tools.** The first product arrives in Update 1, so version one doesn't import them and they have no Unreal row structs. This page is the column reference until the model is built. `python3 Tools/check-data.py` checks the columns, links and design rules, and `python3 Tools/products.py` plays the numbers.

**All of it can be undone.** Whether lab products are invented is still the director's decision (K1 in the design). Until then these rows stay in this folder, and none of them has been added to the game's own recipe, item, customer or evidence tables.

Every row has a `Release`, the roadmap update that first uses it. A row can only point at rows from the same release or earlier. Money is in dollars, `Percent` columns run from 0 to 100 (a change can be below 0), `Times` columns multiply (1 changes nothing), and chances run from 0 to 1.

## The words these tables may use

Content rule 2 is checked here by a machine as well as by people. No cell a player could read may name a pill, powder, crystal or anything like it, a way of swallowing or injecting something, a chemist's word or a real unit; `Tools/check-data.py` refuses it. Before a new product name goes in, search for it as a street name, a cannabis brand, a sweet and a drink. Write down only that it was checked, never the real names it was checked against.

## DT_Products: what each one is

`Flower` is the yardstick: the plant the game already has, as a quarter ounce at Good, so every new product can be measured against it. Its real numbers live in the economy and plant tables.

| Column | What it means |
| --- | --- |
| `MadeFrom` | The release from which you can make it yourself. Before that a crew has to supply it. |
| `DisplayName`, `UnitName`, `Feeling`, `PlayerText` | What the player reads: the name, what one is called, what it sells and what it is |
| `Family` | Plant, Riverwork (made from silt) or Cellar (grown in a clean room) |
| `Use` | How a customer uses it. Only the plant can be Plant or Eaten. Everything invented is Worn, Held, Lit, Hung, Opened or Watched. |
| `Problem` | The kind of problem it gives you. Yardstick is flower and Fake is Dry Spell; the script treats those two differently. |
| `Tell`, `CostToRegulars` | How police and rivals recognize it, and what it takes from people who keep buying |
| `PriceUSD`, `WholesaleUSD`, `BuyInUSD` | One unit at Good: on the street, sold in bulk, and bought in bulk (0 if nobody sells it to you) |
| `UnitsPerOrder`, `OrderMinutes` | A usual order, and in-game minutes to deliver one |
| `SellerSharePercent` | What a host keeps of each sale |
| `LitersPerUnit` | Room it takes in a bag, a trunk or a stash |
| `GramsCountAs` | The weight one counts as when a charge goes by weight |
| `LoudnessTimes` | Noise a sale makes for police, against a sale of flower |
| `NewCustomersPer100` | New customers for each 100 sold |
| `HurtPer1000` | People who need a hospital for each 1,000 sold |
| `RegularSlipPercent` | How much of their life a weekly buyer loses in the end, for comparing products |
| `KeepsDays` | Days before it's worth less |
| `WeighsMost` | What its buyers judge first: Purity, Consistency, Look or Safety |

## DT_ProductEffects: what it does to the customer

| Column | What it means |
| --- | --- |
| `When` | Evening (while it lasts), NextDay, or Regulars (builds up in people who buy every week) |
| `Stat`, `ChangePercent` | The customer's number and how far it moves. All but Mood are columns of `DT_Customers` or the regulars' memory. There is no word here for the player, and there never is (content rule 3). |
| `LastsHours` | In-game hours, or 0 for Regulars, which lasts as long as they keep buying |
| `PlayerSees` | The line that shows it |

Every product needs an Evening row and at least one row that costs the buyer something. A regular who's slipping is never worth more than a steady one: for each product, the Regulars changes to orders, order size and budget multiply to 1 or less.

## DT_ProductBuyers: who buys it

| Column | What it means |
| --- | --- |
| `DisplayName`, `BuysWhen`, `Why` | Who they are, when they text and what they'd say if you asked |
| `District`, `Place` | Where, as rows of [`DT_Districts` and `DT_Places`](../World/README.md). None means anywhere in the district. |
| `Channel` | Delivered, Party (a host sells it on), Counter (over a shop's counter while it's legal, by hand after) or Wholesale |
| `Profile`, `MinAge` | What kind of buyer, and the youngest anyone in the group is. Never under 21. |
| `Buyers`, `UnitsPerWeek`, `PriceTimes` | How many people, what each buys in an in-game week, and what they pay against `PriceUSD` |
| `NewMoneyPercent` | The share of this money that nobody was spending on flower before. The rest comes out of what the district already spends. |

## DT_ProductRivals: what the crews do with it

`Does` is Supplies (you buy from them), Sells, Copies or Taxes. `PriceTimes` is their price against yours, `SharePercent` the buyers they hold, `Move` the row of [`DT_RivalMoves`](../Rivals/README.md) it goes with, and `PlayerSees` and `YouCan` are the sign and the answer.

## DT_ProductEvidence: new kinds of evidence

The same columns as [DT_CaseEvidence](../Law/DT_CaseEvidence.csv), explained in [CaseModel.h](../../Plugins/FeloniousSim/Source/FeloniousSim/Public/Case/CaseModel.h). A new kind of evidence needs code, so these wait here. When the case file learns one, its row moves to `DT_CaseEvidence` and leaves this table; the data check refuses the same name in both.

## DT_ProductListing: before and after the vote

The weeks in which Passenger turns from legal to a crime, in `StepOrder`. `StartsDay` counts from the day it first appears in town, `bLegal` says which side of the line it's on (while it's legal, a sale adds nothing to the case, so `LoudnessTimes` is 0), and `PriceTimes`, `DemandTimes` and `LoudnessTimes` multiply its row in `DT_Products`, which holds the numbers once it has settled down.

## DT_ProductAging: what waiting is worth

What a tin of Last Summer sells for at each age in weeks, against its four-week price, and what the buyer says. Between two rows the price moves in a straight line.

## DT_LabItems, DT_LabStations: what the lab needs

| Column | What it means |
| --- | --- |
| `Kind` | Silt, Starter (the old jar: needed and never used up), Waste or Carrier (the cord, clay, jars, cards and tins the silt goes into) |
| `SoldBy`, `PriceUSD` | A row of `DT_Places` and the price, or None and 0 |
| `KeepsDays`, `SizeLiters` | How long it lasts and the room it takes |
| `bWithLabUnlock` | The bench comes with the lab the retired cook sets up (`Lab_OldCook` in [DT_Unlocks](../Progression/DT_Unlocks.csv)). Its price is for a second one. |
| `PowerWatts`, `NoiseDb` | While it runs, for the bill and the neighbors |

## DT_LabRecipes, DT_LabSteps: how it's made

The same shape as [DT_Recipes and DT_RecipeSteps](../Crafting/DT_Recipes.csv), with these columns added:

| Column | What it means |
| --- | --- |
| `RestHours`, `PowerHours` | How long it waits after your work, and how long the station draws power |
| `TaughtBy`, `MinSkillLevel` | Who gives you the sheet, a row of `DT_Contacts`, and the skill it asks for |
| `SheetUSD`, `Favor` | What the sheet costs, in money or a favor |
| `Control` | The crafting controls, plus Heat (into a band and hold), Pour (one steady speed) and Color (stop at the right moment) |
| `Target`, `PerfectBand`, `Window`, `HazardBeyond` | Marks from 0 to 100 on the bench's own gauge, never a real unit. Perfect inside the band, worth nothing at the window, and the hazard past `HazardBeyond` on the high side. |
| `WorldShift` | How far the target moves from one new game to the next, so a guide can't give it away |
| `bBlankOnSheet` | The teacher's sheet leaves this mark out |
| `bCanRework`, `ReworkYieldCostPercent` | Whether a bad try can be done again, and what that wastes |
| `Cue` | What you see or hear when it's right |

## DT_LabHazards: what goes wrong

`BatchLostPercent`, `HoursLost` and `DamageUSD` are what it costs you. `HeatEvent` and `Evidence` are who notices. `BecomesProduct` turns the whole batch into another product, which is how a cracked batch of Warm Spell becomes Dry Spell. A hazard can cost the player time and money, and never does anything else to them.

## DT_LabSources: where silt comes from

| Column | What it means |
| --- | --- |
| `Block`, `Crew` | A row of `DT_Blocks`, and the crew that controls it, or None |
| `BucketsPerWeek`, `PriceUSD`, `WorkMinutes` | The most you can get, what a bucket costs and how long it takes to fetch |
| `Grade` | How good it is, from 0 to 1. It counts for `SiltSharePercent` of a batch. |
| `WatchedChance`, `WatchedEvidence` | The chance each trip is noticed, and what that leaves |
| `HeatEvent` | The noise of getting it |

## DT_LabBatches: how much at once

`OutputTimes` multiplies what goes in and comes out, `WindowTimes` how forgiving each step is, `WorkTimes` your minutes and `TrailTimes` what's left for the police. The `Full` row is 1 everywhere. `MinSkillLevel` is the Chemistry it takes to try.

## DT_LabRules: the rest

One row, `Standard`.

| Column | What it means |
| --- | --- |
| `SiltSharePercent` | How much of a grade is the silt. The rest is your hands. |
| `MaxMarketSharePercent`, `ShareRisePointsPerWeek` | The most of a product's buyers you can reach, and how fast |
| `MaxNewMoneyPercent` | A design rule: the most new products may add to what a town spends on flower |
| `HurtTellsOthers`, `RegularsLostPerHurtPercent` | Buyers who stop for each person hurt, and the share of your other regulars who go quiet |
| `JarFeedDays`, `JarDiesAfterDays`, `JarSplitDays` | Looking after the old jar |
| `JarDriftPercentPerBatch`, `JarYoursAtPercent` | How fast its signature becomes yours, and when it counts as yours alone |
| `JarNamePricePercent`, `JarSharedCountsForPercent` | What a name of your own adds to the price, and how much a match counts while you still share one |
| `NewColorQuietDays` | Days nobody recognizes a new thread color |
| `TapTestSeconds`, `SmashMinutes` | How long it takes to test a bead, and to destroy a batch |
