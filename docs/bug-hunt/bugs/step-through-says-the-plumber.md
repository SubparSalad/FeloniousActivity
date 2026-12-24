Step through a run said "The Plumber left a branch to dry", when the name is just Plumber. The "The" is gone.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 4e4ea99d3ca7
Title: Step through a run said "The Plumber"
Page: browser-controls

## What was broken

```diff
@@ walk.js @@
-      case 'Craft.Branch.Given': news(step, 'The Plumber left a branch to dry'); return;
```

Each `case` here turns one kind of event in a run's log into a sentence. This one is for the branch Plumber leaves, and it treated the name like a job title.

## What fixed it

```diff
@@ walk.js @@
+      case 'Craft.Branch.Given': news(step, 'Plumber left a branch to dry'); return;
```

The sentence now uses the name the same way the rest of the game does.
