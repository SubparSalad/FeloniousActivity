The font list script took a mistyped option, such as `--chek`, for letters to look up, and answered that every font has them all. In a copy without its list of letters, it stopped with a Python error instead. Now it turns down an option it doesn't know and shows how to use it.

Found: 2026-12-22
Fixed: 2026-12-22
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/172
Commit: 7719df3b0317
Title: A mistyped option was read as letters to look up
Page: checks-and-scripts

## What was broken

```diff
@@ fontkit.py @@
- if len(sys.argv) > 1:
      for name, letters in load()[0].items():
-         missing = "".join(dict.fromkeys(letter for letter in "".join(sys.argv[1:]) …
```

Typed with some letters after its name, the script says which of them each font can't draw. `sys.argv` is the list of what was typed, and `len(sys.argv) > 1` asks whether anything follows the script's name. Whatever did counted as letters, so `--chek` was looked up as two dashes, a c, an h, an e and a k. The fonts have all of those. `load()` reads the list of letters, so where that list was missing, Python stopped there with an error.

## What fixed it

```diff
@@ fontkit.py @@
+ parser = argparse.ArgumentParser(description="Know which letters the game's fonts can draw.")
+ parser.add_argument("letters", nargs="*", help="say which of these letters …
+ options = parser.parse_args()
+ if options.letters:
```

`argparse` is Python's own reader for what was typed. It is told that the script takes letters, any number of them (`nargs="*"`). A word that starts with two dashes now counts as an option instead. The only one this script knows is `--help`, so for any other it stops and says what it didn't understand.
