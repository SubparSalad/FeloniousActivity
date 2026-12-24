# Resume: lamps, pots and buying gear

**Status (24 December 2026):** the design is written, in [lamps, pots and buying gear](../proposals/lamps-and-gear.md). Being built.
**Decisions:** plants share a lamp by real light rules (the developer, 21:11 UTC). Gear is on sale at any time, if they can pay (card, 23:23 UTC). Regulars order bigger bags, and Val stays at 28 g a week (card, 23:37 UTC). Moving up costs its $4,000 (card, 24 December, 00:13 UTC); that rung lives in the job that designs how the grow gets bigger. Big bags pay for finer bud too, from 60 percent of the street price. The other picks are in [To review](../to-review/lamps-and-gear.md).
**Done:** the light rule fitted to makers' maps, harvests and money computed with the game's own rules, real prices, twelve build steps. Step 1, light by place, is built (`Growing/GrowLights.h`). Step 2, the places (`DT_GrowSpots`) and the numbers, is built too, and the [long game](../balance/long-game.md) is played with shared lamps. The game itself still uses one pot and the old places until step 5.
**Open:** none that stop the build.
<<<<<<< HEAD
**Next 3:** step 3, regulars order bigger bags; step 4, a list of pots; step 5, three pots and two lamps (after step 4). Steps 3 and 4 share no files. Step 3 waits its turn in [the save plan](../proposals/save-plan.md#the-order-the-save-changes-merge-in) (PC6, after haggling and Val), and saved numbers come from that page.
=======
**Next 3:** step 2, the places and the numbers; step 3, regulars order bigger bags; step 4, a list of pots. Step 2 shares no files with the others. Steps 3 and 4 both change the browser game's core, so one at a time there. Step 3 waits its turn in [the save plan](../proposals/save-plan.md#the-order-the-save-changes-merge-in) (PC6, after haggling and Val), and saved numbers come from that page.
>>>>>>> claude/project-thread-w1cyz2
**Risks:** steps 4, 5, 9 and 11 touch the game core and its saves, so they go one after another. Three ripe plants may be too much for a slow phone. No robot has played three pots yet, so step 12 measures the days again.
**The scripts** are with the project's files, under `lamps-and-gear/`: `dyn.cpp` and `mkhack.py` put bigger bags in a scratch copy of the selling rules, `pace8.py` is the ledger and `days8.py` finds the days each piece pays. Run them from the repository's folder, or the robots can't find the lessons and sell nothing.
