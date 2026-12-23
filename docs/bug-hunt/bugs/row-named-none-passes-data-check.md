A row named `none` or `NONE` passed the data check. The game reads row names without minding capitals, so it takes
that for no name at all. The data check now refuses it like `None`.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/279
Commit: a048f8d54513
Title: A row called none slipped past the data check
Page: checks-and-scripts

## What was broken

```diff
@@ Tools/check-data.py @@
- if not ROW_NAME.match(name) or name == "None":
```

`None` is the word the game uses for "nothing here", so no row may be called that. `==` compares letter by letter,
capitals included, so only that one spelling was refused.

## What fixed it

```diff
@@ Tools/check-data.py @@
+ if not ROW_NAME.match(name) or name.lower() == "none":
```

`lower()` turns every capital into a small letter before comparing, so all spellings of the word are caught.
