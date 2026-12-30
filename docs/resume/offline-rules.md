# Offline rules (while you're away from a community server)
STATUS: finished and tested, switched off (FRules::bEnabled). One PR from claude/project-thread-gcbvay; see the PR for whether it merged.
Decision: rebuilt on main from the parked branch's files (claude/project-thread-hmzuf0, 613 commits behind, did not build). That branch can be deleted.
Done: Away/AwayModel.h and .cpp, DT_AwayRules, save section 68 (AwaySaveSections), five test files (rules, exploits, balance, random play, saves), wiring in Tools/.
Done: one full review (9 findings, all fixed with a test each) and one check of the fixes (1 exploit, 1 save fault and 6 small things: 6 fixed, 2 written down).
Picks for the developer: docs/to-review/offline-rules.md. Rules in plain words: docs/mechanics/13-while-youre-away.md.
Open bugs: offline-police-come-the-second-you-log-in, offline-server-clock-set-back (docs/bug-hunt/bugs/).
Not this job's: the developer's card "the night passes while you're away" is the phone game's rule, built earlier (docs/browser/mobile-game.md).
Next 1 (Update 4 server job): call the model as its header's steps 1 to 4 say; bring staff, fronts and property clocks back the same way.
Next 2: Joined and Left once per member; Forget when a member leaves for good; never call Left on a server shutdown.
Next 3: join-screen vacation warning, fa. debug commands, then flip bEnabled with the table's release.
Risks: balance numbers are first guesses; L15, L26 and O22 are still pending in the designs; nothing in Unreal calls this yet.
Fast loop used here: compile Away models and Tests/Away*.cpp with the flags in Tools/test-sim.sh; the whole run is bash Tools/test-sim.sh.
