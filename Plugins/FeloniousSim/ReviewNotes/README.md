# Review notes: crafting, skills, money washing and crew

Paused on 22 December 2026 with nothing fixed and no pull request open. These are working notes for the branch, not for `main`: delete this folder, and its line in `docs/README.md`, when the review resumes.

All four models, their tables and their tests have been read. Only crafting has been run with new inputs. The four areas are the same on `main` 214caad as when they were read.

**Ran** means the real code did it. **Read** means it follows from reading the code and still needs a failing test before anyone believes it.

## Crafting (first in line)

**One clear bug, not fixed.**

1. **Ran:** a perfect step can set off its own hazard. `ScoreStep` shrinks the hazard's distance along with the window, so with steadiness at 0, below 0 or not a number (or `WindowScale` at 0) the hazard starts at the target itself. Noodles taken off the heat at exactly 20 seconds score as perfect, set off the smoke alarm and are lost. No player can meet it yet: nothing sets steadiness, and `CrafterFor` defaults to 1. The fix is one condition in `ScoreStep`: a perfect step is never a hazard. The "nonsense values" test already plays this case but never looks at the hazard.

**One design gap. The issue isn't filed yet.**

2. **Ran:** nothing stops the player bagging and selling buds that are still wet. `SealBag` seals any batch and `EconomySim::BagForSale` drops `bReadyToSell`, though `SellableMaxMoisture` is there to say wetter buds can't be sold. With the `Demo` plant rules a fresh harvest weighs 51.0 g at Mids and 14.9 g at Good once dry, so skipping the drying earns about 2.4 times as much. Version one is unaffected: its buds are ready at harvest. Whoever builds drying has to choose who refuses: the scale, the bag or the customer.

**Small. Worth a guard only if the function is being changed anyway.**

3. **Ran:** emptying a tray through the scale can leave a trace in it (under 0.0001 g, from rounding). It showed up 116 times across 20,000 random weighing sessions. `UProductBatchComponent::TakeProduct` clears a batch only at exactly 0 (read), so the tray would look empty and still count as full.
4. **Ran:** buds on the pan don't lose weight when their batch dries under them. Sealing takes the smaller amount, so no grams appear from nowhere, and version one never dries.
5. **Ran:** `ScaleReading` gives a broken number for an infinite or almost-zero scale step, and `SealBag` keeps a target that is negative or not a number. `ReadBagModel` refuses such a bag as damaged (read). The real tables can't cause either.

**Checked and fine (ran).** For every weight a float can hold within 0.2 g of each bag size, the pocket scale and the exact band disagree on one value at most. Over 3 million scorings, scores stay between 0 and 1, are the same over and under, never go up as the miss grows, and never drop with a wider window. Practice and levels agree at all 4,372 levels tried. Sealing loses no grams. Seeds next to each other give unrelated grabs. GCC's address and undefined-behavior sanitizers had no complaints.

**Not done:** breaking the crafting code on purpose to see whether its tests notice.

`craft_probe.cpp` and `wet_probe.cpp` here are the throwaway programs behind this section. Build them with `-I Source/FeloniousSim/Public -I Tests` and the crafting and plant models' `.cpp` files; `wet_probe` also needs `SIM_REPO_ROOT`.

## Skills (read only)

1. `Keep` in `Carryover.cpp` works out the share in 32-bit floats, so keeping 90% of $1,000,000.00 comes to $899,999.98 (worked out by hand). Its test only checks that the player never ends up with more, so it can't catch this.
2. Still to probe: a repeat worth 0 practice doesn't count as having practiced that day, lessons have no limit, and a recipe's skill is named in both `DT_Recipes` and `DT_SkillXp`.

## Money washing (read only)

1. `BuyMachines` adds the count to the machines owned before comparing, which overflows for a count near the integer limit.
2. Design: the weekly Cover check runs just after the books close, when 30 days hold five closings. Midweek they hold four. The meter could show amber while the weekly check never objects.
3. Design: capacity uses the opening hours and machines at closing time, so opening around the clock just before the books close raises the whole week.
4. To check: `LargeCashReport` carries the day's total when it crosses the line, and later deposits that day send nothing.

## Crew (read only, switched off until Update 2)

1. `Payday` skips people who are held, so their shift count carries over. A normal week after their release would count as overworked, which costs loyalty and adds mistakes.
2. Someone held for three days gets four nights of chances to talk, unless the arrest was at exactly midnight. `docs/crew.md` says "after three nights", and the numbers in its table match four (worked out by hand).
3. Cutting a wage costs no loyalty, and giving it back counts as a raise. Cutting every week and restoring it on payday would pay almost nothing and gain 8 loyalty a week.
4. A shift with no work waiting can still burn a batch or drill at dinner time, heat included. `docs/crew.md` says such a person does nothing.
5. Setting a schedule, even to the same hours, cancels the shift under way without pay.
6. After "a new name loses everyone", people being held and the undercover officer are still on the crew. An officer who is the only one left gives it away.
7. The header says a week's pay keeps the peace when someone is let go. The code wants five shifts' pay whatever days they work.
8. Test gap: "an informant goes back to work and keeps reporting" only ever plays the officer, never an informant.

Dice: no worker's random stream can start where selling, the regulars, heat or the case file start (checked, and already reported to the simulation review).

## Picking it up again

1. Merge `main`, delete this folder and its line in `docs/README.md`.
2. Fix crafting 1 with a failing test in `CraftModelTests.cpp`, then break the crafting code on purpose to find tests that can't fail.
3. File crafting 2 as an issue, and say that crafting is done.
4. Skills, money washing and crew: a failing test for each item above, then a small fix or an issue.
