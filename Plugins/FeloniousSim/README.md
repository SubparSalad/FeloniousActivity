# Felonious Sim

The game's simulation code: the plant, and crafting (trimming, weighing and bagging, and every later recipe). It is a plugin inside the project, so it can grow on its own and be tested without opening Unreal.

**Status:** the plant model and the crafting model are written and tested (`bash Tools/test-sim.sh`, 54 tests). The Unreal parts (the plant's two components and the data table rows) have not been built in Unreal yet, and crafting has no Unreal parts yet: its row structs are in [Data/row-structs.md](../../Data/row-structs.md), and its component comes in build weeks 10 to 12. The plugin is switched off until build week 5, so it can't break the project before then.

## What's in it

| Part | File | What it does |
| --- | --- | --- |
| Plant model | `Source/FeloniousSim/Public/Growing/PlantModel.h` and `Private/Growing/PlantModel.cpp` | The rules of the plant in plain C++, with no Unreal code: growth stages, water, light, food, stress and health, harvest, drying, curing and the quality report card. Every in-game hour it moves the plant forward one step. |
| Data checks | `Public/Growing/PlantModelColumns.h` | Lists every number the model reads from the data tables, with a sensible range, and catches mistakes such as a comfort band that ends before it starts. |
| Data table rows | `Public/Growing/PlantDataRows.h` | The row types for the data tables `DT_PlantStrains` and `DT_PlantRules`, and the types Blueprints see. |
| Plant component | `Public/Growing/PlantGrowthComponent.h` | Goes on the pot Blueprint (`BP_Plant`). Runs the plant on the server and sends every player what the plant looks like. |
| Batch component | `Public/Growing/ProductBatchComponent.h` | Goes on whatever holds harvested buds (a drying line, a jar). Runs drying and curing, and hands out buds for bagging. |
| Crafting model | `Public/Crafting/CraftModel.h` and `Private/Crafting/CraftModel.cpp` | The rules of crafting in plain C++: a recipe's hands-on steps each score a number against a target window, add up to a finish from 0 to 1, can set off a hazard if overdone, and give practice toward a skill. Also version one's scale: handfuls, pinches and crumbs onto the pan, a reading rounded to the scale's step, and a sealed bag that keeps its true weight and the batch's report card. |
| Crafting data checks | `Public/Crafting/CraftModelColumns.h` | The same kind of checks for `DT_Recipes`, `DT_RecipeSteps` and `DT_CraftRules`. |
| Tests | `Tests/` | Grows every strain for hundreds of in-game days, then trims and bags the harvest hundreds of times, and checks the results. |

The numbers live in two CSV files at the top of the repository, never in the code:

- `Data/Growing/DT_PlantStrains.csv`: one row per strain (how fast it grows, how big, how strong, how thirsty).
- `Data/Growing/DT_PlantRules.csv`: the rules of biology, one row per game mode. `VersionOne` is the first playable version (plants grow 20 times faster than real, no plant food, the harvest comes off dry). `Demo` is the full one-room demo (10 times faster). `Standard` is for the full game (3.5 times faster).
- `Data/Crafting/`: recipes, their steps, the items they use and make, and the crafting rules (grab sizes and skill), described in [Data/README.md](../../Data/README.md#crafting).

## How the plant works, in short

- **Two clocks.** Chores run on in-game time: a pot dries out in about a game day and a half whatever the grow speed. Growth runs on biological time, which is game time multiplied by `BiologySpeed`.
- **The worst condition sets the pace.** Water, food and light each get a score from 0 to 1, and the lowest one limits growth.
- **Stress, then damage.** A little out of the comfort band gives stress (slower growth, a worse report card). Far out of it costs health, which comes back slowly. At zero health the plant dies.
- **The lamp matters.** Too high: slow growth and long, thin stems. Too low: burnt leaf tips within a game day. Raising it stops the burn from spreading.
- **Harvest timing.** Cut early for less weight and potency, wait too long and potency fades.
- **Report card.** Potency, aroma, look, smoothness, safety and consistency make an overall score and a grade: Exotic, Loud, Good, Mids or Shake.

Version one's first plant, Short Notice under the starter lamp, is ready on game day 3.6. Kept well it weighs about 19 g on the scale, the weight the demo's prices were set for. Neglected, about 9 g.

## How crafting works, in short

- **One number per step.** Every hands-on step ends in one number: grams on the pan, the share of clean cuts, how hard you levered. Inside the perfect band it scores 1, at the window's edge 0, and a straight line between.
- **Finish.** The steps add up to a finish from 0 to 1. A clean trim gives the batch a better Look; a careful stash conceals better.
- **Hazards come from overdoing.** Lever the board too hard and it cracks loudly (heat); leave the noodles on and the smoke alarm goes off. Falling short only costs quality.
- **Weighing is honest.** The scale rounds to its step, but the bag remembers its true weight, so a light bag is found out by the customer, not by the scale. Skill never stretches weighing.
- **Skill from version 4.** Practice raises a skill that widens windows and speeds the work. Version one grows none.

With the version one numbers, a careful player weighs an exact gram in about 9 taps, an eighth in about 11 and a quarter in about 15.

## Run the tests on your PC

```fish
bash Tools/test-sim.sh
```

It needs a C++ compiler, which CachyOS has once `base-devel` is installed (`sudo pacman -S --needed base-devel`). It takes a few seconds and ends with `54 of 54 tests passed.` GitHub runs it on every push too.

## Switch it on in Unreal (build week 5)

These steps are written ahead of time and haven't been tried in the editor yet. Claude will help with any build errors.

1. **Enable the plugin.** Close the editor. In `FeloniousActivity.uproject`, add `{ "Name": "FeloniousSim", "Enabled": true }` to the `Plugins` list (or ask Claude to). Then run `bash Tools/generate-project-files.sh` and `bash Tools/build-editor.sh`, and open the editor with `bash Tools/open-editor.sh`. Under **Edit → Plugins**, **Felonious Sim** should now show as enabled.
2. **Import the data tables.** In the Content Browser, open `Content/FeloniousActivity/Data`, click **Import**, and pick `Data/Growing/DT_PlantStrains.csv`. Choose **DataTable** with the row type **Plant Strain Row**. Do the same for `DT_PlantRules.csv` with **Plant Rules Row**. Keep the names `DT_PlantStrains` and `DT_PlantRules`. After editing a CSV later, right-click the table and pick **Reimport**.
3. **Give the pot a plant.** Open `BP_Plant`, click **Add**, and add **Plant Growth**. In its Details panel set **Strain** to `DT_PlantStrains` / `ShortNotice` and **Rules** to `DT_PlantRules` / `VersionOne`.
4. **Try it with the test clock.** Still in the Details panel, tick **Run Own Clock** and set **Real Seconds Per Game Hour** to `0.5`. In the Event Graph, use the component's **On Look Changed** event to scale the plant mesh by **Size** and print **Stage**. Press **Play**: the plant should sprout, grow and turn Ripe in about 45 seconds. It needs light, so call **Set Lamp** on Begin Play with the starter lamp's numbers (Light Output `0.35`, Best Distance Cm `40`, Burn Distance Cm `25`), a height of `90` and Lamp On ticked. At 90 cm it ripens on a weak light, small. Try `45` too: the leaf tips burn as it grows into the lamp, and it dies after about three game days. Raising the lamp as the plant grows gives the best harvest; that comes with the lamp controls.
5. **Two players.** In the Play menu, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Both windows should show the plant at the same stage and size. Only the server window changes it: a client calling **Add Water** directly does nothing, which is correct. Players will act through server-checked abilities later.

## What hasn't been tested in Unreal yet

Everything Unreal-specific: building the plugin, the data table import, the components in the editor and in play, and replication to a second player. The plant model those parts call is fully tested.
