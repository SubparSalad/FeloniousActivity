Putting the phone away cut the sound off in the middle, and the lamp went on humming under the pause card. Now the sound fades out when you leave and back in when you return, and the room is quiet while the game is paused.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Title: Putting the phone away cut the sound dead
Page: browser-controls

## What was broken

```diff
@@ sound.js @@
  stop() {
    if (!audio) return;
-   audio.close().catch(() => {});
    audio = null;
```

`stop()` runs when you leave the page. `audio` is the browser's whole sound machine, and `close()` switches it off at once, whatever it is playing. A speaker that jumps from a sound to nothing makes a click. The hum had its own fault: the page set it by where you stood, and never asked whether the game was paused.

## What fixed it

```diff
@@ soundmix.js @@
  function stop() {
    if (!audio) return;
+   const old = audio;
+   const { gain } = bus.door;
+   gain.setValueAtTime(gain.value, old.currentTime);
+   gain.linearRampToValueAtTime(0, old.currentTime + LEAVE_S);
+   setTimeout(() => old.close().catch(() => {}), LEAVE_S * 1000 + 100);
    audio = null;
  …
  function places() {
+   const here = scene.phase === 'awake' && !scene.still;
```

Everything you hear now goes through one last volume knob, `bus.door`. Leaving turns that knob from where it is down to 0 over `LEAVE_S` seconds, and only then switches the machine off. `old` remembers which machine to switch off, because a new one may have been started by then. And `places()`, which sets the sounds of the room, now asks first whether the game is running: `still` is true while a card stops it, and then every one of them goes to 0.
