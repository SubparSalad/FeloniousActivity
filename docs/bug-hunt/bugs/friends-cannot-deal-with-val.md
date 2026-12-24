In a game shared with friends, nobody who joined could answer Val or sell to her: every line about her came back refused. A host who had taken over in another seat couldn't use her tin either. Found by the review of the change that added her, before it merged.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Commit: dba387326111
Title: Friends couldn't deal with Val
Page: browser-controls

## What was broken

```diff
@@ friends/member.js @@
-   'offer', 'hold', 'middle', 'theirs', 'count', 'sleep', 'wake', 'letgo', 'saw', 'switch', 'dial', 'pick', 'clip', 'weigh', 'down', 'fill', 'lid']);
```

This is the list of commands a friend's window is allowed to send. It's a safety list: anything not on it is turned away. Val brought a new command, `val`, and the list never heard of it.

## What fixed it

```diff
@@ friends/member.js @@
+   'offer', 'hold', 'middle', 'theirs', 'count', 'sleep', 'wake', 'letgo', 'saw', 'switch', 'dial', 'pick', 'clip', 'weigh', 'down', 'fill', 'lid', 'val']);
+     if (!PLAYER_VERBS.has(line.split(' ')[0]) || line === 'val now' || stopped()) { // `val now` is the tester's line
```

`val` is on the list now. One of its lines, `val now`, makes her text on the spot for testing, so that one is still turned away when a friend sends it. A new command for players has to be added to this list too, and `friends.test.mjs` now plays a sale by a friend.
