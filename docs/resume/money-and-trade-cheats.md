# Resume: breaking the game's money and trades

**Status (23 December 2026):** the cheating-player bug hunt in the simulation plugin. Five cheats in the later systems are fixed with tests, on branch `claude/project-thread-0e2gjj`. Limits on giant amounts, a deeper pass on the demo and the write-up of the open findings are still to do. No pull request yet.

**Done:** crew (`Private/Crew/CrewModel.cpp`): severance counted at what someone is worth (`FullSeverance`), a cut to under their worth costs two weeks of being underpaid, payroll tax rounded up per payment, the manager only manages on days they work (`ManagerAtWork`) and their shift can't be called off under way. Rivals (`Private/Rivals/RivalModel.cpp`): a deal puts the planned move aside (`EndDeal`, `SignDeal`, `AdvanceTo`). Tests at the end of `Tests/CrewModelTests.cpp` and `Tests/RivalModelTests.cpp`.

**Decisions:** a called-off shift stays unpaid for everyone but a manager (an existing test says so). Presence on a block is left alone: nothing uses it yet. The bag that can be shown to two customers is the two-player thread's bug (`one-bag-two-customers.md`), not filed twice. Nothing here was run in Unreal.

**Open for the developer:** may a customer pay more than their week's budget (the stress-test thread asked), and the list of findings reported but not changed (to be written into `docs/bug-hunt/bugs/` without a `Fixed:` line).

**Next 3 actions:** 1. limits on giant amounts in banking, lock-ups and road searches, each with a test. 2. second cheat pass on the demo's credit, tips, gear and half-finished sales. 3. open bug files, second reader on the diff, `bash Tools/test-sim.sh`, `bash Tools/check-repo.sh`, one pull request.

**Risks:** the wage-cut rule also makes an honest cut to under someone's worth cost 8 more loyalty, and the first table of the long game's loopholes was measured before it. The probes behind the findings are scratch files in `/tmp/probes`, not in the repository.
