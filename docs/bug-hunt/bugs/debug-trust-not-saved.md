Setting a regular's trust with the debug call changed it without saving it, so a load right after would have brought the old number back. It is now saved like any other change.

Found: 2026-12-23
Fixed: 2026-12-23
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/209
Commit: 06a99bd840fc
Title: A trust level set for testing was forgotten after loading
Page: saves-lost

## What was broken

```diff
@@ EconomyComponent.cpp @@
  void UEconomyComponent::DebugSetTrust(FName Customer, float Trust)
  …
! Model.Regulars[…].Trust = FMath::Clamp(…);
```

`DebugSetTrust` is a tool for testing. It sets how much a regular customer trusts you, from 0 to 100, so you can try out what trust changes. It put the new number into the game's memory and stopped there. Nothing wrote the save, so until something else did, a load would bring the old number back.

## What fixed it

```diff
@@ EconomyComponent.cpp @@
+ Publish({}); // so the change is saved and shown, as with Debug Set Cash
```

`Publish` is where a change to your money, orders and regulars ends up. It refreshes what players see and writes the save. `Debug Set Cash` already called it, and now the trust tool does too. The comment says "shown" as well, but players are never sent the trust number, so saving is what counts here. The empty `{}` means there are no events to announce.
