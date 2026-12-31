Now and then Unreal crashed in its first second, before any of the game's own code was loaded, and what was left of it waited forever. A test run that met it never ended: no result, no error, and no processor time used. The scripts that run Unreal's tests now start it without its profiler's thread, and stop it when it takes too long.

Found: 2026-12-31
Fixed: 2026-12-31
Where: tools
Title: A test run in Unreal could hang forever
Page: checks-and-scripts

## What was broken

```diff
@@ Tools/test-unreal.sh @@
- "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PROJECT_FILE" \
```

Unreal starts a profiler ("trace") by itself, on a thread of its own. A crash on 30 December 2026 left its call stack behind: that thread was writing a line to the log while Unreal was still getting its memory tracking ready, and crashed on a lock. The main thread then goes to sleep for good, on purpose, so the crash can be written down. The run that hung had the same two threads in the same state and the same last log lines, but left no call stack, so that it was the same crash is very likely and not proven.

## What fixed it

```diff
@@ Tools/test-unreal.sh @@
+ timeout --foreground -k 10 "$LIMIT" "$UE_ROOT/Engine/Binaries/Linux/UnrealEditor" "$PROJECT_FILE" -traceautostart=0 -notraceserver -notracethreading \
```

The tests have no use for the profiler. The first two switches only keep it from recording and from starting its server: its thread still ran and still wrote to the log, and the same crash came back in a later run. `-notracethreading` is the one that keeps the thread from starting. The crash is rare, with none in 40 starts with the old switches and none in 40 with the new one, so that count proves nothing. What does: the crash had two threads, the main one and the profiler's, and with the new switch Unreal starts with one thread fewer and no longer writes the line that crashed.

`timeout` ends a run that takes longer than 20 minutes, so a hang for any other reason says so too.
