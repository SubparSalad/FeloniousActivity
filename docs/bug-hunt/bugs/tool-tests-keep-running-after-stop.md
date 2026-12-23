Killing the script that runs the tool tests (`python3 Tools/test-tools.py`) left the helper programs it had started running in the background, holding memory. Now each helper stops by itself a moment after the script is gone.

Found: 2026-12-23
Fixed: 2026-12-23
Where: tools
Link: https://github.com/SubparSalad/FeloniousActivity/pull/244
Commit: d74f8472595d, b1f5280c5c92
Title: Killing the tool tests left their helper programs running
Page: checks-and-scripts

## What was broken

```diff
@@ test-tools.py @@
- def get_ready():
      global mine
      mine = every_test()
  …
-     with concurrent.futures.ProcessPoolExecutor(os.cpu_count(), initializer=get_ready) as pool:
```

To finish sooner, the script starts several helper programs and hands the tests out to them. `get_ready` is what each helper does first. Nothing told a helper what to do if the script that started it was killed, so it went on waiting for work that would never come.

## What fixed it

```diff
@@ test-tools.py @@
+ def stop_with(runner):
  …
+     while os.getppid() == runner:
+         time.sleep(0.5)
+     os._exit(1)
  …
+     threading.Thread(target=stop_with, args=(runner,), daemon=True).start()
```

Each helper now keeps a second line of work going, a thread. Twice a second it asks whether the script is still its parent, the program that started it. Once it isn't, `os._exit` ends the helper on the spot. A later change waits for the script itself instead, because on Python 3.14 a helper's parent is a different program.
