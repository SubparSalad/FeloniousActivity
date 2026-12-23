A change note whose `Players:` or `Coming:` line had no empty line above it passed the check, and the line then never reached the patch notes, or came out glued to the line above it. One note on main had this: its line about texts that aren't in the game yet would have gone out among the things players can see today. Now the check names the file and says the line needs an empty line above it.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: d74f8472595d
Title: A patch note line with no empty line above it went missing
Page: checks-and-scripts

## What was broken

```diff
@@ changes.py @@
- paragraphs = [" ".join(part.split()) for part in re.split(r"\n\s*\n", text.strip())]
  self.entry, rest = paragraphs[0], paragraphs[1:]
```

A change note is a short text file: what changed, then an empty line, then a line for the patch notes. `re.split` cuts the file apart at empty lines, and `" ".join(part.split())` runs each piece together into one long line. With no empty line there is no cut, so the `Players:` line became the end of the paragraph above it. The script only looks for that word at the start of a piece. So a `Coming:` line right under a `Players:` line was read as part of that line.

## What fixed it

```diff
@@ changes.py @@
+ GLUED = re.compile(r"\s*(Players|Coming):")
  …
+ parts = re.split(r"\n\s*\n", text.strip())
+ for part in parts:
+     for line in part.splitlines()[1:]:
+         glued = GLUED.match(line)
+         if glued:
+             self.problems.append(f"the line that starts with {glued[1]}: needs an empty line above it. …
```

Now the check also looks inside each piece. `part.splitlines()[1:]` is every line of the piece except its first. If one of those begins with `Players:` or `Coming:`, there is text right above it, and the check adds that to its list of problems.
