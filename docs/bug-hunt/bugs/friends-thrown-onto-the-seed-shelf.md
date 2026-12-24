In a room with friends, when one player cut a seeded plant, the seed shelf came up in everybody's window, whatever they were doing. Now a new envelope is shown only to the player who cut. A shelf with one too many still comes up for everybody, since anybody may choose which to tip out.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Title: One player's cut threw everybody onto the seed shelf
Page: browser-controls

## What was broken

```diff
@@ member.js @@
- export const personal = (cue) => cue.cue === 'NameSuggested' || cue.cue === 'JarCount' || (cue.cue === 'Say' && cue.where === 'thought');
```

A "cue" is the game saying that something just happened. Every window in a room plays the same game, so every window hears every cue. `personal` lists the ones meant only for the player who did it. The new `Seeds` cue, which opens the shelf, was not on the list.

## What fixed it

```diff
@@ member.js @@
+ export const personal = (cue) => cue.cue === 'NameSuggested' || cue.cue === 'JarCount' || cue.cue === 'Seeds' || (cue.cue === 'Say' && cue.where === 'thought');
```

`===` asks "is it the same?", and `||` means "or". With `Seeds` on the list, only the window of the player who cut passes it on to the screens. The others still get the envelope on their shelf, without the screen jumping up.
