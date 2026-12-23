On a computer, the browser prototype showed light scrollbars that stood out against its dark screens. Now the scrollbars are dark too.

Found: 2026-12-22
Fixed: 2026-12-22
Where: browser prototype
Link: https://github.com/SubparSalad/FeloniousActivity/pull/120
Commit: a852832d2b37
Title: The scrollbars came out light on a computer
Page: browser-controls

## What was broken

```diff
@@ style.css @@
! :root {
    --world: #30343b;
```

This is the top of the style sheet, the file that says how the browser version looks. `:root` is where it keeps settings for the whole page, such as its colors. The screens were painted dark, but nothing told the browser that this was a dark page. So the parts the browser draws by itself, such as scrollbars, came out in its usual light look.

## What fixed it

```diff
@@ style.css @@
  :root {
+   color-scheme: dark; /* scrollbars on a desktop browser */
```

`color-scheme: dark` tells the browser that the page is dark, so it draws its scrollbars to match. The words between `/*` and `*/` are a comment, a note for people that the browser skips.
