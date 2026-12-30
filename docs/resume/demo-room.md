# Resume: the demo room

- **Status:** `L_Studio` built as a gray box and walkable in first person (26 Dec 2026). Tested in the game without a window: the walking routes, the walls, W A S D and the look direction.
- **Decisions:** [to-review](../to-review/demo-room.md).
- **Done:** `AFeloniousCharacter`, `AFeloniousGameMode`, `Tools/build-studio-level.py` (rebuilds the level from [studio-layout.csv](../level/studio-layout.csv)), `L_Studio` is the default map.
- **Open questions:** none.
- **Next 3 actions:** materials and light toward the closet look; then the plant; then things to touch.
- **Risks:** importing models inside the open editor froze the whole desktop (the window manager hung twice). Run imports and builds without a window, at low priority: `UnrealEditor-Cmd … -ExecutePythonScript=<path to the script> -nullrhi -unattended` with the editor closed. Play with two players is untried.  `open-editor.sh` caps the editor at 60 frames a second.
