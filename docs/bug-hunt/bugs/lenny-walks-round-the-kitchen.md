Lenny texted "a walk round the kitchen", which is how a British speaker says it. Lenny now says "around".

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 4e4ea99d3ca7
Title: Lenny sounded British for one text
Page: browser-controls

## What was broken

```diff
@@ DT_Barks.csv @@
- … so I'll take them for a walk round the kitchen - Lenny …
```

This is one of Lenny's texts in the table of single lines. Everybody in the game is American.

## What fixed it

```diff
@@ DT_Barks.csv @@
+ … so I'll take them for a walk around the kitchen - Lenny …
```

The one word changed. [The word list](../../browser/word-list.md) now settles this kind of choice.
