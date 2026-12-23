A pot that wasn't set to be sent to other players grew a plant of its own on every guest's computer, apart from the host's. Now a guest's copy of the pot does nothing by itself and shows only what the host sends it. Found by running the pot's code outside Unreal, before the first build there.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/240
Commit: 8fccc029015b
Title: Every guest's computer grew a plant of its own
Page: growing

## What was broken

```diff
@@ PlantGrowthComponent.cpp @@
  bool UPlantGrowthComponent::HasServerAuthority() const
  {
      const AActor* Owner = GetOwner();
-     return Owner != nullptr && Owner->HasAuthority();
```

`HasServerAuthority` is what the pot asks before it changes anything: am I the one in charge? `Owner` is the thing in the level that the pot belongs to, and when it is sent to the other players (Unreal calls that replicated), only the host's copy gets a yes from `HasAuthority`. A pot that isn't sent exists by itself on each computer, so every copy counted as the real one. Each guest's pot said yes and grew a plant of its own.

## What fixed it

```diff
@@ PlantGrowthComponent.cpp @@
+ return Owner != nullptr && Owner->HasAuthority() && GetNetMode() != NM_Client;
```

`GetNetMode` says what part this computer plays, and `NM_Client` means a guest who joined somebody else's game. `!=` means "is not" and `&&` means "and", so the answer is yes only for a real copy on a computer that isn't a guest's. A guest's pot now does nothing by itself, whether it is replicated or not.
