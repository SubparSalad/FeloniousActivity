In the PC game's settings rules, a player with the largest text would have found captions small again once they got a size setting of their own. Now captions keep their size until it's picked.

Found: 2026-12-24
Fixed: 2026-12-24
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/456
Commit: 50ab104159a1
Title: Captions would have shrunk when their own size setting arrived
Page: people-and-words

## What was broken

```diff
@@ SettingsModel.cpp @@
- return Setting->Default;
```

A new setting that nobody has touched reads as its default, which here is Normal, whatever Text size said.

## What fixed it

```diff
@@ SettingsModel.cpp @@
+ if (Name == "CaptionSize" && Accept(Setup, *Setting, Get(Setup, Values, "TextSize"), Fits))
+     return Fits;
```

While nobody has picked a caption size, it reads as the Text size.
