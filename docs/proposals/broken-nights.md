# Broken nights

**Status: design, version 1. The rule is being built on top of [the unbroken-night fix](../changes/fixed-flowering-needs-an-unbroken-night.md).** Every number is a first guess until somebody plays it. It only touches strains that flower by light, so version one, which grows an autoflower, is unchanged. How the code works will be in [the plugin's README](../../Plugins/FeloniousSim/README.md#how-the-plant-works-in-short).

## The idea

Once a plant is flowering, its dark hours are not to be touched. A lamp left on, a timer set to long days, or a light switched on in the dark hours breaks the night. Break it a few times and the plant grows a few male flowers among its buds. Leave those for a day and they open, and the plant seeds itself: lighter, weaker buds full of seed.

- **What the player does:** sets the timer to 12 on and 12 off, and then leaves the dark alone until harvest.
- **What the player feels:** the closet has a rule now. Checking on the plants at the wrong hour is a risk, and the mistake shows on the plant.
- **What the player risks:** part of the harvest's weight and strength, and seeds in the bag. What they gain by accident: seeds that are nearly all female.

## The rule

1. **Who it applies to.** A plant that flowers by light (`Photoperiod`), from the hour it starts flowering until it is ripe. Autoflowers ignore it, as the books say they should. Males ignore it too: they have pollen sacs anyway.
2. **A broken night.** Once every 24 in-game hours the plant looks at the day behind it. If its longest unbroken dark stretch was shorter than `24 - FlowerTriggerLightHours` (12 hours today), that night was broken. A lamp on for one hour in the middle of the dark and a timer left on 18 hours both count. A steady 12 on, 12 off never counts, whatever hour it starts.
3. **Night trouble.** Each broken night adds to a meter from 0 to 1 called night trouble, and each good night takes a little off. A stable strain needs `BrokenNightsToMaleFlowers` broken nights to fill it. An unstable one needs fewer, down to `UnstableStrainNightShare` of that at Stability 0.
4. **Male flowers.** When the meter is full the plant grows male flowers. They show on the plant and they take `MaleFlowersOpenGameDays` in-game days to open.
5. **Picking them off.** Before they open the player can pick them off. That saves the buds, but the meter stays full, so the next broken night brings them back. Only good nights bring the meter down.
6. **Seeded.** When they open, the plant is seeded with its own pollen. This is the seeded-buds rule the game already has for pollen from a male: from that hour on `SeededYieldLoss` of the bud growth goes into seeds, strength drops by up to `SeededPotencyLoss` (less the later it happens), and the buds hold `SeedsPerSeededGram` seeds per gram grown since. An open male flower sheds pollen like a male does, so it can seed other flowering females too.
7. **The seeds.** The pollen came from a female, so her seeds are female as often as feminized seed is (`FeminizedFemaleChancePercent`). They are her own genes crossed with themselves, which costs vigor as inbreeding already does.

## Numbers

| Number | Table | VersionOne | Demo | Standard | Why |
| --- | --- | --- | --- | --- | --- |
| `BrokenNightsToMaleFlowers` | `DT_PlantRules` | 0 (off) | 2 | 3 | Horticulture says two or three broken nights in a row change the plant. Demo plants flower in about 3 in-game nights, so 3 would never be reached. |
| `UnstableStrainNightShare` | `DT_PlantRules` | 0 | 0.25 | 0.25 | Assumption. Gives Quiet Neighbor and Rent Party 3 nights and Bagseed 2 on the Standard row. |
| `GoodNightFade` | `DT_PlantRules` | 0 | 0.5 | 0.5 | Assumption: two good nights forgive one broken one. |
| `MaleFlowersOpenGameDays` | `DT_PlantRules` | 0 | 1 | 1 | The same in-game day the player gets to spot a male. |

`0` in `BrokenNightsToMaleFlowers` switches the rule off. The seeded-bud numbers stay in `DT_GeneticsRules` and are not changed. What a broken night costs at harvest is computed by a test once the rule is built, and the result goes in this page.

## What the player sees, in time to act

| When | Sign | What they can do |
| --- | --- | --- |
| The morning after each broken night | A signal from the plant (`NightBroken`) with the meter, for a line on the phone or the notebook. In the debug room, the meter itself | Fix the timer. Good nights bring the meter down |
| The meter fills | Male flowers on the plant (`MaleFlowers` in the plant's look, from 0 to 1 as they swell) and a signal (`GrewMaleFlowers`) | Pick them off within an in-game day, or pull the plant |
| They open | A signal (`MaleFlowersOpened`). The buds fill out more slowly from here | Nothing for this plant. Move other flowering females away |

Nothing is a dice roll: the same nights always give the same result, so the player can find the cause.

## What the books say, and where this differs

The facts are in [the cannabis books page](../research/cannabis-books.md), idea 9.

- **Agrees:** flowering needs unbroken dark (Botany, Grow Bible, Horticulture). Light in the dark hours or an uneven schedule can make a female grow a few male flowers, and one of those can seed most of a crop (Horticulture). Growers check daily and pick them off, or pull the plant (Rosenthal). Unstable, hybrid and tropical strains do it most (Rosenthal, Horticulture). Seed fathered by a female's own stress flowers comes out nearly all female (Botany).
- **Differs from "any more light than 12 hours typically causes it":** Horticulture says a few minutes of light once or twice does nothing, and that it takes repeated broken nights. That is why this rule needs a few nights and forgives a slip. It is one number, `BrokenNightsToMaleFlowers`: at 1, a single broken night does it on every strain.
- **Left out, going back to leafy growth:** by the books, two or three broken nights in a row first send a flowering plant back to leafy growth for four to six weeks. The game has no way back from flowering (idea 11 on the books page), so here the plant keeps flowering.
- **Left out, other causes:** the books also blame feed burn, hunger, wrong acidity, heat swings, switching to flowering too young, damage and old age, and say it runs in families. This change wires only nights. The meter is one number, so heavy stress can feed the same meter later without a second rule. A family tendency belongs with breeding, in Update 1.
- **Game choice:** a night is an in-game night. Plants grow many times faster than real ones, so one in-game night stands for several of the plant's own.

## Data, debug, saves and links

- **Inputs:** the light the plant got in each of the last 24 in-game hours (already kept), the strain's flowering type and Stability, the four numbers above.
- **Outputs:** two new numbers on each plant, `NightTrouble` and `MaleFlowers`; three signals; `MaleFlowers` in the look.
- **Failure states:** the rule is off when `BrokenNightsToMaleFlowers` is 0, the plant is an autoflower, a male, not flowering, or has less than a day of light on record. A plant with genetics off can grow male flowers but can't be seeded, because seeded buds live in its genes.
- **Known edge:** the day is counted from the hour the plant was planted, not from midnight. A light left on across that hour falls in two days and counts twice. Right after the timer changes, the ends of two nights can count as one long night, which errs in the player's favor.
- **Debug room:** on the plant component, **Debug Break Nights** breaks a number of nights through the real rule, **Debug Describe Nights** returns one line with the meter and the hours until the flowers open, and **Pick Male Flowers** is the player's action.
- **Save and load:** `NightTrouble` and `MaleFlowers` are saved with the plant. An older save reads both as 0.
- **Links:** the seeded-buds and feminized-seed rules in `StrainGenetics`, the outlet timer (`Timer_Outlet`), and later the storm and power cut, which would break a night through no fault of the player.
