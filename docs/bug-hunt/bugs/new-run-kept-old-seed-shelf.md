Starting a new run after one with a full shelf of seed envelopes brought the old shelf up again. The new run has no envelopes, so there was nothing to tip out and no way past the screen. Now a new run starts with no shelf.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Title: A new run was stuck behind the old run's seed shelf
Page: browser-runs

## What was broken

```diff
@@ GameView.cpp @@
  if (HasLooseSeeds())
  {
    …
!   Part("envelopes", Json.Close().Close().Text());
  }
```

The game tells the page what to draw in parts, and the page keeps each part until it is told something new. This told the page about the shelf when the run had loose seeds, and said nothing at all when it had none. So after a new run the page still held the old shelf, with its "one too many", and opened it.

## What fixed it

```diff
@@ GameView.cpp @@
+ else
+ {
+   Part("envelopes", "null"); // said when there is none too: the page keeps the last run's shelf otherwise
+ }
```

`else` runs when the `if` above it didn't. `null` means "nothing here", so the page is now told that the old shelf is gone. Leaving something out is not the same as saying it is empty.
