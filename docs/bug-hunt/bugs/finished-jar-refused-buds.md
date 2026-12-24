A jar that already had its harvest, and had been bagged from, was taken for a half-poured one. The jar screen picked it and then refused every bud. Now only the jar being filled counts as half poured.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: d58df5be5831
Title: A finished jar was taken for a half-poured one
Page: browser-runs

## What was broken

```diff
@@ jars.js @@
- const half = view.jars.find((v) => v.grams > 0 && v.grams < holds(v) - 0.05);
```

The jar screen picks which jar you stand at. It guessed that any jar with something in it, but less than it holds, was half poured. A finished jar with a bag taken out looks just like that, so the guess was wrong.

## What fixed it

```diff
@@ jars.js @@
+ const half = view.jars.find((v) => v.pouring); // less than it holds can also mean bagged from, or dried out
@@ Drying.cpp @@
+ if (Poured > 0.f)
+ {
+   Json.Bool("pouring", true); // the one being filled: a jar with less than it holds may be done
+ }
```

The game's core knows which jar is being filled, so now it says so with a `pouring` mark, and the screen reads the mark. Ask the part that knows instead of guessing from a weight.
