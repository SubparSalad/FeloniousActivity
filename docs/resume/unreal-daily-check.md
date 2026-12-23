# Daily bug check: the Unreal-facing code (runs 09:00 UTC)

- **Status:** run 1 (23 Dec 2026) found two save bugs and two blind spots in the checks; fixed in one pull request. Area: everything in `Plugins/FeloniousSim/Source` that uses Unreal types, plus `Tools/unreal-stubs`.
- **Last checked commit:** `caa16fc`. Merged before it and not yet read: the debug room (PR 199) and what PR 200 changed around the save glue's callers.
- **Read closely:** save glue (`SaveGameSubsystem.*`) and its in-editor tests; growing rows (`PlantDataRows`, `GrowRoomRows`, `StrainGeneticsRows`, `GameRulesRow`) with their CSVs: no live bug there.
- **Not yet read:** debug room; `PlantGrowthComponent`; `EconomyComponent` and `ProductBatchComponent` (the one-time hunt fixed six things there); economy, case, hallway and heat rows; the stand-in headers against real Unreal; build files.
- **Odd angles used:** 23 Dec: every file call failing or the game dying at it (8,850 runs, none bad); planted mistakes to see which tests notice; title-screen orders inside one launch.
- **Decisions:** each run takes what merged since the last checked commit, one unread part, and one angle not used before. Helpers read, I check each finding in the code and with a failing test before fixing. Not mine: money and trades, two-player, nonsense data (other hunters).
- **Tools:** `/mnt/project-files/unreal-run` runs the plugin's real code and the in-editor tests without Unreal (it needs `uint64 GFrameCounter` added since PR 200). `/mnt/project-files/unreal-daily-check/` keeps the file-fault harness and both helpers' full reports.
- **Left open, for later runs:** `DataTablesTest` passes when only DT_GameRules was imported; the strain fingerprint hashes a row name's capitals; row `Version` defaults differ from the model's 0; `ProductBatchComponent` uses `ToModel()` without `ValidateRules`; `EconomyDataRows.cpp` guards its weekday enum at two values only; `L_Test_` is matched anywhere in a level's name, ignoring capitals.
- **Handed over:** writes are dropped, not held, while the world answers "client" for a moment (two-player hunter). Pull request 224's Delete Save: when the delete half works, the open level still saves into the emptied save.
- **Next 3 actions:** read the debug room and what merged since `caa16fc`; read `PlantGrowthComponent` with start-up orders no level would give; move the tests to `ClearSave` once pull request 224 is in.
- **Risks:** none of this has run in Unreal; the stand-in engine guesses where Epic's pages are silent.
