# Resume: breaking the game's money and trades

**Status (23 December 2026):** the cheating-player bug hunt in the simulation plugin, wrapped up after one day (the developer wants bug hunts one day a week). Nine bugs are fixed with tests, six more are written down as open, and a second reader's findings are worked in, on branch `claude/project-thread-0e2gjj`. One pull request, then this thread is done.

**Done:** crew (`Private/Crew/CrewModel.cpp`): severance counted at what someone is worth (`FullSeverance`), a cut to under their worth costs two weeks of being underpaid, payroll tax rounded up per payment, the manager only manages on days they work (`ManagerAtWork`) and their shift can't be called off under way. Rivals (`Private/Rivals/RivalModel.cpp`): a deal puts the planned move aside (`EndDeal`, `SignDeal`, `AdvanceTo`). Tests at the end of `Tests/CrewModelTests.cpp` and `Tests/RivalModelTests.cpp`. Giant amounts: the bank refuses what goes past `MostOnTheBooks`, a lock-up stops at `LastHomeDay`, the table check refuses a buy route for either kind of money, and a search's cash sum stops at a ceiling. Demo: a dealer probe (credit, tips, samples, pre-rolls, half-finished haggles) and a batch probe found no leak; a test pins who holds the bag during a counter-offer.

**Decisions:** a called-off shift stays unpaid for everyone but a manager (an existing test says so). Presence on a block is left alone: nothing uses it yet. The bag that can be shown to two customers is the two-player thread's bug (`one-bag-two-customers.md`), not filed twice. Nothing here was run in Unreal.

**Open for the developer:** the six open bug files of 23 December (lock-up keeps a place, one deposit of any size, dice after loading, stopped empty, load moved during a stop, one cent through payroll) each need a rule chosen. Also asked, not filed: may a customer pay more than their week's budget (the stress-test thread asked), and should bail come back after a second arrest on bail.

**Next 3 actions:** 1. merge the pull request when its checks pass. 2. at the next bug hunt day, start from the six open bug files. 3. the dice after loading need a second saved row of dice in fronts and rivals: a save job of its own.

**Risks:** the wage-cut rule also makes an honest cut to under someone's worth cost 8 more loyalty, and the first table of the long game's loopholes was measured before it. The probes behind the findings are scratch files in `/tmp/probes`, not in the repository.
