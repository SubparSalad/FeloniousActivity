On a PC without Chrome, the browser game's size check said the game's start was 11 KB heavier than it is. With no browser to visit the page, it reads `index.html` to guess what a phone downloads before the title, and `index.html` names `main.js` twice: once to fetch it early and once to run it. The guess added it up twice, though a browser fetches it once. A start above 439 KB would have failed there and passed on GitHub. Now a file that is named twice counts once.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/343
Commit: 9935c417cf24
Title: Without Chrome the size check counted main.js twice
Page: checks-and-scripts

## What was broken

```diff
@@ budget.mjs @@
-   return ['index.html', ...linked].filter((name) => name !== null && isFile(join(folder, name)));
```

`linked` is the list of every file that `index.html` names, in the order it names them. This line put `index.html` in front and kept the names that are real files in the folder. A list can hold the same name twice, and this one did: `main.js` stands in `index.html` on a line that tells the browser to fetch it early, and again on the line that runs it. The check then added up the size of every name in the list, so `main.js` was weighed twice.

## What fixed it

```diff
@@ budget.mjs @@
+   // A file that index.html names twice, once to fetch it early and once to run it, is fetched once.
+   return [...new Set(['index.html', ...linked])].filter((name) => name !== null && isFile(join(folder, name)));
```

A `Set` is a collection that holds each thing once: put `main.js` in twice and it is in there once. `new Set(list)` makes one from the list, and the three dots inside `[...]` turn it back into a list, in the same order and without the repeats. A new test builds a made-up page whose `index.html` names a file twice, runs the check with no browser to find, and reads the size it prints.
