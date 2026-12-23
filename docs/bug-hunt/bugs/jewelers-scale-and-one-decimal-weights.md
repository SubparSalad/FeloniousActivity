The note on the weight text said every weight has at most one decimal, but the jeweler's scale sold later reads
to a hundredth of a gram, so following the note would have hidden what it is for. Now the note and the
translation guide allow two decimals on that scale. The scale isn't in the game yet.

Found: 2026-12-23
Fixed: 2026-12-23
Where: game rules
Link: https://github.com/SubparSalad/FeloniousActivity/pull/247
Commit: 21e7d72fbd73
Title: The jeweler's scale was held to one decimal place
Page: growing

## What was broken

```diff
@@ DT_ScreenText.csv @@
- Weight_Grams,…Every weight in the game. The number has one decimal place at most.
@@ translation.md @@
- | `{Weight}`,…**As Number** with at most one decimal place,…
```

`Weight_Grams` is the one line of text that every weight on screen goes through, and its note tells whoever
builds a screen how to write the number. A scale that reads in steps of 0.01 g needs two digits after the point,
and both the note and the translation guide allowed one.

## What fixed it

```diff
@@ DT_ScreenText.csv @@
+ Weight_Grams,…"Every weight in the game. The number has one decimal place at most, or two on the jeweler's scale."
@@ translation.md @@
+ | `{Weight}`,…at most one decimal place (two on the jeweler's scale),…
```

Both now name the exception. Only the instructions changed, so whoever builds that scale's screen has to follow
them.
