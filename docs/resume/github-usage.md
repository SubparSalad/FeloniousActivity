# Resume: using less of GitHub

- Status: built and in a pull request. Waits on GitHub giving it machines, like every other pull request since 26 December's last run.
- Decisions: docs/to-review/github-usage.md. Rules: docs/guides/github-checks.md.
- Done: path lists narrowed, drafts skipped, waiting main runs replaced, browser check nightly, Tools/check-all.py.
- Measured over 21 to 26 December: 3,752 runs, about 20,600 machine-minutes. The same days under the new rules: about 13,600.
- Open: why GitHub stopped giving machines is not known from here (the repository is public, so minutes are free).
- Next: merge when checks run; run "Nightly check of main" once by hand; check its result.
- Risks: a simulation change can break the browser build unseen until the nightly run.
