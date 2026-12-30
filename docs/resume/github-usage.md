# Resume: using less of GitHub

- Status: built, in a draft pull request (drafts take no machines). GitHub has given no machine to any check since 30 December, 18:30 UTC.
- Decisions: docs/to-review/github-usage.md. Rules: docs/guides/github-checks.md.
- Done: path lists narrowed, drafts skipped, waiting main runs replaced, browser check nightly, Tools/check-all.py.
- Measured over 21 to 26 December: 3,752 runs, about 20,600 machine-minutes. The same days under the new rules: about 13,600.
- Open: why GitHub stopped giving machines is not known from here (the repository is public, so minutes are free).
- Next: goes to main in one combined pull request with the other waiting ones (505 to 509 merge cleanly, this branch not tried with them). Then run "Nightly check of main" once by hand.
- Risks: a simulation change can break the browser build unseen until the nightly run.
