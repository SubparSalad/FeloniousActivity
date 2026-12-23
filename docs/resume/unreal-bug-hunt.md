# Resume: bug hunt in the demo's Unreal code (23 December 2026)

Status: ROUND TWO IN ITS PULL REQUEST (eleven fixes, five in-editor tests), reviewed before the push. Round one merged as PR 209.
Scope: PlantGrowthComponent, ProductBatchComponent and EconomyComponent. Saving/, the models, the debug room and two-player play belong to other threads.
How: the plugin's real code runs on a stand-in engine with memory checks (/mnt/project-files/unreal-run/, not in the repo): odd values, odd start-up orders, listeners that call back in.
Decisions: sits on main after PR 224 (the read-back keeps its run number). Every fix has a test that failed first. The save ones are in-editor tests (SaveGuardsTest.cpp), the rest are drivers beside the stand-in engine.
Done: guest's pot; look before news; a skip equals single hours (ends when emptied, lamp read hourly); pot emptied before the tray is told; stand-in plant not harvestable; lamp limit; read back before writing (pot, tray); no harvest before the tray starts; odd grade refused.
Passed on: the save tests' warnings and where PR 224 meets SaveGuardsTest.cpp (saves thread); plant food, drying progress and lamp distances with no upper limit (simulation thread).
Open questions: none for the person. The two-player hunt's findings in these files are written down already: docs/multiplayer.md (a message can arrive before the view) and N1 in docs/mods-cheats-and-security.md (exact trust numbers reach guests).
Next 1: merge when GitHub's checks pass, then this thread is done. Bug hunts are one day a week from now on (d, 23 December 2026).
Next 2, for the weekly hunt: the open bugs harvest-offered-on-unsaved-pot, news-after-harvest-in-same-hour and lamp-best-distance-below-zero.
Next 3: on the first real Unreal build, run `bash Tools/test-unreal.sh` and fix what the in-editor tests say.
Risks: never compiled in Unreal 5.9, only against Tools/unreal-stubs and run on the stand-in engine.
