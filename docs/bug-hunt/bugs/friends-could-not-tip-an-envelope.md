In a room with friends, a friend who tapped "Tip it out" twice on a full seed shelf was refused, so only the host could choose. Now a friend can tip one out.

Found: 2026-12-24
Fixed: 2026-12-24
Where: browser prototype
Title: Friends couldn't tip out a seed envelope
Page: browser-controls

## What was broken

```diff
@@ member.js @@
! export const PLAYER_VERBS = new Set(['closet', 'look', 'soil', 'packet', 'seed', 'feed', 'pour', 'lamp', 'cut', 'trim', 'clear', 'stash',
!   …'joint', 'pull', 'val']);
```

A friend's window sends its commands to the host's window, which runs only the ones on this list. That stops a friend from starting the run over or speeding up the clock. The new command `tip` was never added to the list, so the host turned it down as unknown.

## What fixed it

```diff
@@ member.js @@
+ …'joint', 'pull', 'tip', 'val']);
```

`tip` is now on the list. A command a player can give has two homes: the game that runs it, and this list that lets a friend ask for it.
