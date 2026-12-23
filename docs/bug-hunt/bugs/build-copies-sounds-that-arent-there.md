On a copy of the project where the sound files were never downloaded, the browser game built without a
warning anybody would see, and then played only its made-up tones instead of the recordings. Git LFS leaves
a small text file in place of each sound, and the build copies those. The published page has the real
sounds. A short note had been added to the middle of the build's messages the same day. Now the build ends
with one warning that says how many sounds are missing and to run "git lfs pull". It still builds, because
GitHub's checks build without the sounds.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/291
Commit: c6e05401491c, 3f7c9a39068e
Title: The browser game built without its sounds and hardly said so
Page: checks-and-scripts

## What was broken

```diff
@@ build-prototype.sh @@
- if grep -rqs "^version https://git-lfs.github.com/spec/v1" "$OUT/sounds"; then
-   echo "Note: the sounds here are still Git LFS placeholders, so the page plays its tones instead. Get them with: git lfs pull"
- fi
```

Big files such as sounds are kept by Git LFS. Until they are downloaded, each is a few lines of text with the
same name, and copying one works like copying any file, so nothing failed. These lines looked for that text
and printed a note. The note came before the list of what was built, began with "Note", and looked like
every other line.

## What fixed it

```diff
@@ build-prototype.sh @@
+     IFS= read -r -n 23 First < "$Sound" || true
+   fi
+   if [[ "$First" == "version https://git-lfs" ]]; then
+     POINTERS=$((POINTERS + 1))
```

`read -n 23` takes the first 23 characters of a file, and no more. A file that starts with those words is a
placeholder, not a sound, and `POINTERS` counts them.

```diff
@@ build-prototype.sh @@
+ if ((POINTERS > 0)); then
+   echo >&2
+   echo "WARNING: $POINTERS of the sounds were never downloaded, so this page plays made-up tones in their place. To get them, run: git lfs pull  (then build again)" >&2
```

This runs after everything else, so the warning is the last thing on the screen. `>&2` sends it where error
messages go. The script doesn't stop with an error, so a check that builds without sounds still passes.
