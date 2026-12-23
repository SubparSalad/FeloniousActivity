# Resume: feeding the game nonsense data

**Status (23 December 2026):** one of ten bug hunters; this one breaks the tables in `Data/` and the scripts in `Tools/`. First step is committed: ten tool bugs fixed, each with a test that failed first. Nothing was tried in Unreal.

**Done:** the art scripts no longer empty `SourceArt/asset-log.csv` (`Tools/assetlog.py`); `check-repo.sh` checks its own repository from any folder; `changes.py --gather` can't leave a release half-written and the check refuses a glued `Players:` line; `package-game.sh --shipping` refuses an unpushed commit; the four Unreal scripts work through a link; `test-tools.py` reports skipped tests and its helpers stop with it. 13,301 single changes to the tables went through the data check on scratch copies.

**Decisions:** broken data only on scratch copies under `/tmp`, never in the repository. A finding that could be a design choice is written down as an open bug, not changed. Game logic is not changed here without a second reader.

**Open questions:** none for the developer yet.

**Next 3 actions:** 1. finish the balance tools (Ctrl-C, `--try` with a word for a number, the long game's "Wrote" line) and the Python errors that should be plain messages. 2. close the holes the 13,301 changes found in `Tools/check-data.py` (a folder or a looping link where a table should be, a row name longer than Unreal allows) after asking the two threads that are changing tables. 3. write the 20 tables that disagree and the feed overflow handed over by the two-player hunt as open bugs, then open the one pull request.

**Risks:** the scratch runs (which changes the data check lets through, and what the simulation does with them) live in `/tmp/fz` and are lost with the container; what matters from them goes into bug files. `Tools/check-data.py` is being changed by two other threads.
