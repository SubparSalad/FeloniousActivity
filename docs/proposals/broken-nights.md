# Broken nights

**Status: design version 2, written and tested in the simulation. Version 2 changed how a night is judged (rule 2) after a review found that version 1 could miss a short night or count one twice. Nothing in Unreal draws the male flowers yet, and the plant component has no genes yet, so the seeds only exist in the simulation.** Every number is a first guess until somebody plays it. It only touches strains that flower by light, so version one, which grows an autoflower, is unchanged. How the code works is in [the plugin's README](../../Plugins/FeloniousSim/README.md#how-the-plant-works-in-short).

## The idea

Once a plant is flowering, its dark hours are not to be touched. A lamp left on, a timer set to long days, or a light switched on in the dark hours breaks the night. Break it a few times and the plant grows a few male flowers among its buds. Leave those for a day and they open, and the plant seeds itself: lighter, weaker buds full of seed.

- **What the player does:** sets the timer to 12 on and 12 off, and then leaves the dark alone until harvest.
- **What the player feels:** the closet has a rule now. Checking on the plants at the wrong hour is a risk, and the mistake shows on the plant.
- **What the player risks:** part of the harvest's weight and strength, and seeds in the bag. What they gain by accident: seeds that are nearly all female.

## The rule

1. **Who it applies to.** A plant that flowers by light (`Photoperiod`), from the hour it starts flowering until it is ripe. Autoflowers ignore it, as the books say they should. Males ignore it too: they have pollen sacs anyway.
2. **A broken night.** A whole night is `24 - FlowerTriggerLightHours` unbroken dark hours (12 today). Within 24 in-game hours of the end of each whole night the plant must finish the next one. If it doesn't, that was a broken night, and so is every further 24 hours without one. So a lamp on for one hour anywhere in the dark, a night cut short at either end, and a timer left on 18 hours all count, each once per night. A steady 12 on, 12 off never counts, whatever hour it starts, and neither does a longer night or a shorter day.
3. **Night trouble.** Each broken night adds to a meter from 0 to 1 called night trouble, and each good night takes a little off. A stable strain needs `BrokenNightsToMaleFlowers` broken nights to fill it. An unstable one needs fewer, down to `UnstableStrainNightShare` of that at Stability 0.
4. **Male flowers.** When the meter is full the plant grows male flowers. They show on the plant and they take `MaleFlowersOpenGameDays` in-game days to open.
5. **Picking them off.** Before they open the player can pick them off. That saves the buds, but the meter stays full, so the next broken night brings them back. Only good nights bring the meter down.
6. **Seeded.** When they open, the plant is seeded with its own pollen. This is the seeded-buds rule the game already has for pollen from a male: from that hour on `SeededYieldLoss` of the bud growth goes into seeds, strength drops by up to `SeededPotencyLoss` (less the later it happens), and the buds hold `SeedsPerSeededGram` seeds per gram grown since. An open male flower sheds pollen like a male does, so it can seed other flowering females too.
7. **The seeds.** The pollen came from a female, so her seeds are female as often as feminized seed is (`FeminizedFemaleChancePercent`). They are her own genes crossed with themselves, which costs vigor as inbreeding already does.

## Numbers

| Number | Table | VersionOne | Demo | Standard | Why |
| --- | --- | --- | --- | --- | --- |
| `BrokenNightsToMaleFlowers` | `DT_PlantRules` | 0 (off) | 1 | 3 | Horticulture says two or three broken nights in a row change the plant. Demo plants flower in about 3 in-game nights, so each night is a third of flowering: with 2, the flowers opened the hour the plant was ripe and nothing was lost. |
| `UnstableStrainNightShare` | `DT_PlantRules` | 0 | 0.25 | 0.25 | Assumption. Gives Quiet Neighbor and Rent Party 3 nights and Bagseed 2 on the Standard row. On the Demo row every strain needs 1. |
| `GoodNightFade` | `DT_PlantRules` | 0 | 0.5 | 0.5 | Assumption: two good nights forgive one broken one. |
| `MaleFlowersOpenGameDays` | `DT_PlantRules` | 0 | 1 | 1 | The same in-game day the player gets to spot a male. |

`0` in `BrokenNightsToMaleFlowers` switches the rule off, and `1` makes a single broken night enough for every strain. The seeded-bud numbers stay in `DT_GeneticsRules` and are not changed.

### What it costs

Computed by the test "broken nights cost weight and strength" in `StrainGeneticsTests.cpp`: one seed of each strain grown twice with the same care, once with every night whole and once with the lamp switched on for an hour in the dark on the first nights of flowering, which is the worst time for it.

| Row | Strain | Broken nights | Seeded this far into flowering | Dry weight | Strength | Seeds |
| --- | --- | --- | --- | --- | --- | --- |
| Standard | Quiet Neighbor | 3 | 26% | 47.9 g, was 66.3 g | 14.2%, was 18.3% | 71 |
| Standard | Rent Party | 3 | 22% | 72.7 g, was 102.3 g | 15.8%, was 20.6% | 113 |
| Standard | Bagseed | 2 | 19% | 19.3 g, was 27.5 g | 10.4%, was 13.7% | 31 |
| Demo | Quiet Neighbor | 1 | 72% | 64.5 g, was 71.8 g | 16.8%, was 18.3% | 36 |
| Demo | Rent Party | 1 | 63% | 95.9 g, was 110.8 g | 18.3%, was 20.5% | 71 |
| Demo | Bagseed | 1 | 71% | 26.3 g, was 29.3 g | 12.5%, was 13.7% | 15 |

One broken night fewer costs nothing at all, and so does picking the flowers off and fixing the timer: both crops weigh and test exactly as the unbroken one does. Later in flowering the same mistake costs less, because less of the plant's growth is still ahead of it.

## What the player sees, in time to act

| When | Sign | What they can do |
| --- | --- | --- |
| 24 in-game hours after its last whole night ended, which on a steady timer is the morning after the broken night | A signal from the plant (`NightBroken`), for a line on the phone or the notebook. The meter is read from the plant (`NightTrouble`); in the debug room `fa.Nights` shows it | Fix the timer. Good nights bring the meter down |
| The meter fills | Male flowers on the plant (`bMaleFlowers` in the plant's look, and `MaleFlowersOpen` from 0 to 1 as they swell) and a signal (`GrewMaleFlowers`) | Pick them off within an in-game day, or pull the plant |
| They open | A signal (`MaleFlowersOpened`). The buds fill out more slowly from here | Nothing for this plant. Move other flowering females away |

Nothing is a dice roll: the same nights always give the same result, so the player can find the cause.

## What the books say, and where this differs

The facts are in [the cannabis books page](../research/cannabis-books.md), idea 9.

- **Agrees:** flowering needs unbroken dark (Botany, Grow Bible, Horticulture). Light in the dark hours or an uneven schedule can make a female grow a few male flowers, and one of those can seed most of a crop (Horticulture). Growers check daily and pick them off, or pull the plant (Rosenthal). Unstable, hybrid and tropical strains do it most (Rosenthal, Horticulture). Seed fathered by a female's own stress flowers comes out nearly all female (Botany).
- **Differs from "any more light than 12 hours typically causes it":** Horticulture says a few minutes of light once or twice does nothing, and that it takes repeated broken nights. That is why this rule needs a few nights and forgives a slip. It is one number, `BrokenNightsToMaleFlowers`: at 1, a single broken night does it on every strain.
- **Left out, going back to leafy growth:** by the books, two or three broken nights in a row first send a flowering plant back to leafy growth for four to six weeks. The game has no way back from flowering (idea 11 on the books page), so here the plant keeps flowering.
- **Left out, other causes:** the books also blame feed burn, hunger, wrong acidity, heat swings, switching to flowering too young, damage and old age, and say it runs in families. This change wires only nights. The meter is one number, so heavy stress can feed the same meter later without a second rule. A family tendency belongs with breeding, in Update 1.
- **Game choice:** a night is an in-game night. Plants grow many times faster than real ones, so one in-game night stands for several of the plant's own. That is why the fast Demo row needs only one.

## Data, debug, saves and links

- **Inputs:** the light the plant got in each of the last 24 in-game hours (already kept), the strain's flowering type and Stability, the four numbers above.
- **Outputs:** on each plant, `NightTrouble`, `bMaleFlowers`, `MaleFlowersOpen` and the hour count `NightHours`; three signals; the male flowers and how swollen they are in the look.
- **Failure states:** the rule is off when `BrokenNightsToMaleFlowers` is 0, or the plant is an autoflower, a male or not flowering. Male flowers that showed before the plant was ripe go on swelling after it is. Numbers out of range in a save are put back in range the next hour. A plant with no light on record, as a save without its light history loads, waits for its first light like a plant that has just started flowering. A whole night is 23 hours at most, the longest a 24-hour record can tell, and a row that lets plants flower under 24 lit hours has no night to break. A plant with genetics off can grow male flowers but can't be seeded, because seeded buds live in its genes.
- **Known edges:**
  - *The night a plant starts flowering in.* A plant usually starts flowering partway through its first long night. Its hours are not counted until that night is whole or the lamp comes on, so it is never blamed for the timer it had before. A lamp check in the middle of that night still counts, 24 in-game hours after the check. A first night that only ends early, or a long day on the day it starts, is forgiven: the plant can't tell either from a change of timer.
  - *One long day counts.* A timer moved so that the lamp stays on longer than `FlowerTriggerLightHours` once is a broken night, even though the night after it is whole. The books name an uneven light schedule as a cause (Horticulture), so this stays.
  - *The signal for open flowers.* A plant loaded with its male flowers already open gives no `MaleFlowersOpened` signal. Whatever seeds plants should ask `SelfSeed` every in-game hour, not wait for the signal.
- **Debug room:** `fa.Flower` grows the plant to the hour it starts flowering, `fa.Nights 3` breaks three nights through the same rule and says where the meter stands and how long until the flowers open, `fa.PickFlowers` picks them off, and `fa.Look` shows them. [The debug room guide](../guides/debug-room.md) has the steps. On the plant component the same things are **Debug Break Nights**, **Debug Describe Nights** and the player's action, **Pick Male Flowers**.
- **Save and load:** the meter, the hours since the last whole night and the male flowers are saved with the plant, and only for a plant that has any, so every other save is byte for byte what it was. An older save loads with no night trouble. A test saves and loads a plant every hour through four broken nights and checks it against one that was never saved. The hour count is refused outside -1 to 23 (-1 is a plant waiting for its first light).
- **Links:** the seeded-buds and feminized-seed rules in `StrainGenetics`, the outlet timer (`Timer_Outlet`), and later the storm and power cut, which would break a night through no fault of the player.
