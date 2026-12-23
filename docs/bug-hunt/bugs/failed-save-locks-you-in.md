As the screens were planned, a night that couldn't be saved would have left Wake up greyed out for good, and New run would not have asked before throwing away a save that the game couldn't open. Now Wake up works after a failed save, with a red line that says why, and New run asks first. The screens aren't built yet, so nobody saw this happen.

Found: 2026-12-22
Fixed: 2026-12-22
Where: saves
Link: https://github.com/SubparSalad/FeloniousActivity/pull/172
Commit: 4fffc0efaf59
Title: A night that couldn't be saved would have locked you in
Page: saves-lost

## What was broken

```diff
@@ end-of-the-day.md @@
- … WakeUp can't be pressed until Saved shows, …
```

This guide says what to build for the end of the day. The Wake up button waited for the word "Saved", which only shows after a save that worked. With a full disk that never comes, so the button would have stayed grey.

```diff
@@ ui/README.md @@
- … With a save, New run asks first, and the safe answer has focus.
```

A damaged save, or one from a newer version of the game, can't be continued, so it didn't count as "a save" here. New run would have deleted it without a question.

```diff
@@ SaveStore.cpp @@
- WhyNoWriting = bAllGone ? ESaveProblem::None : ESaveProblem::CantWrite;
```

This line picks which trouble to report (`? :` is a short "if"), and after a failed delete it picked the one that blames the disk. A full disk never stops a delete, but on Windows another program holding a file can.

## What fixed it

```diff
@@ end-of-the-day.md @@
+ … until the night's save has been tried. … Either way WakeUp works from that moment, …
```

The button now waits for the save to be tried, not for it to work. After a failed save the trouble is written in red where "Saved" would be.

```diff
@@ ui/README.md @@
+ … It also asks when a save is there that the game can't open, …
```

New run now asks about a save that the game can't open, too.

```diff
@@ SaveStore.cpp @@
+ WhyNoWriting = bAllGone ? ESaveProblem::None : ESaveProblem::CantRead;
```

A failed delete now says "another program is using the save", which fits the cause. The same change also taught the text check to catch a misspelled name in curly brackets, such as `{Dya}` for `{Day}`, which a player would have read as it stands.
