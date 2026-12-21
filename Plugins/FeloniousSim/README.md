# Felonious Sim

The game's simulation code: the plant, and selling and money. It is a plugin inside the project, so it can grow on its own and be tested without opening Unreal.

**Status:** the plant model and the selling model are written and tested (`bash Tools/test-sim.sh`, 52 tests). The Unreal parts (the three components and the data table rows) have not been built in Unreal yet. The plugin is switched off until build week 5, so it can't break the project before then. The economy component waits for build week 14, when the phone starts buzzing.

## What's in it

| Part | File | What it does |
| --- | --- | --- |
| Plant model | `Source/FeloniousSim/Public/Growing/PlantModel.h` and `Private/Growing/PlantModel.cpp` | The rules of the plant in plain C++, with no Unreal code: growth stages, water, light, food, stress and health, harvest, drying, curing and the quality report card. Every in-game hour it moves the plant forward one step. |
| Data checks | `Public/Growing/PlantModelColumns.h` | Lists every number the model reads from the data tables, with a sensible range, and catches mistakes such as a comfort band that ends before it starts. |
| Data table rows | `Public/Growing/PlantDataRows.h` | The row types for the data tables `DT_PlantStrains` and `DT_PlantRules`, and the types Blueprints see. |
| Plant component | `Public/Growing/PlantGrowthComponent.h` | Goes on the pot Blueprint (`BP_Plant`). Runs the plant on the server and sends every player what the plant looks like. |
| Batch component | `Public/Growing/ProductBatchComponent.h` | Goes on whatever holds harvested buds (a drying line, a jar). Runs drying and curing, and hands out buds for bagging. |
| Selling model | `Public/Economy/EconomyModel.h` and `Private/Economy/EconomyModel.cpp` | Selling and money in plain C++, with no Unreal code: order texts, the knock at the door, your price and one round of haggling, the cash jar, weekly rent and the day's money. |
| Economy data rows | `Public/Core/GameRulesRow.h` and `Public/Economy/EconomyDataRows.h` | The row types for `DT_GameRules` and the economy tables, and the types Blueprints see of orders, events and the day's summary. |
| Economy component | `Public/Economy/EconomyComponent.h` | Goes on the game state. Runs selling and money on the server and sends every player the cash, the price, the open orders and what just happened. |
| Tests | `Tests/` | Grows every strain for hundreds of in-game days, plays 100 first weeks of selling from seed to rent, and checks the results. |

The numbers live in CSV files at the top of the repository, never in the code. The plant reads two:

- `Data/Growing/DT_PlantStrains.csv`: one row per strain (how fast it grows, how big, how strong, how thirsty).
- `Data/Growing/DT_PlantRules.csv`: the rules of biology, one row per game mode. `VersionOne` is the first playable version (plants grow 20 times faster than real, no plant food, the harvest comes off dry). `Demo` is the full one-room demo (10 times faster). `Standard` is for the full game (3.5 times faster).

## How the plant works, in short

- **Two clocks.** Chores run on in-game time: a pot dries out in about a game day and a half whatever the grow speed. Growth runs on biological time, which is game time multiplied by `BiologySpeed`.
- **The worst condition sets the pace.** Water, food and light each get a score from 0 to 1, and the lowest one limits growth.
- **Stress, then damage.** A little out of the comfort band gives stress (slower growth, a worse report card). Far out of it costs health, which comes back slowly. At zero health the plant dies.
- **The lamp matters.** Too high: slow growth and long, thin stems. Too low: burnt leaf tips within a game day. Raising it stops the burn from spreading.
- **Harvest timing.** Cut early for less weight and potency, wait too long and potency fades.
- **Report card.** Potency, aroma, look, smoothness, safety and consistency make an overall score and a grade: Exotic, Loud, Good, Mids or Shake.

Version one's first plant, Short Notice under the starter lamp, is ready on game day 3.6. Kept well it weighs about 19 g on the scale, the weight the demo's prices were set for. Neglected, about 9 g.

## How selling works, in short

The selling model reads `Data/Core/DT_GameRules.csv` (the `VersionOne` row) and `Data/Economy/`: `DT_Customers`, `DT_PackageSizes`, `DT_GradePrices` and `DT_Bills`. It plays features 11 to 16 of [the demo plan](../../docs/one-room-demo.md).

