# Resume: daily simulation bug check

**Status (23 December 2026):** first run under way. The thread "Check the simulation for bugs daily" runs once a day at 16:36 UTC through the scheduled task "Daily simulation bug check".

**Last checked commit on main:** `6270f06` (pull request 204). The next run starts with what merged after it.

**Decisions:** a finding counts only when a small program shows it going wrong. One pull request per run, each fix with a test that fails first. Nothing found means no pull request and no message.

**Covered closely:** nothing yet. **Being checked now:** the people at the door (`Hallway`), heat (`Heat` and its save) and shaky hands (`Nerve`).

**Still to do, the demo first:** the stash, pre-rolls and cash bricks, crafting and the notebook, gear, skills, what goes wrong with a grow, strains, the grow room, regulars' memory, the session log, then money washing, the case file, after an arrest, the crew, the road, rivals, property and the laundromat, and last the save store itself.

**Others working in the plugin on 23 December:** stress tests (plant, selling, regulars, rent, cash), the demo's saves, and warrants in the case file. Leave those parts to them until their pull requests merge.

**Next 3 actions:** 1. Prove or drop each suspicion from this run's read. 2. Fix the proven ones with tests in one pull request and get it reviewed. 3. Move the checked parts to "covered" here.

**Risks:** main takes about 40 merges a day in this plugin, so "what merged since" can be large. Use helpers for the reading and keep only conclusions in the thread.
