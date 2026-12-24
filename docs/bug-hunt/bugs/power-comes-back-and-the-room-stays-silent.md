In the PC game's sound rules, the game's own event for the power coming back did nothing, so the room would have stayed silent after an outage. Both power events are now understood. Nobody heard this: the Unreal player isn't built.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/459
Commit: 680be7186a25
Title: After a power cut, the room would have stayed silent
Page: police

## What was broken

```diff
@@ SoundscapeModel.h @@
! inline constexpr const char* PowerOutageEvent = "Power.Outage";
```

The rules knew the name of the power cut, but not `Power.Restored`, the name the game uses when the power returns.

## What fixed it

```diff
@@ SoundscapeModel.cpp @@
+ if (Event == PowerRestoredEvent)
+ {
+     Ended(PowerOutageEvent);
+ }
```

When the game says the power is back, the outage is now taken off the list of things going on.
