A save with a plant this page can't grow in the second or third pot said it couldn't be read. It now says it is from a newer game, as for the first pot.

Found: 2026-12-24
Fixed: 2026-12-24
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 5f47eecdd506
Title: A newer plant in a second pot read as a broken save
Page: saves-damaged

## What was broken

```diff
@@ GameSave.cpp @@
- if (!SaveSim::ReadPlant(*Section, Saved, Problem) || !PutIn(InPot, Saved))
- {
-   OutWhy = "BadSave";
```

Two different troubles shared one answer: bytes that can't be read, and a plant this page has never heard of.

## What fixed it

```diff
@@ GameSave.cpp @@
+ if (!PutIn(InPot, Saved))
+ {
+   OutWhy = "NewerSave";
```

They are asked one after the other now, and the unknown plant gets its own answer, "from a newer game".
