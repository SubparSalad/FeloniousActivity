A button on the title page of the browser prototype was called "Try other numbers", which didn't say what it was. It's now called Sandbox, on every page that mentions it.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/182
Commit: b99373131369
Title: The button "Try other numbers" didn't say what it was
Page: browser-runs

## What was broken

```diff
@@ cards.js @@
- <button class="btn wide" data-act="sliders">Try other numbers</button>
```

This line puts a button on the title page, and the words before `</button>` are what you read on it. "Try other numbers" didn't say what was behind it: sliders that change a few of the game's numbers for a run of your own.

## What fixed it

```diff
@@ cards.js @@
+ <button class="btn wide" data-act="sliders">Sandbox</button>
@@ sliders.js @@
+ root.innerHTML = `<div class="screen-head"><h2>Sandbox</h2>…
+ <div class="screen-body"><p class="dim">Play by your own rules. The normal game stays as it is.</p>
```

Only the words changed. `data-act="sliders"` says what the button does, and that part stayed the same. The screen it opens is now headed Sandbox too, with a new sentence that says what it is for.
