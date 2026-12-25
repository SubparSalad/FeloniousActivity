Four links on the bug hunt pages went nowhere. A bug's own file can link to a plan or to another bug, and the script copied that link to a page in a different folder without changing it. Now the script works out where the link leads and writes the way there from the new page.

Found: 2026-12-25
Fixed: 2026-12-25
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/488
Commit: a4e14e335e50
Title: Links on the bug hunt pages went nowhere
Page: checks-and-scripts

## What was broken

```diff
@@ Tools/bugs.py @@
- return f"- **{named(self.where)}.** {self.words}{link}"
```

`self.words` is the bug's text, exactly as its file has it. A link such as `../../proposals/save-plan.md` means "go up two folders, then into proposals". That is right from the folder the bug's file is in. The bug hunt page is one folder higher, so from there the same directions end up outside `docs/`, where there is no such page.

## What fixed it

```diff
@@ Tools/bugs.py @@
+ return f"- **{named(self.where)}.** {moved(self.words, HUNT)}{link}"
+     place = posixpath.normpath(posixpath.join(BUGS, path))
+     return f"]({posixpath.relpath(place, folder)}{hash_}{heading})"
```

`moved` is a new helper. The first new line hands it the text and the folder the page is in (`HUNT` is `docs/bug-hunt`). The second works out the real address: it starts in the folder with the bug files (`BUGS`) and follows the link. The third asks for the way to that address from the page's own folder (`relpath` is short for relative path). Full web addresses and quoted code stay as they are.
