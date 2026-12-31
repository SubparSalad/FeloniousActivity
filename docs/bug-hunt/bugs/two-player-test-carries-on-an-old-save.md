The two-player test failed the second time it was run: it expected 99 baggies on the table and found 98. Nothing was wrong in the game. The host's game had carried on with the save the test's previous run left behind, in which one bag was already sealed.

Found: 2026-12-31
Fixed: 2026-12-31
Where: tools
Title: The two-player test failed when it was run twice
Page: checks-and-scripts

## What was broken

```diff
@@ Tools/two-player-test.sh @@
- mkdir -p "$OUT"
```

The host is started with `-TestSaves`, so it plays on a save of its own and never touches a real run. Nothing emptied that save before the test, so what the test found depended on which test had run last.

## What fixed it

```diff
@@ Tools/two-player-test.sh @@
+ mkdir -p "$OUT"
+ rm -rf "$REPO_ROOT/Saved/SaveGames/FeloniousTests"
```

The script now deletes the tests' save first, so every run starts a new game. A test has to begin from the same place each time, or its answer says something about yesterday's run instead of today's code.
