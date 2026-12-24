A press that came too late, or a second time, only made the "no" sound. That could happen with the seed packet on the door handle, an answer to a caller's offer, or the end of a trim. Now each one says why.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Commit: 5af6cee275be
Title: Three turned-down presses made a sound and said nothing
Page: browser-controls

## What was broken

```diff
@@ words.js @@
- NotTrimming: '',
- NotHaggling: '',
```

`words.js` is the page's list of what to say when the game turns a press down. Each line is a short code from the game and the words for it. Two codes had empty words, and a third, `NoPacket`, had no line at all. The page shows nothing when the words are empty.

## What fixed it

```diff
@@ words.js @@
+ NoPacket: 'Nothing on the door handle',
+ NotHaggling: 'The haggling is over',
+ NotTrimming: "You're not trimming now",
```

Each code now has words, so the message comes up at the same moment as the sound. A small test, `refusals.test.mjs`, fails if one of them loses its words again.
