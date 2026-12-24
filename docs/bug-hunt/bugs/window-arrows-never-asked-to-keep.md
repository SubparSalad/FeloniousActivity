In the PC game's settings rules, changing the window with the ‹ › arrows didn't ask "Keep these settings?", so a window that showed nothing would have stayed. Now the arrows ask too.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/456
Commit: 50ab104159a1
Title: The window arrows skipped "Keep these settings?"
Page: people-and-words

## What was broken

```diff
@@ SettingsModel.cpp @@
- return Set(Setup, Values, Name, Offered[...]);
```

`Set` only writes the value down. The ten second countdown that puts a window back lives in another function, `Change`, and the arrows never called it.

## What fixed it

```diff
@@ SettingsModel.cpp @@
+ return Change(Setup, Values, Trial, Name, Offered[...], NowSeconds);
```

The arrows now go through `Change`, the same door the rest of the screen uses, which writes the value and starts the countdown.
