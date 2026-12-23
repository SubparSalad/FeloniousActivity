# How each bug was fixed

For every bug in the [bug hunt](../README.md) that has been fixed: the code that was broken, the code that replaced it, and what both of them do, in plain words.

## Find a fix

<!-- The list: made by Tools/bugs.py -->

<!-- End of the list -->

## How to read a fix

Every fix is told in the same order: what went wrong, the code that did it, and the code that put it right. Here is the smallest one, whole:

**What was broken**

```diff
@@ main.js @@
- let lampWanted = 0;
```

**What fixed it**

```diff
@@ main.js @@
+ let lampWanted = null; // where the hand has the lamp, while it moves
```

| You see | It means |
| --- | --- |
| `@@ main.js @@` | The file the lines are from. In VS Code, **Ctrl+P** and the name opens it |
| `-` and red | This line was wrong, and the fix took it out |
| `!` and orange | The trouble was here, though the line itself is still there. Often something was missing next to it |
| `+` and green | The fix put this line in |
| no sign and no color | A line around it, so the others make sense |
| `…` | Something left out to keep it short |
| `//` or `#`, then words | A note for people. The computer skips it |
