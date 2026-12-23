With "Hold to use" set to "Press on and off", the pot still said "Hold to pour". Whoever did that poured
nothing while holding, and started the water by letting go: it then ran until the next press and soaked the
pot. Now the pot says "Press to pour" with that setting, and "Hold to pour" without it.

Found: 2026-12-23
Fixed: 2026-12-23
Commit: a4660fb3b0e9
Title: The pot said to hold when you had to press
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Page: browser-controls

## What was broken

```diff
@@ closet.js @@
- ...base, box: [128, 396, 124, 92], mode: 'pour', verb: 'Hold to pour', stopVerb: page.toggles ? 'Press to stop' : 'Pouring', hintKey: 'pour',
```

`verb` is the word on the pot before you start, and `stopVerb` the word while the water runs. Only the
second one asked about the setting: `page.toggles` is true when it's "Press on and off". The first was fixed
text, so it said "Hold" to everybody.

## What fixed it

```diff
@@ closet.js @@
+ ...base, box: [128, 396, 124, 92], mode: 'pour', verb: page.toggles ? 'Press to pour' : 'Hold to pour', stopVerb: page.toggles ? 'Press to stop' : 'Pouring', hintKey: 'pour',
```

Now both words ask the same question. When a setting changes what a button does, every word on that
button has to look at the setting.
