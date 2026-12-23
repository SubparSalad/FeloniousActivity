A new text stays unread until you have seen it. If you had last put the phone down inside somebody's texts, their next one used to count as read the moment you picked the phone up. It then opened on its home page, with no number on Texts. It also swallowed the first text of a new run.

Found: 2026-12-23
Fixed: 2026-12-23
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/280
Commit: e12a43b34ca2
Title: A new text counted as read before you saw it
Page: browser-runs

## What was broken

```diff
@@ phone.js @@
  update(next) {
    …
    const thread = page === 'thread' && threadOf(contact);
!   if (thread && thread.unread) game.send(`read ${contact}`);
```

`update` runs every time something in the game changes. If you're looking at somebody's texts, a new one from them is read right away, which is right. But `page` and `contact`, the phone's notes of what it shows, were never cleared when you put it down. Picking it up is itself a change in the game, so `update` ran first, thought you were still in Lenny's texts and marked the new one as read. Only then did the phone look for unread texts to open, and found none.

## What fixed it

```diff
@@ phone.js @@
+ closed() {
+   page = 'home';
+   contact = '';
+ },
```

The page calls `closed` on a screen when it goes away. The phone now forgets what it was showing, so it is on its home page until it has picked what to open. The unread text is still unread by then, and that is the one it opens.
