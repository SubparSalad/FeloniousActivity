In the PC game's settings rules, "Defaults" also wiped settings this version doesn't show, such as one saved by a newer build. Now it leaves them.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/456
Commit: 50ab104159a1
Title: Defaults wiped settings the screen did not show
Page: people-and-words

## What was broken

```diff
@@ SettingsModel.cpp @@
- if (Setting.Tab == Tab)
```

Every row on the tab was forgotten, the hidden ones included.

## What fixed it

```diff
@@ SettingsModel.cpp @@
+ if (Setting.Tab == Tab && Setting.Version <= Setup.DemoVersion)
```

Only rows that this demo version shows are forgotten now.
