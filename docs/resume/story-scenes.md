# Resume: play the written story scenes (PC rules)

- Status: in pull request 473, reviewed once (Opus), findings fixed and simulation tests pass. Next: merge when checks are green.
- Done: `Story/ScenePlayer`, `FLineBook::OpenUp`, `Story/StoryState.h`, save section 80, `StoryScenePlayerTests.cpp`, frozen save `StoryVersion1`.
- Decisions: `docs/to-review/story-scenes.md`. No browser game work (closed 24 December).
- Left for later: the Unreal component and screens, endings stopping other scenes, a declined question staying open.
- Risk: hall visit scenes must be passed to `FSceneBook` or events would start them.
