# Resume: make the data check catch bad tables

Status: built, attacked and reviewed; fixes committed on claude/project-thread-jzzpny; opening the pull request.
Decisions: the guard for "the game refuses it" is Tools/check-loaders.py, run by check-repo.sh after the data check.
Done: the four tool bugs, the visit check (Python and C++), what six helpers found; 1330 sim tests passed.
Open questions: none. Bugs found and left open have their own files in docs/bug-hunt/bugs/.
Next: 1) tool tests and check-repo.sh 2) open one pull request 3) merge when checks pass.
Risks: the guard builds C++ on first run (about 11 s) and is skipped where there is no compiler.
