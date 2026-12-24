In the PC game's settings rules, the greyed out resolution could still be changed and then asked whether to keep it. Now it can't be changed.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/456
Commit: 50ab104159a1
Title: A greyed out resolution could be changed
Page: people-and-words

## What was broken

```diff
@@ SettingsModel.cpp @@
- if (!Set(Setup, Values, Name, Value))
```

Nothing asked whether the row was greyed out before writing to it.

## What fixed it

```diff
@@ SettingsModel.cpp @@
+ if (!IsEnabled(Setup, Values, Name) || !Set(Setup, Values, Name, Value))
```

`!` means "not" and `||` means "or": give up if the row is greyed out, or if the value doesn't fit.
