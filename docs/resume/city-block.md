# City block: where it stands

- Status: block merged (PR 495); real street art laid over it on branch claude/city-pieces, walk tests pass, going into a PR.
- Rebuild: `Tools/build-city-block.py` (tables in docs/level/: street-layout, city-block, city-dressing).
- Decisions: docs/to-review/city-block.md.
- Done: facades, lamps, cars, fences, fire escapes, bins, asphalt and pavement; room walk test passes.
- Open questions: none. Not done: a two-player run of the walk.
- Next: 1) merge; 2) update the developer's copy and build; 3) real shop fronts, doors and bus stop when art exists.
- Risks: any job saving L_Studio must start from main after PR 495. Gray pieces are hidden collision: don't delete them.
