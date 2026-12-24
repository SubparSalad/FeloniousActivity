With "Press on and off", a third press would have called off a seal, sleep or count that was already confirmed. Now it carries on.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/456
Commit: 50ab104159a1
Title: A third press called off a confirmed seal
Page: people-and-words

## What was broken

```diff
@@ SettingsModel.cpp @@
- return bToggle ? LetGo(Hold) : EHoldResult::Nothing;
```

`bToggle` means press on and off is chosen. Any press while something was in use stopped it, which is right for pouring and wrong for a seal the player had already said yes to.

## What fixed it

```diff
@@ SettingsModel.cpp @@
+ return bToggle && Hold.Kind == EHoldKind::Long ? LetGo(Hold) : EHoldResult::Nothing;
```

`&&` means "and". A press now stops only a long hold such as pouring. The hold remembers which kind it is in `Hold.Kind`.
