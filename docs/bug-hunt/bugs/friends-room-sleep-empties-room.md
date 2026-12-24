When the computer that runs the room went to sleep for a while (a closed laptop, say) and woke up, the room thought every player had been silent all that time. It took them all out, without telling them. In 23 of 25 tries the room was still empty a minute later. Found by the second reader of the steadiest-host change, by stopping the pretend clock for 60 seconds.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: 579a7261e5a0
Title: A sleeping laptop emptied the friends room
Page: browser-runs

## What was broken

```diff
@@ room.js @@
  beat() {
    for (const [id, p] of players) if (now() - p.heard > time.GoneMs) this.leave(id);
```

This is in `Tools/prototype/web/friends/room.js`. `beat` runs twice a second. `p.heard` is when the room last heard from a player, and anybody quiet for longer than `GoneMs` is taken out. After a sleep, "now" has jumped ahead, so everybody looks as if they had been quiet for the whole sleep.

## What fixed it

```diff
@@ room.js @@
+ const slept = now() - lastBeat;
+ lastBeat = now();
+ if (slept > time.GapMs) {
+   for (const p of players.values()) {
+     p.heard += slept;
+     p.asked = [];
+   }
+ }
```

The room now remembers when it last ran. If that is much longer ago than half a second, the room itself was asleep. It adds the lost time to each player's `heard`, as if the clock had stopped, and forgets the questions it was still waiting on. So nobody is taken out, and nobody's connection gets the blame.
