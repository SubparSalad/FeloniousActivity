# Felonious Sim

The game's simulation code: the plant, and the heat that builds up around the player's home. It is a plugin inside the project, so it can grow on its own and be tested without opening Unreal.

**Status:** the plant model and the heat model are written and tested (`bash Tools/test-sim.sh`, 69 tests). The Unreal parts (the plant's two components and the data table rows) have not been built in Unreal yet. The plugin is switched off until build week 5, so it can't break the project before then. Heat belongs to demo version 2, so nothing in version one uses it.

## What's in it

| Part | File | What it does |
| --- | --- | --- |
| Plant model | `Source/FeloniousSim/Public/Growing/PlantModel.h` and `Private/Growing/PlantModel.cpp` | The rules of the plant in plain C++, with no Unreal code: growth stages, water, light, food, stress and health, harvest, drying, curing and the quality report card. Every in-game hour it moves the plant forward one step. |
| Data checks | `Public/Growing/PlantModelColumns.h` | Lists every number the model reads from the data tables, with a sensible range, and catches mistakes such as a comfort band that ends before it starts. |
| Data table rows | `Public/Growing/PlantDataRows.h` | The row types for the data tables `DT_PlantStrains` and `DT_PlantRules`, and the types Blueprints see. |
| Plant component | `Public/Growing/PlantGrowthComponent.h` | Goes on the pot Blueprint (`BP_Plant`). Runs the plant on the server and sends every player what the plant looks like. |
| Batch component | `Public/Growing/ProductBatchComponent.h` | Goes on whatever holds harvested buds (a drying line, a jar). Runs drying and curing, and hands out buds for bagging. |
| Heat model | `Public/Heat/HeatModel.h` and `Private/Heat/HeatModel.cpp` | The rules of heat in plain C++, with no Unreal code: what raises suspicion (smell, light, noise, visitors, sales, the power bill and what people see), how it fades, and what each heat level sets off. Demo version 2. |
| Heat data rows | `Public/Heat/HeatDataRows.h` | The row types for `DT_HeatEvents`, `DT_HeatLevels` and `DT_HeatRules`, and the step that copies them into the heat model. |
| Tests | `Tests/` | Grows every strain for hundreds of in-game days, plays 14-day demo runs with real plants and customers, and checks the results. |

The numbers live in two CSV files at the top of the repository, never in the code:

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

## How heat works, in short

Heat is version 2 of the one-room demo, "Someone is watching". Its goal: a player who gets caught can say what gave them away.

- **Marks that fade.** Each time somebody notices something, a mark goes on a list: what it was, how much heat it added and when. A sale at the door adds 1.5 and is forgotten in 3 days; a sale to the undercover buyer adds 25 and takes 30 days, because it is in a case file. Heat is the sum of what is left of every mark, so the list itself is the "what gave you away" screen.
- **Hourly leaks.** Every in-game hour the grow's smell in the hallway adds heat (the plant model reports the smell, and the closet door, a carbon filter or a jar each cut it). At night, a lit grow seen through the window and machines louder than the night limit add heat too. Sound adds up the way it does in real life: two 35 dB fans make 38 dB, not 70.
- **The door.** Every handover adds a little, a late-night visit and a new face add more, and too many visitors in one day add more again.
- **Levels and responses.** Heat sits in a level from `DT_HeatLevels`: Calm, Noticed, People are talking, Watched, Police at the door, Raided. Every morning the level can set off one thing for the day: the neighbor's comment, the inspection notice, a patrol car slowing down, a knock, the warning ending. At most one a day, and a warning can't be skipped: if heat jumps straight to the knock level, the inspection notice still comes first, and the knock can only come on a later day.
- **The inspection.** The inspection notice announces an inspection for two days later at 10:00 (`DT_HeatRules`), and the date is kept in the heat state so a save keeps it. When the inspector knocks, the game plays the visit and tells the model two things: could the inspector see the grow, and how strong is the smell in the room. A grow in sight is found (`GrowSeen`). Otherwise a room at or above the odor limit fails (`Failed`), and anything less passes (`Passed`). Smell adds landlord heat in proportion, so even a pass with a faint smell adds a little, and a grow in sight adds three times as much as a failed smell test.
- **The knock.** A knock gives the player 30 real seconds to hide (`KnockHideSeconds`; the game times it). Then the model takes two answers: did the door open, and was anything in sight. Staying quiet changes nothing, and the deputy leaves a card (`Ignored`). Opening on a clean room takes a quarter off all heat, every cause by the same share (`Passed`). Opening with anything in sight ends the run (`Caught`).
- **For the dialogue.** The game can ask for the first time each cause was noticed (`NoticedMask`, for `Heat.Noticed.` events), the biggest causes overall (`TopCauses`, for the deputy and the end card) and the biggest causes one witness noticed (`TopCausesNoticedBy`, for the neighbor's comment).
- **The day's summary.** The model keeps each day's log: heat at wake-up, what each cause added, visitors and close calls. It also keeps a run-long total per cause for the ending.
- **Saved and repeatable.** The heat state is plain data, its random rolls come from a stream stored inside it, so a save can't re-roll a patrol, and the same seed with the same play gives the same run.

What the tuning tests measured with the real plants and the demo's customers over 14 days: an unfiltered Rent Party peaks at about 36 (an inspection notice, no patrol), the fan and carbon filter keep it near 13, Short Notice peaks near 22 and Quiet Neighbor near 18. Two sales to the undercover buyer reach about 60 (patrols); an unfiltered Rent Party plus those two sales reaches about 84, and the police knock in about a third of those runs. A raid at 100 needs more mistakes still. The unfiltered Rent Party is inspected on day 13, when its buds are drying: a shut closet passes, and an open one takes heat from about 26 to about 62, which brings patrols. After a clean door, heat stays below the knock level for the rest of the demo.

### Heat in Unreal (demo version 2)

Only the data rows are written. The heat component comes when version 2 starts, because it hangs off things that don't exist yet: the game clock (build week 4), the shared event list and the selling code. It will hold the heat on the server, tick once per in-game hour (once for each hour skipped by sleeping, in order), take the plant's `On Smell` event and the gear in the room, hear the economy's `VisitorArrived` and `SaleCompleted` events, and turn each day's response into a Blueprint event the level can play. The dialogue listens for these event names (see "How heat plays" in `Data/Story/README.md`): `Heat.Noticed.` plus a `DT_HeatEvents` row the first time it adds heat, `Building.Inspection.Announced` with the notice, `Visitor.Arrived.Inspector` when the report says `bInspectionNow`, then `Building.Inspection.Passed`, `Failed` or `GrowSeen` from `ResolveInspection`, `Heat.Knock.Police` for a knock, then `Heat.Knock.Ignored`, `Heat.Knock.Passed` or `Demo.Ending.Caught` from `ResolveKnock`, and `Heat.Raid.Started` for the warning ending.

## Run the tests on your PC

```fish
bash Tools/test-sim.sh
```

It needs a C++ compiler, which CachyOS has once `base-devel` is installed (`sudo pacman -S --needed base-devel`). It takes a few seconds and ends with `61 of 61 tests passed.` GitHub runs it on every push too.

## Switch it on in Unreal (build week 5)

These steps are written ahead of time and haven't been tried in the editor yet. Claude will help with any build errors.

1. **Enable the plugin.** Close the editor. In `FeloniousActivity.uproject`, add `{ "Name": "FeloniousSim", "Enabled": true }` to the `Plugins` list (or ask Claude to). Then run `bash Tools/generate-project-files.sh` and `bash Tools/build-editor.sh`, and open the editor with `bash Tools/open-editor.sh`. Under **Edit → Plugins**, **Felonious Sim** should now show as enabled.
2. **Import the data tables.** In the Content Browser, open `Content/FeloniousActivity/Data`, click **Import**, and pick `Data/Growing/DT_PlantStrains.csv`. Choose **DataTable** with the row type **Plant Strain Row**. Do the same for `DT_PlantRules.csv` with **Plant Rules Row**. Keep the names `DT_PlantStrains` and `DT_PlantRules`. After editing a CSV later, right-click the table and pick **Reimport**.
3. **Give the pot a plant.** Open `BP_Plant`, click **Add**, and add **Plant Growth**. In its Details panel set **Strain** to `DT_PlantStrains` / `ShortNotice` and **Rules** to `DT_PlantRules` / `VersionOne`.
4. **Try it with the test clock.** Still in the Details panel, tick **Run Own Clock** and set **Real Seconds Per Game Hour** to `0.5`. In the Event Graph, use the component's **On Look Changed** event to scale the plant mesh by **Size** and print **Stage**. Press **Play**: the plant should sprout, grow and turn Ripe in about 45 seconds. It needs light, so call **Set Lamp** on Begin Play with the starter lamp's numbers (Light Output `0.35`, Best Distance Cm `40`, Burn Distance Cm `25`), a height of `90` and Lamp On ticked. At 90 cm it ripens on a weak light, small. Try `45` too: the leaf tips burn as it grows into the lamp, and it dies after about three game days. Raising the lamp as the plant grows gives the best harvest; that comes with the lamp controls.
5. **Two players.** In the Play menu, set **Number of Players** to 2 and **Net Mode** to **Play As Listen Server**. Both windows should show the plant at the same stage and size. Only the server window changes it: a client calling **Add Water** directly does nothing, which is correct. Players will act through server-checked abilities later.

## What hasn't been tested in Unreal yet

Everything Unreal-specific: building the plugin, the data table import, the components in the editor and in play, and replication to a second player. The plant model those parts call is fully tested.
