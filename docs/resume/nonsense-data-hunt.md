# Resume: feeding the game nonsense data

**Status (23 December 2026):** finished and handed off. Bug hunts are now one day a week, so nothing more is being hunted here. Nothing was tried in Unreal.

**Done:** 15 tool bugs fixed, each with a test that failed first (art list, repo check, change notes, packaging, Unreal scripts, launcher, tool tests, Ctrl-C, walk pages, plain messages). 13,301 single changes to the tables went through the data check on scratch copies. 15 open bugs written in `docs/bug-hunt/bugs/`.

**Decisions:** broken data only on scratch copies. A finding that could be a design choice was written down, not changed. Game logic was not changed.

**Not written up as bugs, design choices for later:** repair price given in two tables (`DT_FrontChores`, `DT_FrontFaults`); five story placeholders whose numbers aren't in any table yet; the fronted ounce unlocks before its story scene; "Bellwether Club" beside "Bellwether Social Club"; a custody rules row nothing picks.

**Open questions:** none for the developer.

**Next 3 actions:** none. A later hunt can start from the open bug files.

**Risks:** the scratch runs lived in `/tmp/fz` and are gone with the container; what matters from them is in the bug files. Simulation tests can crash rather than fail when a table's numbers change (empty lists read in the tests).
