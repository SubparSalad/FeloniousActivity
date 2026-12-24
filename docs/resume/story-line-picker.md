# Resume: story line picker (Version 1, item A3)

- Status: reviewed once (Opus), findings fixed, in pull request 458. Next: merge when checks are green.
- Done: `Public/Story/LinePicker.h`, `Private/Story/LinePicker.cpp`, `Tests/StoryModelTests.cpp`, the Story block of `Tools/status/systems.toml`.
- Decisions: `docs/to-review/story-line-picker.md`. No save.
- Left for later: a scene player for `DT_StoryScenes`, `Personal` lines in order, the Unreal component (build week 13).
- Risk: `TakesCapital` reads plain A to Z only, as `Tools/check-text.py` does.
