Ctrl-C while the balance sweep, the long game or the session replay was still building stopped the script and left its compilers running, which then printed errors into the terminal. Now the compilers stop with the script, and they are started one for each processor core at a time instead of all at once.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: e85b74085169
Title: Ctrl-C left the compilers running
Page: balance-tools

## What was broken

```diff
@@ balance-sweep.sh @@
- for Model in …
-   "$CXX" … -c "$SIM/Source/FeloniousSim/Private/$Model.cpp" … &
```

A compiler is the program that turns code into something the computer can run. `for` goes through a list of C++ files and runs the line under it for each one. The `&` at the end starts the compiler in the background and moves on at once, so they all ran together. A program started that way from a script pays no attention to Ctrl-C. The script stopped and the compilers carried on.

## What fixed it

```diff
@@ balance-sweep.sh @@
+ # Nothing is started with "&". A program started that way ignores Ctrl-C, …
+ printf '%s\n' "${MODELS[@]}" \
+   | xargs -P "$(nproc)" -I{} "$CXX" … -o "$BUILD_DIR/{}.o" \
```

`printf` writes out the names of the files, one on each line, and `|` hands them to `xargs`. `xargs` runs the compiler once for each name, putting the name where `{}` is, and `-P "$(nproc)"` keeps as many going as the computer has processor cores. None of them is in the background, so Ctrl-C reaches them all. The long game and replay scripts got the same change.
