If the code of the seed shelf screen couldn't be downloaded, such as with the connection gone, the game showed an empty screen with no button to leave it. Now it goes back to the room, and tries the shelf again after the next cut of a seeded plant, the next run or a reload.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Title: A seed shelf that didn't download left a blank screen
Page: browser-controls

## What was broken

```diff
@@ later.js @@
! }).catch(() => { asked = false; if (root.parentNode?.id === 'overlay') app.game.back(); });
```

Some screens are downloaded only when they are first opened. `.catch` runs when that download fails. It took the empty screen down only if it sat over the room (`overlay`), and the seed shelf covers the whole page. It also has no Escape and no other way out, so the player was left looking at nothing.

## What fixed it

```diff
@@ later.js @@
+ }).catch(() => { asked = false; if (root.parentNode) app.game.back(); });
@@ envelopes.js @@
+ const fetched = () => load().catch((error) => { fresh = -1; throw error; });
+ wants: (view) => ((fresh > 0 || (!fresh && view.envelopes?.over > 0)) && view.phase === 'awake' && app.open !== 'bud' ? 'envelopes' : null),
```

Now any screen that is up and has no code is taken down. That alone would not be enough: the shelf opens by itself, so it would open again at once, fail again, and go round for ever. `fresh = -1` is a note that the download failed, and while it is there `wants` doesn't ask for the screen. `throw` passes the failure on, so `later.js` still hears of it. The next cut or run clears the note.
