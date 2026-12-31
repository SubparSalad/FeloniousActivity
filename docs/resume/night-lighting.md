# Resume: night lighting (branch claude/night-lighting, worktree ~/Dev/FeloniousActivity-night)

Status: built; play tests for the room, street, sky and lighting pass; in review.
Done: UDayLightComponent on the sky drives the level's lights from DT_DayLight; lit windows; street lamp
pools; under-door line; dimmer bulb. Choices: docs/to-review/night-lighting.md.
Pictures and check: the command at the top of Private/Tests/LightingPicturesTest.cpp.
Rebuild after a number changes, in this order: build-daylight.py (with -AllowCommandletRendering),
build-city-block.py, build-studio-level.py (which needs the level named, or all), all with -run=pythonscript and a full $PWD/Tools/ path.
Next: merge; the game's clock sets the sky's hour once it exists (the lights already follow it).
Risks: at dawn and dusk the lights are only blended between table rows; nobody has watched a whole day move.
