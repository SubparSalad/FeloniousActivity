The report of `bash Tools/replay-session.sh --example casual` named its log in a scratch folder that was gone by the time you read it. Now the example's log is kept in `Saved/Playtest/examples`, away from the logs of real sessions, and the example's walk page goes beside it.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: e85b74085169
Title: The example report named a log that was deleted as the script ended
Page: balance-tools

## What was broken

```diff
@@ replay-session.sh @@
  trap 'rm -rf "$BUILD_DIR"' EXIT

- "$BUILD_DIR/replay-session" --example "$EXAMPLE" "$BUILD_DIR/example.log"
- LOGS=("$BUILD_DIR/example.log" "${LOGS[@]}")
```

`BUILD_DIR` is a scratch folder where the script builds its program. The `trap` line books a chore for later: when the script ends, delete that folder and everything in it. The example's log was written inside it, so the report named a file that was gone by the time you could open it.

## What fixed it

```diff
@@ replay-session.sh @@
+ mkdir -p "$REPO_ROOT/Saved/Playtest/examples" # Git ignores Saved
+ EXAMPLE_LOG="$REPO_ROOT/Saved/Playtest/examples/$EXAMPLE.log"
+ "$BUILD_DIR/replay-session" --example "$EXAMPLE" "$EXAMPLE_LOG"
+ LOGS=("$EXAMPLE_LOG" "${LOGS[@]}")
```

`mkdir -p` makes the folder if it isn't there yet. The example's log now goes in a folder that stays. A walk page is saved beside its log, so the example's page lands there too, and the special rule that moved it somewhere else is gone.
