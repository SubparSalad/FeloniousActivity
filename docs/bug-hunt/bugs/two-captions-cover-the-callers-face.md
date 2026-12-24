When somebody at the door had two lines to say, the second caption came up under the first one while that was still there, and together they covered the face of the person talking. On a small phone even one was enough. Now a person says one line at a time, and on a short screen the line takes the place of the goal strip at the top while it is up.

Found: 2026-12-23
Fixed: 2026-12-24
Where: browser prototype
Title: Captions covered the face of the person talking
Page: browser-controls

## What was broken

```diff
@@ captions.js @@
- show(who + escapeHtml(item.text), item.who ? 'speech' : 'thought', ms * (waiting.length ? 1.25 : 1));
- if (waiting.length) timer = setTimeout(next, ms * 0.75);
```

`ms` is how long a line needs to be read. The first line stayed up for one and a quarter times that, and the next one came after three quarters of it. So for half a reading time both were on the screen, one above the other.

## What fixed it

```diff
@@ captions.js @@
+ show(who + escapeHtml(item.text), item.who ? 'speech' : 'thought', ms * (waiting.length && !item.who ? 1.25 : 1));
+ if (waiting.length) timer = setTimeout(next, item.who ? ms : ms * 0.75);
```

`item.who` is the name of the person speaking, and it is empty for your own thoughts. When there is a name, the line stays for exactly its reading time and the next one waits for exactly as long, so they take turns. Your own thoughts still overlap a little, because there is no face to cover.

```diff
@@ style.css @@
+ @media (max-height: 640px) {
+   #app.goals #captions:has(.speech) { top: 8px; … }
+   #app.goals:has(#captions .speech) #goalstrip { opacity: 0; }
+ }
```

The first line is a question to the browser: is the screen 640 points high or less? Only then do the rules inside count. `:has(.speech)` means "while there is something a person says in it". So on a small phone the line moves up to where the goal strip is, and the strip can't be seen until the line is gone.
