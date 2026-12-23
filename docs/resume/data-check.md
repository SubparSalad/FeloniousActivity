# Resume: make the data check catch bad tables

Status: built and committed on claude/project-thread-jzzpny; being attacked and reviewed by six helpers.
Decisions: the guard for "the game refuses it" is Tools/check-loaders.py, run by check-repo.sh after the data check.
Done: the four tool bugs and both gaps of the visit check (Python and C++); tests added; 1258 sim tests passed.
Open questions: none.
Next: 1) fix what the helpers find 2) merge main, run check-repo.sh 3) open one pull request, merge when checks pass.
Risks: the guard builds C++ on first run (about 11 s here) and is skipped where there is no compiler.