- **Time and money.** Time is whole in-game minutes, with minute 0 at midnight starting day 1, the same count the save and heat systems use. Money is whole cents, and cash changes hands in whole dollars, so it never drifts.
- **Wanting to buy.** Each regular's wish to buy grows at their `OrdersPerWeek`, from their `FirstDay`. When it is full, and their budget covers their usual bag, they text an order during the day (`OrderTextFirstHour` to `VisitFirstHour`) for a knock on the hour that evening. Payday refills the budget.
- **The phone.** Accept and they come; decline and they try again tomorrow. An order nobody answers expires at its visit time.
- **The door.** They wait `DoorWaitMinutes`. Hand over a bag: at or below their usual price per gram they pay; up to their haggle limit they make one counter-offer; above it they walk. Hold your price and they may walk, more likely the closer you are to their limit (`WalkAwayChanceAtLimit`); meet in the middle and they pay. A bag that looks like a smaller size is refused; one a little light gets a grumble but is paid.
- **The jar and rent.** Sales go into the jar. The phone reminds you the morning before rent, and rent comes out when its day ends. If the jar is short the run ends with an eviction (`EvictionDaysLate` 0 in version one).
- **Lines.** Every event names the situation in `Data/Story/DT_Barks.csv` to pick a line from, such as `Haggle` or `Thanks`.
- **Same seed, same week.** One random stream drives who texts when and who walks, and it is saved, so loading a save can't re-roll a customer walking away. Ticking the clock every minute, every hour or jumping a whole night gives exactly the same result.

## Run the tests on your PC

```fish
bash Tools/test-sim.sh
```

It needs a C++ compiler, which CachyOS has once `base-devel` is installed (`sudo pacman -S --needed base-devel`). It takes a few seconds and ends with `52 of 52 tests passed.` GitHub runs it on every push too.

## Switch it on in Unreal (build week 5)

These steps are written ahead of time and haven't been tried in the editor yet. Claude will help with any build errors.

1. **Enable the plugin.** Close the editor. In `FeloniousActivity.uproject`, add `{ "Name": "FeloniousSim", "Enabled": true }` to the `Plugins` list (or ask Claude to). Then run `bash Tools/generate-project-files.sh` and `bash Tools/build-editor.sh`, and open the editor with `bash Tools/open-editor.sh`. Under **Edit → Plugins**, **Felonious Sim** should now show as enabled.
2. **Import the data tables.** In the Content Browser, open `Content/FeloniousActivity/Data`, click **Import**, and pick `Data/Growing/DT_PlantStrains.csv`. Choose **DataTable** with the row type **Plant Strain Row**. Do the same for `DT_PlantRules.csv` with **Plant Rules Row**. Keep the names `DT_PlantStrains` and `DT_PlantRules`. After editing a CSV later, right-click the table and pick **Reimport**.
3. **Give the pot a plant.** Open `BP_Plant`, click **Add**, and add **Plant Growth**. In its Details panel set **Strain** to `DT_PlantStrains` / `ShortNotice` and **Rules** to `DT_PlantRules` / `VersionOne`.
4. **Try it with the test clock.** Still in the Details panel, tick **Run Own Clock** and set **Real Seconds Per Game Hour** to `0.5`. In the Event Graph, use the component's **On Look Changed** event to scale the plant mesh by **Size** and print **Stage**. Press **Play**: the plant should sprout, grow and turn Ripe in about 45 seconds. It needs light, so call **Set Lamp** on Begin Play with the starter lamp's numbers (Light Output `0.35`, Best Distance Cm `40`, Burn Distance Cm `25`), a height of `90` and Lamp On ticked. At 90 cm it ripens on a weak light, small. Try `45` too: the leaf tips burn as it grows into the lamp, and it dies after about three game days. Raising the lamp as the plant grows gives the best harvest; that comes with the lamp controls.
5. **Two players.** In the Play menu, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Both windows should show the plant at the same stage and size. Only the server window changes it: a client calling **Add Water** directly does nothing, which is correct. Players will act through server-checked abilities later.

## Switch on selling in Unreal (build week 14)

