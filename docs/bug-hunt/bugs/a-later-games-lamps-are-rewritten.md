A save with a kind of lamp this page doesn't know opened as if it had the two cheap lamps, and saving again wrote over what was there. The page now says the save is from a newer game.

Found: 2026-12-24
Fixed: 2026-12-24
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 5f47eecdd506
Title: A later game's lamps were opened as cheap ones and saved over
Page: saves-lost

## What was broken

```diff
@@ GameSave.cpp @@
- Loaded.LampCm = Lamps.Lamps[0].HeightCm;
- Loaded.Lamp2Cm = Lamps.Lamps.size() > 1 ? Lamps.Lamps[1].HeightCm : 0.f;
```

The save says which lamp hangs on which hook. These two lines read only the heights and took the first entry as the left lamp, whatever it was.

## What fixed it

```diff
@@ GameSave.cpp @@
+ if (!bTwo || Hook < 0 || bHung[Hook] || Lamp.GearRow != LampRow || !Lamp.bOn)
+ {
+   OutWhy = "NewerSave";
+   return Loaded;
+ }
```

Every entry has to be a lamp this page writes: the right kind, on one of its two hooks, each hook once. Anything else is refused, so nothing is written over.
