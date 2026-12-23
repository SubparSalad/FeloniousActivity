# Resume: speed tests for shops and big saves

Status: stopped on 2026-12-23 before any code, on request, so other jobs get more workers. The coordinator restarts it. Nothing merged.
Decisions: two Sonnet helpers at max effort, one per benchmark. One PR, merge when checks pass. No Unreal Engine work.
Decisions: over budget? Fix the cause only if it is small and behavior stays identical; otherwise write it down with the measurement.
Done: nothing yet. These are the leftovers of the speed checks (PR 189).
Open questions: none.
Next 1: from latest main, add a benchmark for Fronts/FrontModel (customers every hour in eight shops; Tools/speed/models.csv says it needs one).
Next 2: make the save benchmark (FRun::Write, Tools/speed/SimSpeed.cpp) write 200 pots with drying and curing batches, bags and jars at full size.
Next 3: compare both with their budgets, fix or record, open the PR.
Risks: "Make drying and curing matter" and "Make better bud sell for more" are changing batches and their save; bring in what they merge.
