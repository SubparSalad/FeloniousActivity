In a friends game only the host's device kept the run's save. When the hosting moved to a friend, the player who had opened the run kept the save from that moment, and it never changed again. If everybody left and that player pressed **Continue** more than ten minutes later, everything played after the move was gone from their device. Found by the second reader of the steadiest-host change, with two real games on a pretend network: 20 minutes after the move the game was at minute 1860 and the save still opened at minute 420.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 579a7261e5a0
Title: Your friends run went old once somebody else hosted
Page: browser-runs

## What was broken

```diff
@@ core.js @@
- stopKeeping: () => { sitting = null; },
```

This line is in `Tools/prototype/core/core.js`. It runs when a window stops being the host. `sitting` is the game's note of which run it is writing down. With `null` in it (which means "nothing"), the code that writes the save stops at its first line. That was on purpose, so that two devices never wrote the same save. But a friend's device has a storage of its own, so nothing was left to bring yours up to date.

## What fixed it

```diff
@@ core.js @@
+ keepSave() {
+   if (sitting || view.phase === 'title' || !storage.ours() || view.saves === writtenSaves) return;
+   writtenSaves = view.saves;
+   if (view.phase === 'evicted') storage.remove('save');
+   else storage.set('save', numbers.join(ask('save').save, playing));
+ },
```

Every window plays the whole game, so your device already knew everything it needed. Now it writes the save every few seconds while somebody else hosts. The first line lists when it shouldn't: this window is the host (which writes its own), no run is open, another window has the run, or nothing has changed. `Tools/prototype/web/friends/member.js` asks one more thing first: is the save here of this same run? If it is of another run, it is left alone.
