# Resume: speed tests for shops and big saves

Status: restarted on 2026-12-23 from main at 9723f797. Two Sonnet helpers (max effort), each in its own worktree. Nothing merged yet.
Decisions: helper A owns new file Tools/speed/ShopSpeed.h (row "Shops", Fronts/FrontModel). Helper B owns the save part of SimSpeed.cpp.
Decisions: I wire them together, record numbers and time them. Don't change SaveSections.cpp or SaveRanges.txt (police job). No Unreal work.
Decisions: over budget? Fix the cause only if small and behavior stays identical; otherwise write it down with the measurement.
Done: g++ 15 as GitHub uses it (docker image fa-gpp15 from ubuntu:26.04). Baseline ms: Save 5.97 avg / 9.07 slowest, Load 23.9 / 26.9.
Open questions: none.
Next 1: take both helpers' commits, register Shops and put the eight shops' state into FRun.
Next 2: record Shops, Save, Load (g++ 15), then --time on a quiet machine; update docs/guides/simulation-speed.md and docs/changes/.
Next 3: Tools/check-repo.sh, python3 Tools/test-tools.py, open the PR, merge when green.
Risks: the police job is changing save files; bring in main if GitHub shows a clash.
