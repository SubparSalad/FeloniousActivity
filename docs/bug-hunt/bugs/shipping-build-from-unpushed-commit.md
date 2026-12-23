A shipping build could be packaged from a commit that was never pushed to GitHub, so nobody else could get the code the build was made from. Now `Tools/package-game.sh --shipping` stops and says to push first. Test builds can still be made from a commit that isn't pushed.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: d74f8472595d
Title: A build for others could come from code that was never pushed
Page: checks-and-scripts

## What was broken

```diff
@@ package-game.sh @@
  python3 "$REPO_ROOT/Tools/versions.py" --release || exit 1
! if [[ -n "$CHANGES" ]]; then
    stop "These changes aren't committed yet. Commit and push them first, then package again:"$'\n'"$CHANGES"
  fi
  NAME="$VERSION"
```

A shipping build is one you hand to somebody else, so this part makes sure the code is safely saved first. `CHANGES` lists what isn't committed yet, and `-n` means "isn't empty". The message says to commit and push, but only the commit was checked. A commit that had never left your PC went straight through.

## What fixed it

```diff
@@ package-game.sh @@
+ if [[ -n "$(git -C "$REPO_ROOT" rev-list -1 HEAD --not --remotes)" ]]; then
+   stop "The last commit isn't on GitHub yet. Push it first (in VS Code: Sync Changes), then package again."
+ fi
```

This asks Git for a commit that your copy has and GitHub doesn't, going by what Git remembers from the last push or pull. If there is one, `stop` shows the message and ends the script before anything is built.
