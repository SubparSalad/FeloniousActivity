In a copy of the repository that can't see GitHub's `main`, the changes check couldn't tell whether a line had been typed into `CHANGELOG.md` by hand, yet it passed and said that nothing had been added. Now it says that this part wasn't checked, and why.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: d74f8472595d
Title: The changelog check vouched for what it never compared
Page: checks-and-scripts

## What was broken

```diff
@@ changes.py @@
  before = on_main()
  if before is not None:
      problems += written_by_hand(before, text)
  …
  if options.check:
!     print(f"  ✓ … and nothing was added to {CHANGELOG} by hand.")
```

Nobody should type new lines into the changelog, so the check compares it with the copy on `main`. `on_main` looks that copy up. When Git can't, `on_main` hands back `None`, which means "no answer". The `if` then skipped the comparison, but the last line was printed either way, and it claimed something nobody had looked at.

## What fixed it

```diff
@@ changes.py @@
+ compared = before is not None
+ if compared:
+     problems += written_by_hand(before, text)
  …
+ if compared:
+     print(f"  ✓ … and nothing was added to {CHANGELOG} by hand.")
+ else:
+     print(f"  ✓ … This copy couldn't compare {CHANGELOG} with origin/main …
+           "… so whether a line was added to it by hand was not checked.")
```

`compared` keeps a note of whether the comparison could happen, `True` or `False`. The old message is now only printed when it did. `else` covers the other case: the check still passes, but says plainly that this part was not looked at.
