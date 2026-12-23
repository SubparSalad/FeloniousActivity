# Resume: the demo's missing data tables

- **Status:** one pull request from `claude/project-thread-f464a9`. All three jobs are written and checked, the second read's findings are fixed, and main is in (test files from the random play tests kept). Merging.
- **Decisions:** row types live in the plugin as real C++, not on the paste-in page. Story cells that can be empty are FString. The name check ignores capitals, accents, spaces, hyphens and apostrophes.
- **Done:** `Data/Core/DT_RefusedNames.csv`, `Data/Core/DT_Onboarding.csv`, `Naming/ProductName.h` with 10 tests, `Story/StoryRows.h`, `UI/`, `Audio/` headers, checks in `Tools/check-data.py`.
- **Open questions:** none for the developer.
- **Next 3 actions:** merge once the checks pass; then the next demo job that reads these tables.
- **Risks:** the other thread edits `FEquipmentRow` and the `DT_RecipeSteps` struct on `Data/row-structs.md`; whoever merges second brings in main first.
