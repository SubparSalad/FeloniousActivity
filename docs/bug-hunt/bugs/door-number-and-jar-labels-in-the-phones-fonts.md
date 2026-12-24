The number on the hall door and the labels in the jar close-ups were written in whatever font the phone had.
The door's "4A" asked for Georgia, and the jars for an iPhone's or Windows' handwriting, so each phone showed
something else, and an Android showed a plain cursive. The game brings its own three fonts, and these two still
named their own. Found by the new scoring command (`build/quality.mjs`, its line U1), which reads what font
every word on its tour is written in, and by the review of the fonts before that.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/380
Commit: 6f4949b8b12f
Title: The door number and the jar labels used the phone's own fonts
Page: browser-controls

## What was broken

```diff
@@ caller.css @@
- font: 700 12px/1 Georgia, serif;
@@ jars.js @@
- const HAND = "font-family: 'Bradley Hand', 'Noteworthy', 'Segoe Print', casual, 'Comic Sans MS', cursive";
```

A browser can only draw a font it has. Naming `Georgia` or `'Bradley Hand'` asks the phone for its copy, and a
phone without one draws the next name in the list, or its own default. So the game looked different from one
phone to the next, and the jars' handwriting was meant for Apple and Windows only. `HAND` is a piece of text
the page puts into the `style` of each label it draws.

## What fixed it

```diff
@@ caller.css @@
+ font: 700 12px/1 var(--ui);
@@ jars.js @@
+ const HAND = 'font-family: var(--hand); font-weight: 400';
```

`var(--ui)` and `var(--hand)` are names the style sheet `kit.css` gives to the game's own fonts, so every phone
draws the same ones. The handwriting font has a single weight, 400. The labels used to ask for bold (700), and a
browser fakes bold by drawing each letter twice a little apart, which smears it, so they now ask for 400. A test
(`build/fonts.test.mjs`) now reads every file of the page and fails when one names a font of its own.
