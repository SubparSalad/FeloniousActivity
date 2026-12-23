A regular used to take every moldy free sample handed over in one visit, twelve of twelve. Now they take one. They take no other while it's still going to make them sick, or while they remember that it did. Samples belong to demo version 3, which can't be played yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/255
Commit: 370afc405caf
Title: A regular took every moldy free sample you handed over
Page: people-and-words

## What was broken

```diff
@@ RegularsModel.cpp @@
  const bool bRemembersOne = std::any_of(Regular.Memories.begin(), …
-   { return Memory.Event == ETrustEvent::LikedSample || Memory.Event == ETrustEvent::DislikedSample; });
- if (Regular.SampleMinute > 0 || bRemembersOne)
  …
  if (Sample.Safety < Setup.Trust.Rules.SickBelowSafety)
  {
!   OnProductSold(Economy, Setup, Customer, Sample.Safety);
    return true;
```

This decides whether a customer takes a free sample. `SampleMinute` is when they will try the one they have, and `any_of` asks whether any of their memories is about a sample. A moldy sample took a different path. `OnProductSold` booked the sickness it would cause, and `return true`, which means "taken", left before `SampleMinute` was ever set. So the next one found nothing waiting and nothing remembered, and they took that too.

## What fixed it

```diff
@@ RegularsModel.cpp @@
+ { return … || Memory.Event == ETrustEvent::SoldBadBatch; });
+ if (Regular.SampleMinute > 0 || Regular.SickMinute > 0 || bRemembersOne)
  {
    return false;
```

`SickMinute` is set while a sickness is on its way, and `SoldBadBatch` is the memory left once it arrives. Either one now means `return false`, so you keep your sample. An automated test hands over one moldy sample and then eleven more, and none of the eleven is taken.
