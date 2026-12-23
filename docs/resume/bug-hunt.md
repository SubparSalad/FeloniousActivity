# Bug hunt page

- **Status:** pull request open; waiting for checks and merge.
- **Decisions:** a page beside the patch notes (`docs/bug-hunt/README.md`), linked from the front page. One file per bug in `docs/bug-hunt/bugs/`. Days are the day fixed; open bugs sit on top.
- **Done:** `Tools/bugs.py`, tests, check-repo step 23, 86 bug files from history (fix commits and the changelog's Fixed list), a workflow that rewrites the page on `main`.
- **Open question:** whether the workflow may push to `main`. If it can't, run `python3 Tools/bugs.py` in any pull request.
- **Next:** after merge, see the workflow's first run; tell the coordinator the one line for other threads; mark open bugs fixed as pull requests 201, 203, 208 and 209 merge.
- **Risk:** an open bug stays listed if its fixing thread doesn't add the `Fixed:` line.
