# What goes wrong with a grow: the plan

**Status: a plan, paused on 21 December 2026 before any code was written.** Nothing on this page is built or tested, and every number is a first guess. It covers #14, #15, #133, #289 and #290 from [the demo plan](../one-room-demo.md).

## The idea

The closet's air is worked out once per in-game hour: how hot, how damp, how still. Mold, pests and feeding problems grow when the air, the soil or the food suits them, and fade when it doesn't. Nothing is a dice roll, so every problem has a cause the player can find and fix. A moldy batch reaches the customer, who gets sick and remembers.

## When each part switches on

| Part | From demo version |
| --- | --- |
| Burnt tips curl as well as turn brown | 1 (a look, not a rule) |
| A plant cut while its pot is soaked gives a batch with some mold, so the bad batch scene can happen | 3 |
| Customers get sick from a moldy bag, and the regulars remember | 3 |
| Room air, pests, mold on the plant, soil pH, and drying in the room's air | 4 |

Versions 1 and 2 must play exactly as they do now. Record a fingerprint of today's plant and batch numbers first, then test against it.

## The nine problems

These row names are agreed with the story thread. They go in a new table, `DT_GrowProblems`, next to the plant tables.

| Row | Cause | Shape sign | What fixes it |
| --- | --- | --- | --- |
| `Hungry` | Soil food runs out | Lowest leaves drop | Feed it |
| `FeedBurn` | Too much plant food | Leaf tips curl | Flush the pot with water |
| `PhLockout` | Soil pH drifts, from tap water and plant food | New leaves twist | Test and fix the pH. More food makes it worse |
| `HeatStress` | A strong lamp in a shut closet | Leaf edges fold up like a taco | Exhaust fan, open door, weaker lamp |
| `SpiderMites` | Hot, dry air | Fine webbing, pale specks | Wipe the leaves, predator bugs, leaf spray |
| `FungusGnats` | Soil that never dries on top | Tiny flies over the pot | Let it dry, sticky traps |
| `PowderyMildew` | Damp, still air | Raised white patches | Fan, wipe the leaves, leaf spray |
| `BudRot` | Damp, still air around full buds, worst with the lamp off | Gray fuzz on a sunken bud | Cut it out and lose those buds, dry the air |
| `RootRot` | Roots kept soaked | Hangs limp in wet soil | Let the pot dry out |

Leaf spray late in flower stays on the buds and costs smoothness and safety. A data check should refuse a problem with no shape sign, the way `SeenAs` works for sounds.

## Names already promised to other threads

- **Story:** `Grow.Trouble.<Row>` is sent the first time a sign can be seen, once per problem per plant, and again if the problem is cured and comes back. `Grow.Plant.Recovered`, `Product.Batch.Bad`, `Product.Batch.ThrownOut`, `Product.Batch.Kept` and `Cure.Jar.Opened` keep their meaning. `Cure.Jar.Damp` is new: the jar is damp but not moldy yet. I also said I would update the "Not built yet" paragraph in `Data/Story/README.md`.
- **Repairs:** the room takes `PlantSim::FRoomGear` from `Public/Growing/GrowRoom.h`, with `float Airflow` (0 still, 1 the clip fan), `float CoolingWatts`, `float LampWatts`, `bool bLampOn`, `float GearWatts` and `bool bDoorOpen`. Gear wearing out is theirs, not ours.

## How it fits the code

- `Growing/GrowRoom.h` and `.cpp`, plain C++ in `namespace PlantSim`, with a new table `DT_GrowRoomRules` (one row per `DT_PlantRules` row) and a table for the fixes. Follow the strains pull request (#35) for the switch, the columns and the test layout.
- `AdvanceGameHour` gets one optional last input: a condition score, a water use factor and a food reach factor. Left out, it changes nothing.
- The room and each plant's problems are records of their own, beside `FPlant`, with their own save sections.
- Bud rot at harvest becomes `MoldDays` on the batch, which already lowers Safety. Leaf spray needs one new batch field, the next free save number (16).
- Bags carry their Safety to the sale. A regular who gets sick is saved, so a reload can't undo it, and it raises `SoldBadBatch`, which is already in `DT_TrustEvents`.
- The air must settle toward a target each hour, never overshoot, and never go negative.

## Order of work

1. Fingerprint of today's plant and batch numbers.
2. Room air, then the plant's new input.
3. The nine problems and their signs, then the fixes.
4. Drying and curing in the room's air, and the version 3 soaked harvest.
5. Sick customers and the regulars' memory.
6. Saves, data checks, balance tests and the docs.

Balance tests to write: a careful grower loses little; a shut, still, soaked closet gives a bad batch; an exhaust that dies in flower cuts the crop but doesn't zero it; and a careful second grow sells for clearly more than a careless first.
