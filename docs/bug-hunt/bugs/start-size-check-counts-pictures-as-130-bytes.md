It was reported that GitHub's check of the browser game's start counts every picture kept in Git LFS as about
130 bytes. GitHub's checks fetch the repository without its LFS files, so a picture there is a few lines of text
that say where the real one is, and the worry was that `Tools/prototype/build/budget.mjs` weighs that text.
It doesn't: since 23 December the check reads those lines and weighs the file by the size they state. GitHub's
own log of pull request 351 lists `title/room.webp` at 4.5 KB, its real weight, not 0.1. What was wrong is that
no test held the check to it. One changed line and it would have weighed the stand-in, with every check still
green while the real start grew past its 450 KB.

Found: 2026-12-24
Fixed: 2026-12-24
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/380
Commit: ec96ea95c4e5
Title: Nothing tested that the size check weighs a picture GitHub never downloaded
Page: checks-and-scripts

## What was broken

```diff
@@ budget.mjs @@
  function contentOf(name) {
    if (!contents.has(name)) {
      const data = readFileSync(join(folder, name));
!     const pointer = data.length < 1024 ? data.toString('latin1').match(LFS) : null;
!     contents.set(name, pointer ? randomBytes(Number(pointer[1])) : data);
    }
```

These lines were right, and they are still there. `contentOf` reads a file of the page. If the file is short
and reads like Git LFS's stand-in ("version https://git-lfs…", then `size 4536`), `pointer[1]` is that size, and
the check weighs 4,536 bytes of noise in its place. Noise doesn't zip, so it weighs what the real picture
does. What was missing is around them: no test in `budget.test.mjs` made a page with such a stand-in, so
no test ever ran the half of the last line that deals with one.

## What fixed it

```diff
@@ budget.test.mjs @@
+ const lfsPointer = (bytes) => `version https://git-lfs.github.com/spec/v1\noid sha256:${'a'.repeat(64)}\nsize ${bytes}\n`;
+   'a file that is only its place in Git LFS, as on GitHub, weighs what the real file does'() {
+     const { code, said } = checked({ 'title.js': 2 * KB, 'title/room.webp': lfsPointer(80 * KB) }, ['title.js', 'title/room.webp']);
+     const over = checked({ 'title/room.webp': lfsPointer(500 * KB) }, ['title/room.webp']);
```

`lfsPointer` writes the same few lines Git LFS leaves in a picture's place. The test makes a page whose
picture is only that stand-in, saying 80 KB, and wants the check to list the picture at 80 KB. Then it makes one
that says 500 KB and wants the start to be over its limit. With the two lines above broken on purpose, the
test fails and says the picture was listed at 0.1 KB.
