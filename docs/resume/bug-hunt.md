# Bug hunt pages

- **Status:** the pages that explain every fix are in a pull request from `claude/project-thread-23llvy`, waiting for checks and merge.
- **Decisions:** one file per bug in `docs/bug-hunt/bugs/`, which also holds its explanation (Title, Page, Commit, two parts with diff blocks). `Tools/bugs.py` makes the first page and the eleven in `docs/bug-hunt/fixes/`. A fix without an explanation only gets a line in the check and in the list, so it never blocks a pull request.
- **Done:** 175 fixes explained; the first 165 also checked by a second reader. `--code` compares quotes with their commits. The front page of the fixes (how to read one, eight common mistakes) is written by hand.
- **Open question:** none.
- **Next:** 1. merge. 2. The weekly bug checks explain any fix listed as "not explained yet", then run `python3 Tools/bugs.py --code` and `python3 Tools/bugs.py`. 3. Eight open bugs found by the readers wait for a fix.
- **Risk:** threads that began before this merged add fixes without explaining them.
