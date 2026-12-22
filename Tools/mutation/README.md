# Finding tests that can't fail (paused, unfinished)

This breaks the simulation models one small way at a time in a scratch copy, runs the tests, and lists the breaks no test notices. No broken code is kept here, only the scripts and these notes. Nothing in this folder is ready to merge.

## Where it stopped

Run on the plant, selling, regulars and hallway models at commit 7a68329, whose files were the same at cb337d1. 4,400 breaks were tried against every test that takes under half a second.

| Result | Breaks |
| --- | --- |
| Noticed by a test | 2,630 |
| Changed a value and no test noticed | 1,248 |
| Reached, but never changed a value | 410 |
| Never reached by a test | 112 |

**These counts are provisional.**

- The eight slowest tests haven't been run against the breaks, so some of the 1,248 may be noticed there.
- The scripts haven't been checked against real edits to the source (`verify.py` has never been run).
- Many of the unnoticed breaks are harmless. They haven't been sorted.
- Heat, the case file and the save code have no results, because their scratch copy doesn't compile yet.

| File | Unnoticed | Never reached | Never different |
| --- | --- | --- | --- |
| PlantModel.cpp | 577 | 32 | 113 |
| RegularsModel.cpp | 362 | 31 | 134 |
| EconomyModel.cpp | 183 | 36 | 99 |
| HallwayModel.cpp | 120 | 13 | 60 |
| HallwayEconomy.cpp | 6 | 0 | 4 |

## Findings not fixed yet

From the first 150 plant breaks only. No quick test notices a change to:

- the `StageChanged` event at the five stage changes in `GrowBiologically` (slower tests do read this event)
- potency lost after the ripe window, and the window itself (`RipenessPotencyShare`)
- low soil food: the starved `FeedScore`, `Hunger`, and what over-feeding burn does to `FeedScore`
- the stress and light totals over flowering (`FlowerStressSum`, `FlowerLightSum`) that feed harvest quality
- `AgeHours`, and `GrowthHours` as the weight for `Legginess`
- buds still gaining weight while ripe
- `DailyLight` scaling up the first day, and the full day of light history a photoperiod plant needs before short days count
- `MoistureForProgress` past dry

The selling, regulars and hallway lists haven't been read. The functions with the most unnoticed breaks there are `OnSale` (102), `ValidateTrust` (53), the selling `ValidateSetup` (44), the hallway `ValidateSetup` (39) and the hallway `Roll` (37).

## Leads to check

- `RegularsHooks.h` says `OnDoorAnswered` covers "offered a bag or sent them away", but only the bag path in `EconomyModel.cpp` calls it. `SendAway` doesn't. Either the comment or the code is wrong.
- Changing every heat and case roll for every seed failed no existing test. Start with `RandomShare`, the custody roll and the knock roll.
- "a night's sleep in one jump gives exactly what the clock gives ticking every minute" uses seeds where nobody answers or sells. A newer test beside it covers that case.

## Picking it up again

The scripts expect to live in `/tmp/mut/tool`, with untouched and scratch copies of the plugin in `/tmp/mut/pristine` and `/tmp/mut/tree`, and Python with `libclang` 18.1.1 in `/tmp/mut/venv`. `build-base.sh`, `dump.py` and `allfiles.txt` go in `/tmp/mut`.

1. Fix two faults in `gen.py`. `deletable()` seems to treat a statement ending in `}`, such as `X = FType{};`, as a block, which leaves a stray `;` (HeatModel, CaseModel, SaveStore, EconomySaveSections). The injected `return {};` doesn't compile for `FHeat`, `FNewItem` and `FCase`.
2. Run `verify.py` to check the scripts against real edits.
3. Run the slow tests on the unnoticed breaks, then heat and the case file, then the save code. Save gaps go to the save thread.
4. Sort what's left, then add the missing assertions in small pull requests.
