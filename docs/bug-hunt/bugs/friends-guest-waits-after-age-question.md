On a website that asks the age question, a friend who joined a room with the game paused, or at the end of a day, was left on the title after saying yes, until the host's game moved or they pressed **New run**. And if the host left while the friend was still on the question, the friend became the host, and saying yes opened the room with no morning card. Tried in the browser with the question switched on. The question is switched off today.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/455
Commit: 8fa418bd56cb, 11a53686ad46
Title: A friend was left on the title after the age question
Page: browser-runs

## What was broken

```diff
@@ member.js @@
- if (at.view.phase === 'title') {
-   if (!entered && !hosting && at.open !== 'age') at.game.resume(); // a website asks its age question first
- } else at.take(answer(true, '', changed, cues));
```

A friend's screens are let into the run by `show`, and `show` only runs when something new arrives from the room. While the age question was up, `show` rightly did nothing. Saying yes then led to the title, but saying yes sends nothing to the room. With the game paused, or a day over, nothing new arrived, so nobody ever looked again.

## What fixed it

```diff
@@ member.js @@
+ function walkIn(at) {
+   if (at.view.phase === 'title' && !entered && !asking() && (!hosting || (running() && !stalled()))) at.game.resume();
+   if (at.view.phase !== 'title') entered = true;
+ }
  …
+ const at = page();
+ if (at && inRoom && !catching && real.view().phase !== 'title') walkIn(at);
```

`walkIn` does the letting in, and it is now also called from `beat`, the room's clock, which runs ten times a second whether or not anything arrives. `entered` remembers that the screens have been in, so quitting to the title stays there. `asking()` is true while the question is up, and until the page has walked in, the screens are no longer told anything of the run (`tellPage`), so the morning card isn't skipped.
