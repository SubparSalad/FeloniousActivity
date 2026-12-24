Most lines use a straight apostrophe, but five used a curly one, so the same word looked two ways: "they're dry in time to sell" and "A jar hasn't been aired yet" on the drying screens, and "A quick lift won't clear it", "The lid's on. Open it first." and "The lid's on." on the jars. All five use the straight one now.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/432
Commit: 015350d017a8
Title: Five lines used a different apostrophe from the rest
Page: browser-controls

## What was broken

```diff
@@ jars.js @@
- const SWEATING = 'Still sweating. A quick lift won’t clear it.';
  …
-       if (capped) { nag('The lid’s on. Open it first.'); return; }
  …
-       if (capped) { nag('The lid’s on.'); return; }
```

The words a player reads sit in the code between quote marks. These lines were typed with the curly apostrophe `’`, which looks a little different on screen from the straight `'` that every other line uses.

## What fixed it

```diff
@@ jars.js @@
+ const SWEATING = "Still sweating. A quick lift won't clear it.";
  …
+       if (capped) { nag("The lid's on. Open it first."); return; }
  …
+       if (capped) { nag("The lid's on."); return; }
```

A straight apostrophe is also a single quote mark, so inside `'…'` the computer would think the sentence ended at "won". Putting the whole sentence between double quotes `"…"` instead lets the apostrophe be an ordinary letter. The two lines in `drying.js` were changed the same way.
