After eviction, when the run is over, another part of the game could still change what a customer remembers and how much they trust you. Now nothing new is recorded.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/255
Commit: 370afc405caf, 06eb795f263b
Title: Regulars could still change their minds after you were evicted
Page: people-and-words

## What was broken

```diff
@@ RegularsModel.cpp @@
  double RecordTrustEvent(FEconomy& Economy, …
  {
-   if (!Setup.Trust.bEnabled || !IsCustomer(Setup, Customer) || …
```

`RecordTrustEvent` is how other parts of the game make a customer remember something, which can raise or lower their trust. This first line decides whether to refuse. It asked whether trust is switched on and whether the customer is real, but never whether you had been evicted, which ends the run.

## What fixed it

```diff
@@ RegularsModel.cpp @@
+ if (Economy.bEvicted || !Setup.Trust.bEnabled || !IsCustomer(Setup, Customer) || …
@@ CaughtKeeps.cpp @@
+ if (Economy.bEvicted || !Setup.Trust.bEnabled || Share >= 1.0)
```

`bEvicted` is the yes or no note that the run is over, and `||` means "or", so it is now enough on its own to leave without changing anything. A second change in the same pull request added the check to two more places: a regular going over to a rival crew or coming back, and an arrest scaring regulars off. Automated tests evict the player and then check that the customers stay as they were.
