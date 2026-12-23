The repository check, run before pushing to this public repository, let through small pictures and other non-text files of a type Git LFS wasn't told about, password and key files whose names it didn't know, and a secret file that a later commit had removed but a push would still send. Now it reports all three.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/150
Commit: 84524255159b
Title: The repository check let secrets and binary files slip through
Page: checks-and-scripts

## What was broken

```diff
@@ check-repo.sh @@
! elif [[ … "$size" -gt "$max_bytes" ]]; then
  …
- if [[ "$base" == ".env" || "$base" == .env.* || "$base" == *.pem || "$base" == *.key ]]; then
  …
! done < <(git ls-tree -r -z -l HEAD)
```

Files that aren't text belong in Git LFS, a store beside the history, but only types listed in `.gitattributes` go there. A file of a new type that was under 10 MB raised no question at all. The test for secrets knew four kinds of name. And the last line shows that only the newest commit (`HEAD`) was looked at, so a key removed in a later commit was not seen, although a push sends the older commit too.

## What fixed it

```diff
@@ check-repo.sh @@
+ while IFS=$'\t' read -r -d '' added _removed path; do
+   if [[ "$added" == "-" ]]; then
+     binary["$path"]=1
+   fi
+ done < <(git diff-tree -r -z --numstat --no-renames "$(git hash-object -t tree /dev/null)" HEAD)
  …
+ elif [[ -z "${in_lfs[$path]:-}" && -n "${binary[$path]:-}" ]]; then
```

Git is asked to count the lines of each file. For one it can't read as text it answers `-`, and the file's name is written down in `binary`. Such a file outside Git LFS is now reported, with what to do about it.

```diff
@@ check-repo.sh @@
+ while IFS= read -r -d '' path; do
+   if is_secret "$path" && [[ -z "${reported_secrets[$path]:-}" ]]; then
  …
+ done < <(git log -z --format= --name-only --no-renames --diff-filter=d HEAD --not --remotes)
```

`is_secret` holds a much longer list of names. This second pass runs it over every commit GitHub doesn't have yet (`HEAD --not --remotes`), so a removed key is found before it leaves your computer. The same change also made a missing `Data` folder, or a computer without Python, fail the check. Before, it passed with either one.
