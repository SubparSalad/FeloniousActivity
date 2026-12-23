Ctrl-C didn't stop the balance sweep or the long game: only the games being played ended, and the hundreds still waiting were played anyway. Closing the terminal left the scratch copies of the tables behind in `/tmp`, and `kill` left the games being played running. Now all three end every game at once, start no new one and leave nothing behind.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: e85b74085169
Title: Ctrl-C didn't stop the balance sweep or the long game
Page: balance-tools

## What was broken

```diff
@@ balance-sweep.py @@
- with concurrent.futures.ThreadPoolExecutor(max_workers=workers) as pool:
    futures = {pool.submit(play, …): setting for setting in settings}
```

A pool is a team of workers, one for each processor core, and `submit` adds a game to its queue, so this lined up every game at once. Ctrl-C leaves the `with` block, and on the way out this kind of pool waits until everything in its queue has been played. The games being played ended, and then the waiting ones were played anyway.

```diff
@@ balance-sweep.py @@
  if __name__ == "__main__":
!     try:
```

This is where the script starts running. Nothing here said what to do when the terminal was closed or somebody used `kill`. Left to itself, Python then stops on the spot and tidies nothing. So the scratch copies of the tables stayed, and after `kill` the games kept running.

## What fixed it

```diff
@@ sidebyside.py @@
+ except BaseException:
+     stop()
+     threads.shutdown(wait=True, cancel_futures=True)
+     raise
```

Playing many games side by side now lives in one file that both the sweep and the long game use. If the `with` block is left because something went wrong, Ctrl-C included, `stop()` ends the games being played and lets no new one start. `cancel_futures=True` throws the waiting ones away, and `raise` passes the Ctrl-C on.

```diff
@@ sidebyside.py @@
+ def stop_now(number, frame):
+     raise KeyboardInterrupt

+ for name in ("SIGHUP", "SIGTERM"):
+     if hasattr(signal, name):
+         signal.signal(getattr(signal, name), stop_now)
```

A signal is a short message to a running program. `SIGHUP` says its terminal closed, and `SIGTERM` is what `kill` sends. Both now raise `KeyboardInterrupt`, which is what Ctrl-C raises, so all three leave by the same tidy way. The scratch copies also go inside the build's own folder, which the script removes as it ends.
