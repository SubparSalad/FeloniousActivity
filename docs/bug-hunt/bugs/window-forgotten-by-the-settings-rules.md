In the PC game's settings rules, the window, resolution and frame limit had no way back in after a restart, so the screen would have shown defaults the PC wasn't running. Now they are read from the PC.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/456
Commit: 50ab104159a1
Title: The settings screen couldn't learn the real window after a restart
Page: people-and-words

## What was broken

```diff
@@ SettingsModel.cpp @@
- // nothing: values came only from our own settings save
```

Unreal saves the window settings in its own file, so our save rightly leaves them out. Nothing put them back into the list the screen reads.

## What fixed it

```diff
@@ SettingsModel.cpp @@
+ FValues Load(const FSetup& Setup, const FValues& Saved, const FValues& FromPc)
```

`Load` builds the starting list from two places: our save for our settings, and what Unreal reports for its own.