These steps are also written ahead of time and haven't been tried in the editor yet. The plugin must be on (step 1 above).

1. **Import the tables.** Into `Content/FeloniousActivity/Data`, as in step 2 above. Keep the file names.

   | CSV | Row type |
   | --- | --- |
   | `Data/Core/DT_GameRules.csv` | **Game Rules Row** |
   | `Data/Economy/DT_Customers.csv` | **Customer Row** |
   | `Data/Economy/DT_PackageSizes.csv` | **Package Size Row** |
   | `Data/Economy/DT_GradePrices.csv` | **Grade Price Row** |
   | `Data/Economy/DT_Bills.csv` | **Bill Row** |

2. **Give the game an economy.** It belongs on the game state Blueprint, so every player gets it. Until the project has one, make a stand-in: in the Content Browser, **Add → Blueprint Class → Actor**, named `BP_EconomyTest`. In its **Class Defaults** tick **Replicates** and **Always Relevant**. Click **Add** and add **Economy**. In its Details panel set **Game Rules** to `DT_GameRules` / `VersionOne`, and **Customers**, **Package Sizes**, **Grade Prices** and **Bills** to the four economy tables. Set **Seed** to `1`, so the week below plays the same every time. Drag `BP_EconomyTest` into the level.
3. **Play a week with the test clock.** Tick **Run Own Clock** and set **Real Seconds Per Game Hour** to `0.5` (a game day every 12 seconds). In the Event Graph, select the Economy component and add its **On Economy Event**. Drag off **Event**, choose **Break Economy Event**, and add a **Switch on EEconomyEventType** on **Type**:
   - **Order Texted:** call **Answer Order** with the event's **Order Id** and **Accept** ticked.
   - **Visitor Arrived:** call **Offer Bag** with the **Order Id**, **Grams** `7` and **Grade** Good.
   - **Haggle Started:** call **Answer Haggle** with the **Order Id** and **Hold Price** unticked (meet in the middle).

   Before the switch, **Print String** the event's **Type**, **Customer**, **Line**, **Bag Line** and **Amount USD** (join them with an **Append** node). Also add **On View Changed** and print its **Day** and **Cash USD**. Press **Play**. With seed 1 you should see:
   - **Day 1:** Lenny's first text (line `FirstOrder`), a knock at 9 p.m., a counter-offer of $63 (`Haggle`), then a sale at $67 (`MetInMiddle`). The jar goes from $60 to $127.
   - **Days 2 and 3:** Kai, then Nadia, each pay $35 (`Thanks`, with `HeavyBag`: 7 g is twice the eighth they asked for). **Day 4:** Lenny again, $67.
   - **Day 6:** the rent reminder in the morning ($160), and Kai buys again. **Day 7:** Lenny buys again.
   - **When day 7 ends** (about 80 seconds in): `RentTaken`, $160 out of the jar, leaving $206.

   If the numbers differ, check that Seed is 1 and the tables were imported from the CSV files unchanged, then ask Claude.
4. **Miss the rent.** After **Event BeginPlay**, add a **Delay** of `75` seconds, then call **Debug Set Cash** with `0`. Play again: Lenny's $67 on day 7 isn't enough, so when day 7 ends you see `BillMissed`, then `Evicted` (line `EvictedPlain`), and after that no more events come: the run is over. Remove the Delay when you're done.
5. **Two players.** Set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Both windows should print the same events and the same cash, the server's lines starting with `Server:` and the other's with `Client 1:`. Only the server answers orders: in the client window, the Answer Order, Offer Bag and Answer Haggle calls do nothing, which is correct. Players will act through the phone and the door, using server-checked abilities, later.

Selling isn't joined to the rest yet. The scale and the bags (build weeks 11 and 12) will pass each bag's real weight and grade to **Offer Bag**. The game clock (build week 4) will call **Advance To Minute** instead of the test clock. The save system will save the economy's state through `GetModel` and `RestoreModel` when both are merged.

## What hasn't been tested in Unreal yet

Everything Unreal-specific: building the plugin, the data table import, the components in the editor and in play, and replication to a second player. The economy's Unreal files have been type-checked against stand-in Unreal headers, which catches typing mistakes but not wrong Unreal names. The plant and selling models those parts call are fully tested.
