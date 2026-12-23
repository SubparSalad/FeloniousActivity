A line of narration no longer lies over the question what to call your harvest, or over the trimming screen. It used to stay up for some seconds and cover the very words that say what to do.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Commit: 11c134ec2c37
Title: A thought covered the question
Page: browser-runs

## What was broken

```diff
@@ main.js @@
  under = open && !forced.includes(open) && wanted === 'naming' ? [open] : [];
! show(wanted);
```

This part opens the screens the game brings up by itself, such as trimming and naming. When you open a screen, such as the phone, the page first takes away a thought that is still on it. That lives in the code for *your* press, and these screens don't come from a press. They went straight to `show`, and the thought stayed on top.

## What fixed it

```diff
@@ main.js @@
+ captions.quiet(); // nor may a thought lie over what it asks
```

`captions` are the lines at the top of the screen, and `quiet` takes away the narrator's, but never cuts off a person who is talking. It now runs for these screens too.
