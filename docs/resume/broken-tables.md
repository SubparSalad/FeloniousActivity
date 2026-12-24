# Resume: broken tables fail checks

Status: pull request 416 open; it merges when checks are green, and then this job is finished.
Decisions: docs/to-review/broken-tables.md (custody rows can't say Later).
Done: Tools/check-data.py reports both bugs; Tools/tests/test_check_broken_tables.py; all 1,049 tool tests passed.
Open questions: none.
Next: merge 416, tell d.
Risks: a new custody table the loader reads needs CASE_RELEASES for its Release column.
