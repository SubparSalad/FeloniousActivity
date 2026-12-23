`bash Tools/replay-session.sh --walk F1.log F1` gave both logs the same page, so the second tester's walk replaced the first one's. Now every log gets a page of its own, also when one log is given twice.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: e85b74085169
Title: Two logs could share a walk page, and one replaced the other
Page: balance-tools

## What was broken

```diff
@@ replay-session.sh @@
  Page="$Folder/${Name%.*}.walk.html"
  if [[ -z "${Name%.*}" || " ${PAGES[*]} " == *" $Page "* ]]; then
!   Page="$Folder/$Name.walk.html" # …
  fi
```

This picks a name for each log's page. `${Name%.*}` is the file's name with its ending cut off, and `PAGES` holds the names already taken. If the name was taken, the script tried the whole file name, once. A log called `F1` has no ending to cut, so both tries gave `F1.walk.html`, and the second walk was written over the first.

## What fixed it

```diff
@@ replay-session.sh @@
+ Count=2
+ while [[ " ${PAGES[*]} " == *" $Page "* ]]; do
+   Page="$Folder/$Name-$Count.walk.html" # …
+   Count=$((Count + 1))
+ done
```

`while` repeats the lines between `do` and `done` for as long as the name is taken. It tries `-2`, then `-3`, until it finds a free one. Checking until a name is free works however many logs share one, where a single spare name did not.
