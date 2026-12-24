After the extra pots or the second lamp were taken away in the Sandbox, or a new game was started, the page was still told about them. It is now told that they are gone.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/464
Commit: 78c0b9c2ca9b
Title: A pot that was taken away stayed on the page
Page: browser-runs

## What was broken

```diff
@@ GameView.cpp @@
- Part("lamps", Lamps.Close().Text());
- }
```

The list of pots was only sent while there was more than one. The page keeps whatever it was last told about a part, so when the list simply stopped coming, the page went on believing in the second pot.

## What fixed it

```diff
@@ GameView.cpp @@
+ else
+ {
+ 	Part("pots", "null");
+ 	Part("lamps", "null");
+ }
```

`else` is what happens when the `if` above it isn't true: here, when there is only one pot and one lamp. It now sends `null`, which means "nothing here", and that replaces the old list.
