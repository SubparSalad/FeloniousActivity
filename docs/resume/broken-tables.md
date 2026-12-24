# Resume: broken tables fail checks

Status: fixed on branch claude/project-thread-mnpjrr, pull request next.
Decisions: docs/to-review/broken-tables.md (custody rows can't say Later).
Done: Tools/check-data.py reports both bugs; Tools/tests/test_check_broken_tables.py; all 1,049 tool tests passed.
Open questions: none.
Next: push, open the pull request, merge when checks are green.
Risks: a new custody table the loader reads needs CASE_RELEASES for its Release column.
