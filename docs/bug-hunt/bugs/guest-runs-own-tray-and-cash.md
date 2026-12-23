A drying tray, or whatever holds the cash and orders, ran a game of its own on every guest's computer if it wasn't set to be sent to other players. Now a guest's copy does nothing by itself and shows only what the host sends it.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/209
Commit: 06a99bd840fc
Title: Guests ran their own drying tray and money
Page: growing

## What was broken

```diff
@@ ProductBatchComponent.cpp @@
  bool UProductBatchComponent::HasServerAuthority() const
- return Owner != nullptr && Owner->HasAuthority();
@@ EconomyComponent.cpp @@
  bool UEconomyComponent::HasServerAuthority() const
- return Owner != nullptr && Owner->HasAuthority();
```

The tray looks after harvested buds and the economy looks after cash and orders, and both ask this before changing anything: is this the real copy? When something is sent to the other players (replicated), a guest's copy of it gets a no from `HasAuthority`. But something that isn't sent exists by itself on each computer, so every copy got a yes. Each guest's computer then ran its own tray and its own money, apart from the host's.

## What fixed it

```diff
@@ ProductBatchComponent.cpp @@
+ return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
@@ EconomyComponent.cpp @@
+ return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
```

`GetNetMode` says what part this computer plays in the game, and `NM_Client` means a guest. `!=` means "is not" and `&&` means "and", so a guest's copy now always gets a no and does nothing by itself.
