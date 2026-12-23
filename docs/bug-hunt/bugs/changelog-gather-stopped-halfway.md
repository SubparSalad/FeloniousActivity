Gathering the change notes for a release (`Tools/changes.py --gather`) wrote its three pages one after the other. Stopped halfway, it left the changelog with a version the patch notes didn't have, a second run wrote that version into the changelog twice, and a version name with a letter that can't be saved emptied the changelog. Now it builds all three pages before it writes any, each page replaces the old one in one step, and it refuses a version the changelog already has or a name that would break the list of patch notes.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: d74f8472595d
Title: Gathering a release could empty or double the changelog
Page: checks-and-scripts

## What was broken

```diff
@@ changes.py @@
  def write(name, text):
-     (ROOT / name).write_text(text, encoding="utf-8")
  …
- write(CHANGELOG, text[:place] + changelog_section(title, changes) + text[place:])
- write(notes, draft_notes(f"Felonious Activity {build}: {name}" …
  …
- write(INDEX, TABLE_TOP.sub(lambda top: top[0] + row, read(INDEX), count=1))
```

Gathering turns the small notes about each change into three pages: the changelog, a page of patch notes and the list of those pages. The old code wrote them one at a time, the changelog first. `write_text` empties a file before it writes into it. So a stop in between left some pages new and some old, and a name that could not be saved left the changelog blank. Nothing asked whether the changelog already had that version, so a second run added it again.

## What fixed it

```diff
@@ changes.py @@
+ if f"\n## {title}\n" in text:
+     raise SystemExit(f"  ✗ {CHANGELOG} already has \"## {title}\", …
  …
+ pages = {notes: draft_notes(f"Felonious Activity {build}: {name}" …
+          INDEX: TABLE_TOP.sub(…
+          CHANGELOG: text[:place] + changelog_section(title, changes) + text[place:]}
+ for written in pages.values():
+     written.encode("utf-8")
+ for path, written in pages.items():
+     write(path, written)
```

`raise SystemExit` stops the script with a message, here for a version the changelog already has. All three pages are now put together before the first one is written. `encode` turns text into the form a file holds, so a letter that can't be saved stops the run while nothing has changed. The patch notes go first, so after a stop the next run finds them and refuses.

```diff
@@ changes.py @@
+ beside = path.with_name(f".{path.name}.writing~")
+ try:
+     beside.write_text(text, encoding="utf-8")
+     os.replace(beside, path)
```

`write` now fills a second file beside the page and only then moves it into place with `os.replace`, so no page is left half written. A short name with `|` or square brackets in it is also turned down, because it would break the table of patch notes.
